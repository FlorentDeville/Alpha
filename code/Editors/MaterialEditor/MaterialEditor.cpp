/********************************************************************************/
/* Copyright (C) 2022 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Editors/MaterialEditor/MaterialEditor.h"

#include "Core/Log/LogModule.h"
#include "Core/Math/Vec4f.h"

#include "Editors/EditorParameter.h"
#include "Editors/MaterialEditor/MaterialEditorModule.h"
#include "Editors/MaterialEditor/MaterialListModel.h"
#include "Editors/MaterialEditor/ShaderTemplate.h"
#include "Editors/Widgets/Dialog/OkCancelDialog.h"
#include "Editors/Widgets/Dialog/UserInputDialog.h"
#include "Editors/Widgets/PropertyGrid/ItemFactory/PropertyGridItemFactory_MaterialParameterDescription.h"
#include "Editors/Widgets/PropertyGrid/ItemFactory/PropertyGridItemFactory_TextureBindingInfo.h"
#include "Editors/Widgets/PropertyGrid/PropertyGridPopulator.h"
#include "Editors/Widgets/PropertyGrid/PropertyGridWidget.h"
#include "Editors/Widgets/StatusBar/StatusBar.h"

#include "Inputs/InputMgr.h"

#include "OsWin/Process.h"
#include "OsWin/FileDialog.h"

#include "Rendering/BaseShape.h"
#include "Rendering/ConstantBuffer/LightsCBuffer.h"
#include "Rendering/ConstantBuffer/LinearConstantBufferPool.h"
#include "Rendering/ConstantBuffer/PerFrameCBuffer.h"
#include "Rendering/ConstantBuffer/PerObjectCBuffer.h"
#include "Rendering/RenderModule.h"
#include "Rendering/RenderTargets/RenderTarget.h"
#include "Rendering/Texture/Texture.h"

#include "Systems/Assets/AssetMgr.h"
#include "Systems/Assets/AssetObjects/AssetUtil.h"
#include "Systems/Assets/AssetObjects/Mesh/MeshAsset.h"
#include "Systems/Clock/Clock.h"
#include "Systems/Container/Container.h"
#include "Systems/Container/ContainerMgr.h"
#include "Systems/Objects/AssetObject.h"
#include "Systems/Rendering/MaterialRendering.h"
#include "Systems/Rendering/RenderSettings.h"

#include "Widgets/Button.h"
#include "Widgets/Label.h"
#include "Widgets/Layout.h"
#include "Widgets/Menu.h"
#include "Widgets/MenuBar.h"
#include "Widgets/MenuItem.h"
#include "Widgets/Models/SelectionModel.h"
#include "Widgets/Models/SelectionRow.h"
#include "Widgets/SplitHorizontal.h"
#include "Widgets/SplitVertical.h"
#include "Widgets/Tab.h"
#include "Widgets/TabContainer.h"
#include "Widgets/Text.h"
#include "Widgets/Widgets/TableView.h"
#include "Widgets/Widgets/Viewport.h"

#include <filesystem>

namespace Editors
{
	class WidgetController : public Widgets::Widget 
	{
	public:
		WidgetController()
			: m_mode(Generic)
		{ }

		~WidgetController() = default;

		void Enable(bool recursive) override
		{
			UpdateWidgetsVisibility();
		}

		void AddMaterialWidget(Widgets::Widget* pWidget)
		{
			m_materialWidgets.PushBack(pWidget);
		}

		void AddMaterialInstanceWidget(Widgets::Widget* pWidget)
		{
			m_materialInstanceWidgets.PushBack(pWidget);
		}

		void AddGenericWidget(Widgets::Widget* pWidget)
		{
			m_genericWidgets.PushBack(pWidget);
		}

		void ShowMaterialWidgets()
		{
			if (m_mode != Material)
			{
				m_mode = Material;
				UpdateWidgetsVisibility();
			}
		}

		void ShowMaterialInstanceWidgets()
		{
			if (m_mode != MaterialInstance)
			{
				m_mode = MaterialInstance;
				UpdateWidgetsVisibility();
			}
		}

		void ShowGenericWidgets()
		{
			if (m_mode != Generic)
			{
				m_mode = Generic;
				UpdateWidgetsVisibility();
			}
		}

	private:

		enum DisplayMode
		{
			Material,
			MaterialInstance,
			Generic
		};

		Core::Array<Widgets::Widget*> m_materialWidgets;			//buttons only for materials
		Core::Array<Widgets::Widget*> m_materialInstanceWidgets;	//buttons only for material instances
		Core::Array<Widgets::Widget*> m_genericWidgets;				//buttons for both materials and material instances

		DisplayMode m_mode;

		void UpdateWidgetsVisibility()
		{
			switch (m_mode)
			{
			case Material:
				for (Widgets::Widget* pWidget : m_materialWidgets)
					pWidget->Enable();

				for (Widgets::Widget* pWidget : m_materialInstanceWidgets)
					pWidget->Disable();

				for (Widgets::Widget* pWidget : m_genericWidgets)
					pWidget->Enable();
				break;

			case MaterialInstance:
				for (Widgets::Widget* pWidget : m_materialWidgets)
					pWidget->Disable();

				for (Widgets::Widget* pWidget : m_materialInstanceWidgets)
					pWidget->Enable();

				for (Widgets::Widget* pWidget : m_genericWidgets)
					pWidget->Enable();
				break;

			case Generic:
				for (Widgets::Widget* pWidget : m_materialWidgets)
					pWidget->Disable();

				for (Widgets::Widget* pWidget : m_materialInstanceWidgets)
					pWidget->Disable();

				for (Widgets::Widget* pWidget : m_genericWidgets)
					pWidget->Enable();
				break;
			}
		}
	};

	class ViewportSceneJanitor
	{
	public:
		ViewportSceneJanitor(Widgets::Viewport* pViewport, bool clear = true)
		{
			m_pViewport = pViewport;
			pViewport->BeginScene(clear);
		}

		~ViewportSceneJanitor()
		{
			m_pViewport->EndScene();
		}

	private:
		Widgets::Viewport* m_pViewport;
	};

	MaterialEditor::MaterialEditor()
		: BaseEditor()
		, m_pShaderListLayout(nullptr)
		, m_pLogText(nullptr)
		, m_pPropertyGrid(nullptr)
		, m_pMaterialListModel(nullptr)
		, m_selectedMaterialId(Systems::NewAssetId::INVALID)
		, m_pPropertyGridPopulator(new PropertyGridPopulator())
		, m_cameraDistance(10)
		, m_aspectRatio(0.f)
		, m_firstFrameMouseDown(true)
		, m_mousePreviousPos()
		, m_objWatcherCid()
		, m_pMeshes{}
		, m_pMeshesMenuItem{}
		, m_selectedMesh(DisplayMesh::Unknown)
		, m_pController(nullptr)
		, m_cameraEuler(0, 0, 0, 1)
		, m_cameraTarget(0, 0, 0, 1)
		, m_pViewport(nullptr)
		, m_pMsaaRenderTarget(nullptr)
	{ }

	MaterialEditor::~MaterialEditor()
	{
		for (Rendering::Mesh* pMesh : m_pMeshes)
		{
			delete pMesh;
			pMesh = nullptr;
		}
			
		delete m_pPropertyGridPopulator;
		m_pPropertyGridPopulator = nullptr;

		delete m_pMsaaRenderTarget;
		m_pMsaaRenderTarget = nullptr;
	}

	void MaterialEditor::CreateEditor(const EditorParameter& param)
	{
		CreateDefaultWidgets(param.m_pParent, "Material");

		CreateFileMenu();
		CreateMeshMenu();
		CreateToolsMenu();

		//create the split
		Widgets::SplitVertical* pSplit = new Widgets::SplitVertical();
		pSplit->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		pSplit->SetLeftPanelWidth(500);

		m_pInternalLayout->AddWidget(pSplit);

		//create a button and label per shader
		m_pShaderListLayout = new Widgets::Layout(0, 0, 0, 0);
		m_pShaderListLayout->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		m_pShaderListLayout->SetDirection(Widgets::Layout::Direction::Vertical);
		pSplit->AddLeftPanel(m_pShaderListLayout);

		CreateShadersList();

		//create the horizontal split between the viewport and the property grid
		Widgets::SplitHorizontal* pHSplit = new Widgets::SplitHorizontal();
		pHSplit->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		pHSplit->SetTopPanelHeight(500);
		pSplit->AddRightPanel(pHSplit);

		//add viewport
		{
			const int WIDTH = 1080;
			const int HEIGHT = 789;
			m_aspectRatio = WIDTH / static_cast<float>(HEIGHT);

			m_pViewport = new Widgets::Viewport(WIDTH, HEIGHT);
			m_pViewport->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
			m_pViewport->OnRender([this]() { Viewport_OnRender(); });
			m_pViewport->OnUpdate([this](uint64_t dt) { Viewport_OnUpdate(dt); });
			pHSplit->AddTopPanel(m_pViewport);

			m_pMsaaRenderTarget = new Rendering::RenderTarget(WIDTH, HEIGHT, Rendering::BufferFormat::R16G16B16A16_FLOAT, Core::Vec4f(0.27f, 0.27f, 0.27f, 1.f),
				Systems::RenderSettings::s_msaaSampleCount, Systems::RenderSettings::s_msaaQualityLevel);
		}

		//right panel : add option layout
		Widgets::Layout* pRightPanelLayout = new Widgets::Layout(0, 0, 0, 0);
		pRightPanelLayout->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		pRightPanelLayout->SetDirection(Widgets::Layout::Direction::Vertical);
		pHSplit->AddBottomPanel(pRightPanelLayout);
		
		//horizontal layout for buttons
		Widgets::Layout* pButtonLayout = new Widgets::Layout(0, 20, 0, 0);
		pButtonLayout->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_FIT);
		pButtonLayout->SetDirection(Widgets::Layout::Direction::Horizontal);
		pRightPanelLayout->AddWidget(pButtonLayout);

		m_pController = new WidgetController();

		{
			Widgets::Button* pButton = new Widgets::Button("New HLSL");
			pButton->OnClick([this]() -> bool { return OnNewHlslClicked(); });
			pButtonLayout->AddWidget(pButton);
			m_pController->AddGenericWidget(pButton);
		}

		//add compile button
		{
			Widgets::Button* pCompileButton = new Widgets::Button("Compile");
			pCompileButton->OnClick([this]() -> bool { return OnCompileClicked(); });
			pButtonLayout->AddWidget(pCompileButton);
			m_pController->AddMaterialWidget(pCompileButton);
		}

		//add debug compile button
		{
			Widgets::Button* pCompileDebugButton = new Widgets::Button("Compile Debug");
			pCompileDebugButton->OnClick([this]() -> bool { return OnCompileDebugClicked(); });
			pButtonLayout->AddWidget(pCompileDebugButton);
			m_pController->AddMaterialWidget(pCompileDebugButton);
		}

		//add refresh button
		{
			Widgets::Button* pRefreshMaterialInstanceButton = new Widgets::Button("Refresh");
			pRefreshMaterialInstanceButton->OnClick([this]() -> bool { return OnRefreshClicked(); });
			pButtonLayout->AddWidget(pRefreshMaterialInstanceButton);
			m_pController->AddMaterialInstanceWidget(pRefreshMaterialInstanceButton);
		}

		//add property grid
		{
			m_pPropertyGrid = new PropertyGridWidget();
			pRightPanelLayout->AddWidget(m_pPropertyGrid);

			m_pPropertyGridPopulator->Init(m_pPropertyGrid);

			Core::Sid typenameSid = Core::TypeResolver<Systems::MaterialParameterDescription>::GetType()->GetSid();
			m_pPropertyGridPopulator->RegisterItemFactory(typenameSid, new PropertyGridItemFactory_MaterialParameterDescription());

			typenameSid = Core::TypeResolver<Systems::TextureBindingInfo>::GetTypenameSid();
			m_pPropertyGridPopulator->RegisterItemFactory(typenameSid, new PropertyGridItemFactory_TextureBindingInfo());

			m_pPropertyGridPopulator->SetCanAddElementToArray(false);
		}

		MaterialEditorModule::Get().OnMaterialCreated([this](const Systems::AssetMetadata* pMetadata)
			{
				m_pMaterialListModel->AddRow(pMetadata);
			});

		MaterialEditorModule::Get().OnMaterialInstanceCreated([this](const Systems::AssetMetadata* pMetadata)
			{
				m_pMaterialListModel->AddRow(pMetadata);
				m_pMaterialListModel->SetShaderModified(pMetadata->GetAssetId());
			});

		MaterialEditorModule::Get().OnMaterialRenamed([this](const Systems::AssetMetadata& metadata, const std::string& newName)
			{
				m_pMaterialListModel->OnMaterialRenamed(metadata);
			});

		MaterialEditorModule::Get().OnMaterialCompiled([this](const Systems::AssetMetadata& metadata)
			{
				m_pMaterialListModel->SetShaderModified(metadata.GetAssetId());
				RefreshPropertyGrid();
			});

		m_pMeshes[DisplayMesh::Sphere] = new Rendering::Mesh();
		const uint32_t SUBDIVISION = 20;
		Rendering::BaseShape::CreateSphere(m_pMeshes[DisplayMesh::Sphere], SUBDIVISION, SUBDIVISION);

		m_pMeshes[DisplayMesh::Cube] = new Rendering::Mesh();
		Rendering::BaseShape::CreateCube(m_pMeshes[DisplayMesh::Cube]);

		m_selectedMesh = DisplayMesh::Sphere;

		//keep the controller last so when the tab is enabled/disable, the controller is the last to update all the widgets.
		m_pInternalLayout->AddWidget(m_pController);
		m_pController->ShowGenericWidgets();
	}

	void MaterialEditor::CreateFileMenu()
	{
		//create the file menu
		Widgets::Menu* pFileMenu = m_pMenuBar->AddMenu("File");

		Widgets::MenuItem* pNewItem = pFileMenu->AddMenuItem("New Material...");
		pNewItem->SetShortcut("Ctrl+N");
		pNewItem->OnClick([this]() { MenuFile_NewMaterial_OnClicked(); });

		Widgets::MenuItem* pNewInstanceItem = pFileMenu->AddMenuItem("New Material Instance...");
		pNewInstanceItem->OnClick([this]() { MenuFile_NewMaterialInstance_OnClicked(); });

		Widgets::MenuItem* pSaveItem = pFileMenu->AddMenuItem("Save Material");
		pSaveItem->SetShortcut("Ctrl+S");
		pSaveItem->OnClick([this]() { MenuFile_Save_OnClicked(); });

		Widgets::MenuItem* pRenameItem = pFileMenu->AddMenuItem("Rename Material");
		pRenameItem->SetShortcut("F2");
		pRenameItem->OnClick([this]() { MenuFile_Rename_OnClicked(); });

		Widgets::MenuItem* pDeleteItem = pFileMenu->AddMenuItem("Delete Material");
		pDeleteItem->SetShortcut("Del");
		pDeleteItem->OnClick([this]() { MenuFile_Delete_OnClicked(); });
	}

	void MaterialEditor::CreateMeshMenu()
	{
		//create the file menu
		Widgets::Menu* pMenu = m_pMenuBar->AddMenu("Mesh");

		Widgets::MenuItem* pSphereItem = pMenu->AddMenuItem("Sphere");
		pSphereItem->OnClick([this]() { MenuMesh_OnClicked(DisplayMesh::Sphere); });
		pSphereItem->SetChecked(true);
		m_pMeshesMenuItem[DisplayMesh::Sphere] = pSphereItem;

		Widgets::MenuItem* pCubeItem = pMenu->AddMenuItem("Cube");
		pCubeItem->OnClick([this]() { MenuMesh_OnClicked(DisplayMesh::Cube); });
		m_pMeshesMenuItem[DisplayMesh::Cube] = pCubeItem;
	}

	void MaterialEditor::CreateToolsMenu()
	{
		Widgets::Menu* pMenu = m_pMenuBar->AddMenu("Tools");

		Widgets::MenuItem* pResaveAllInstances = pMenu->AddMenuItem("Resave All Instances");
		pResaveAllInstances->OnClick([this]() { MenuTools_ResaveAllInstances_OnClicked(); });
	}

	void MaterialEditor::MenuFile_NewMaterial_OnClicked()
	{
		//modal windows are automatically deleted when closed,so no need to delete the dialog.
		UserInputDialog* pDialog = new UserInputDialog("New Asset Name");
		pDialog->OnInputValidated([this](const std::string& input) 
			{ 
				Systems::MaterialAsset* pMaterial = MaterialEditorModule::Get().NewMaterial(input);

				Widgets::SelectionModel* pSelectionModel = m_pMaterialListModel->GetSelectionModel();

				int columnCount = m_pMaterialListModel->GetColumnCount(Widgets::ModelIndex());
				Widgets::ModelIndex start = m_pMaterialListModel->GetIndex(pMaterial->GetId());
				Widgets::ModelIndex end = start.GetSiblingAtColumn(columnCount - 1);
				Widgets::SelectionRow selection(start, end);

				pSelectionModel->SetSelectionRow(selection);
			});
		pDialog->Open();
	}

	void MaterialEditor::MenuFile_NewMaterialInstance_OnClicked()
	{
		//check first if the currently selected material is a base material
		const Systems::AssetMetadata* pBaseMetadata = Systems::AssetMgr::Get().GetMetadata(m_selectedMaterialId);
		if (!pBaseMetadata)
			return;

		if (pBaseMetadata->GetAssetType() != Systems::MaterialAsset::GetAssetTypeNameSid())
		{
			Core::LogModule::Get().LogError("The selected material is not a base material.");
			return;
		}

		UserInputDialog* pDialog = new UserInputDialog("New material instance name");
		pDialog->OnInputValidated([this](const std::string& input)
			{
				Systems::MaterialInstanceAsset* pMaterial = MaterialEditorModule::Get().NewMaterialInstance(input, m_selectedMaterialId);

				Widgets::SelectionModel* pSelectionModel = m_pMaterialListModel->GetSelectionModel();

				int columnCount = m_pMaterialListModel->GetColumnCount(Widgets::ModelIndex());
				Widgets::ModelIndex start = m_pMaterialListModel->GetIndex(pMaterial->GetId());
				Widgets::ModelIndex end = start.GetSiblingAtColumn(columnCount - 1);
				Widgets::SelectionRow selection(start, end);

				pSelectionModel->SetSelectionRow(selection);
			});
		pDialog->Open();
	}

	void MaterialEditor::MenuFile_Save_OnClicked()
	{
		Widgets::SelectionModel* pSelectionModel = m_pMaterialListModel->GetSelectionModel();
		const std::list<Widgets::SelectionRow>& selection = pSelectionModel->GetSelectedRows();
		if (selection.empty())
			return;

		const Widgets::SelectionRow& row = selection.front();
		Systems::NewAssetId id = m_pMaterialListModel->GetAssetId(row.GetStartIndex());
		bool materialSaved = MaterialEditorModule::Get().SaveMaterial(id);

		const Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(m_selectedMaterialId);
		assert(pMetadata);

		if (materialSaved)
		{
			m_pMaterialListModel->ClearShaderModified(id);
			Core::LogModule::Get().LogInfo("Material %s saved.", pMetadata->GetVirtualName().c_str());
		}
		else
		{
			Core::LogModule::Get().LogError("Failed to save material %s.", pMetadata->GetVirtualName().c_str());
		}

	}

	void MaterialEditor::MenuFile_Delete_OnClicked()
	{
		if (m_selectedMaterialId == Systems::NewAssetId::INVALID)
			return;

		//Ask confirmation
		OkCancelDialog* pDialog = new OkCancelDialog("Delete", "Are you sure you want to delete this material?");
		pDialog->OnOk([this]() { DeleteSelectedShader(); });
		pDialog->Open();
	}

	void MaterialEditor::MenuFile_Rename_OnClicked()
	{
		if (!m_selectedMaterialId.IsValid())
		{
			Core::LogModule::Get().LogError("You need to select a material to rename.");
			return;
		}

		UserInputDialog* pDialog = new UserInputDialog("New name");
		pDialog->OnInputValidated([this](const std::string& input)
			{
				MaterialEditorModule::Get().RenameMaterial(m_selectedMaterialId, input);
			});
		pDialog->Open();
	}

	void MaterialEditor::MenuMesh_OnClicked(DisplayMesh mesh)
	{
		if (m_selectedMesh == mesh)
			return;

		m_pMeshesMenuItem[m_selectedMesh]->SetChecked(false);
		m_pMeshesMenuItem[mesh]->SetChecked(true);

		m_selectedMesh = mesh;
	}

	void MaterialEditor::MenuTools_ResaveAllInstances_OnClicked()
	{
		float startTime = Systems::Clock::Get().GetRealApplicationTime();

		Core::Array<const Systems::AssetMetadata*> assets;
		Systems::AssetMgr::Get().GetAssets(Systems::MaterialInstanceAsset::GetAssetTypeNameSid(), assets);

		for (const Systems::AssetMetadata* pMetadata : assets)
		{
			Systems::AssetUtil::LoadAsset(pMetadata->GetAssetId(), Systems::LoadingDomain::EDITOR);

			bool res = MaterialEditorModule::Get().SaveMaterial(pMetadata->GetAssetId());

			Systems::AssetUtil::UnloadAsset(pMetadata->GetAssetId(), Systems::LoadingDomain::EDITOR);

			if (!res)
			{
				Core::LogModule::Get().LogError("Failed to save material instance %s.", pMetadata->GetVirtualName().c_str());
				return;
			}
		}

		float endTime = Systems::Clock::Get().GetRealApplicationTime();
		float elapsedTime = endTime - startTime;

		Core::LogModule::Get().LogInfo("All material instances have been resaved in %f seconds.", elapsedTime);
	}

	bool MaterialEditor::OnShaderEntryClicked(Systems::NewAssetId id)
	{
		m_pPropertyGrid->ClearAllItems();

		if (m_objWatcherCid.IsValid())
		{
			ObjectWatcher::Get().RemoveWatcher(m_objWatcherCid);
			m_objWatcherCid.Reset();
		}

		Systems::AssetObject* pObject = Systems::AssetUtil::LoadAsset(id, Systems::LoadingDomain::EDITOR);
		if (!pObject)
			return true;

		m_pPropertyGridPopulator->Populate(pObject);

		m_objWatcherCid = ObjectWatcher::Get().AddWatcher(pObject, [this](void*, const Core::FieldDescriptor*, ObjectWatcher::OPERATION, uint32_t) { PropertyGridPopulator_OnDataChanged(); });

		if (pObject->IsA<Systems::MaterialAsset>())
		{
			m_pController->ShowMaterialWidgets();
		}
		else
		{
			m_pController->ShowMaterialInstanceWidgets();
		}
		return true;
	}

	bool MaterialEditor::OnCompileClicked()
	{
		return InternalOnCompileClicked(false);
	}

	bool MaterialEditor::OnCompileDebugClicked()
	{
		return InternalOnCompileClicked(true);
	}

	bool MaterialEditor::OnNewHlslClicked()
	{
		std::string folder;
		bool res = Os::SelectFolderDialog("Select folder where to store the hlsl files", folder);
		if (!res)
			return true;

		std::string vertexFile = folder + "\\vs.hlsl";
		ShaderTemplate::WriteVertexShaderTemplate(vertexFile);

		std::string pixelFile = folder + "\\ps.hlsl";
		ShaderTemplate::WritePixelShaderTemplate(pixelFile);

		const Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(m_selectedMaterialId);
		if (!pMetadata)
			return true;

		if (!pMetadata->IsA<Systems::MaterialAsset>())
			return true;

		Systems::MaterialAsset* pMaterial = Systems::AssetUtil::LoadAsset<Systems::MaterialAsset>(m_selectedMaterialId, Systems::LoadingDomain::EDITOR);
		if (!pMaterial)
			return false;

		pMaterial->SetSourceFileVs(vertexFile);
		pMaterial->SetSourceFilePs(pixelFile);

		RefreshPropertyGrid();
		m_pMaterialListModel->SetShaderModified(m_selectedMaterialId);

		return true;
	}

	bool MaterialEditor::OnRefreshClicked()
	{
		bool res = MaterialEditorModule::Get().RefreshMaterialInstance(m_selectedMaterialId);

		const Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(m_selectedMaterialId);
		assert(pMetadata);

		if (res)
			Core::LogModule::Get().LogInfo("Material instance %s refreshed.", pMetadata->GetVirtualName().c_str());
		else
			Core::LogModule::Get().LogError("Failed to refresh material instance %s.", pMetadata->GetVirtualName().c_str());

		return res;
	}

	void MaterialEditor::PropertyGridPopulator_OnDataChanged()
	{
		m_pMaterialListModel->SetShaderModified(m_selectedMaterialId);
	}

	void MaterialEditor::DeleteSelectedShader()
	{
		if (!m_selectedMaterialId.IsValid())
			return;

		//removing the row will change m_selectedMaterialId, so store it.
		Systems::NewAssetId materialToDelete = m_selectedMaterialId;

		//first delete it from the model cause the model can need the material
		m_pMaterialListModel->RemoveRow(materialToDelete);

		//then delete it for real
		MaterialEditorModule::Get().DeleteMaterial(materialToDelete);

		
	}

	void MaterialEditor::CreateShadersList()
	{
		Widgets::TableView* pTableView = new Widgets::TableView();
		pTableView->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		m_pShaderListLayout->AddWidget(pTableView);

		m_pMaterialListModel = new MaterialListModel();
		pTableView->SetModel(m_pMaterialListModel);
		pTableView->SetColumnWidth(MaterialListModel::Columns::Id, 120);
		pTableView->SetColumnWidth(MaterialListModel::Columns::Name, 200);
		pTableView->SetColumnWidth(MaterialListModel::Columns::Type, 100);

		Widgets::SelectionModel* pSelectionModel = m_pMaterialListModel->GetSelectionModel();
		pSelectionModel->OnSelectionChanged([this](const std::vector<Widgets::SelectionRow>& selected, const std::vector<Widgets::SelectionRow>& deselected)
			{
				if (selected.size() == 0)
				{
					m_selectedMaterialId = Systems::NewAssetId::INVALID;
					m_pPropertyGrid->ClearAllItems();
					m_pController->ShowGenericWidgets();
					return;
				}

				const Widgets::SelectionRow& row = selected[0];
				Systems::NewAssetId id = m_pMaterialListModel->GetAssetId(row.GetStartIndex());
				if (m_selectedMaterialId == id)
					return;

				m_selectedMaterialId = id;
				OnShaderEntryClicked(id);
			});
	}

	void MaterialEditor::Viewport_OnRender()
	{
		{
			ViewportSceneJanitor janitor(m_pViewport);
			if (m_selectedMaterialId == Systems::NewAssetId::INVALID)
				return;

			if (m_selectedMesh == DisplayMesh::Unknown)
				return;
		}

		m_pMsaaRenderTarget->BeginScene();
		RenderScene();
		m_pMsaaRenderTarget->EndScene();

		//now copy the msaa back buffer to the viewport
		Rendering::Texture* pDstTexture = m_pViewport->GetRenderTarget()->GetColorTexture();
		Rendering::Texture* pSrcTexture = m_pMsaaRenderTarget->GetColorTexture();

		pDstTexture->TransitionTo(Rendering::BufferState::RESOLVE_DEST);
		pSrcTexture->TransitionTo(Rendering::BufferState::RESOLVE_SOURCE);

		pDstTexture->ResolveSubresource(pSrcTexture);
		pDstTexture->TransitionToShaderResource();
	}

	void MaterialEditor::Viewport_OnUpdate(uint64_t dt)
	{
		Inputs::InputMgr& inputs = Inputs::InputMgr::Get();
		if (inputs.IsMouseLeftButtonDown())
		{
			Core::Int2 mousePosition = inputs.GetMousePosition();
			if (m_firstFrameMouseDown)
			{
				m_mousePreviousPos = mousePosition;
				m_firstFrameMouseDown = false;
			}

			Core::Int2 delta;
			delta.x = m_mousePreviousPos.x - mousePosition.x;
			delta.y = m_mousePreviousPos.y - mousePosition.y;

			const float ROTATION_SPEED = 0.01f;
			Core::Vec4f offset(static_cast<float>(delta.y) * ROTATION_SPEED, -static_cast<float>(delta.x) * ROTATION_SPEED, 0, 0);

			m_cameraEuler = m_cameraEuler + offset;

			m_mousePreviousPos = mousePosition;
		}
		else if (!m_firstFrameMouseDown)
		{
			m_firstFrameMouseDown = true;
		}

		int16_t mouseWheelDistance = inputs.GetMouseWheelDistance();
		const float CAMERA_DISTANCE_SPEED = 0.05f;
		const float MIN_DISTANCE = 2;
		if (mouseWheelDistance != 0)
			m_cameraDistance -= mouseWheelDistance * CAMERA_DISTANCE_SPEED;

		if (m_cameraDistance < MIN_DISTANCE)
			m_cameraDistance = MIN_DISTANCE;
	}

	void MaterialEditor::RefreshPropertyGrid()
	{
		m_pPropertyGrid->ClearAllItems();

		if (m_selectedMaterialId == Systems::NewAssetId::INVALID)
			return;

		Systems::AssetObject* pObject = Systems::AssetUtil::LoadAsset(m_selectedMaterialId, Systems::LoadingDomain::EDITOR);
		if (!pObject)
			return;

		m_pPropertyGridPopulator->Populate(pObject);
	}

	bool MaterialEditor::InternalOnCompileClicked(bool debug)
	{
		Widgets::SelectionModel* pSelectionModel = m_pMaterialListModel->GetSelectionModel();
		const std::list<Widgets::SelectionRow>& selection = pSelectionModel->GetSelectedRows();
		if (selection.empty())
			return true;

		const Widgets::SelectionRow& row = selection.front();
		Systems::NewAssetId id = m_pMaterialListModel->GetAssetId(row.GetStartIndex());

		bool res = MaterialEditorModule::Get().CompileMaterial(id, debug);

		if (!res)
			return true;

		m_pMaterialListModel->SetShaderModified(id);

		const Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(m_selectedMaterialId);
		assert(pMetadata);

		Core::LogModule::Get().LogInfo("Material %s compiled successfully.", pMetadata->GetVirtualName().c_str());

		return true;
	}

	void MaterialEditor::RenderScene()
	{
		//world
		Core::Mat44f world = Core::Mat44f::CreateIdentity();

		//view
		Core::Vec4f cameraUp(0, 1, 0, 1);

		//calculate the camera position
		Core::Mat44f rotationX = Core::Mat44f::CreateRotationX(m_cameraEuler.GetX());
		Core::Mat44f rotationY = Core::Mat44f::CreateRotationY(m_cameraEuler.GetY());
		Core::Mat44f rollPitchYaw = rotationX * rotationY;

		Core::Mat44f tx = Core::Mat44f::CreateTranslationMatrix(Core::Vec4f(0, 0, m_cameraDistance, 1));

		Core::Vec4f cameraPosition = m_cameraTarget * (tx * rollPitchYaw);

		Core::Vec4f cameraDirection = m_cameraTarget - cameraPosition;
		Core::Mat44f view = Core::Mat44f::CreateView(cameraPosition, cameraDirection, cameraUp);

		//projection
		constexpr float fov = 45.f;
		float nearDistance = 0.1f;
		float farDistance = 10000.f;
		constexpr float fovRad = DirectX::XMConvertToRadians(fov);
		Core::Mat44f proj = Core::Mat44f::CreatePerspective(fovRad, m_aspectRatio, nearDistance, farDistance);

		Rendering::RenderModule& renderer = Rendering::RenderModule::Get();

		bool isBaseMaterial = Systems::AssetUtil::IsA<Systems::MaterialAsset>(m_selectedMaterialId);
		if (isBaseMaterial)
		{
			Systems::MaterialAsset* pMaterial = Systems::AssetUtil::GetAsset<Systems::MaterialAsset>(m_selectedMaterialId, Systems::LoadingDomain::EDITOR);
			if (!pMaterial || !pMaterial->IsValidForRendering())
				return;

			Rendering::PerObjectCBuffer perObjectData;
			perObjectData.m_world = world;

			Core::Float3 cameraPosFloat3(cameraPosition.GetX(), cameraPosition.GetY(), cameraPosition.GetZ());
			Rendering::PerFrameCBuffer perFrameData(view, proj, cameraPosFloat3, Systems::Clock::Get().GetApplicationTime());

			Rendering::LightsArrayCBuffer lights;
			lights.AddLight()->MakeDirectionalLight(Core::Float3(0, -1, 0), Core::Float3(1, 1, 1), Core::Float3(1, 1, 1), Core::Float3(1, 1, 1));

			Systems::MaterialRendering::Bind(*pMaterial, perObjectData, perFrameData, lights);
		}
		else if (Systems::AssetUtil::IsA<Systems::MaterialInstanceAsset>(m_selectedMaterialId))
		{
			const Systems::MaterialInstanceAsset* pMaterialInstance = Systems::AssetUtil::GetAsset<Systems::MaterialInstanceAsset>(m_selectedMaterialId, Systems::LoadingDomain::EDITOR);
			const Systems::MaterialAsset* pMaterial = pMaterialInstance->GetBaseMaterial();
			if (!pMaterial || !pMaterial->IsValidForRendering())
				return;

			Rendering::PerObjectCBuffer perObjectData;
			perObjectData.m_world = world;

			Core::Float3 cameraPosFloat3(cameraPosition.GetX(), cameraPosition.GetY(), cameraPosition.GetZ());
			Rendering::PerFrameCBuffer perFrameData(view, proj, cameraPosFloat3, Systems::Clock::Get().GetApplicationTime());

			Rendering::LightsArrayCBuffer lights;
			lights.AddLight()->MakeDirectionalLight(Core::Float3(0, -1, 0), Core::Float3(1, 1, 1), Core::Float3(1, 1, 1), Core::Float3(1, 1, 1));

			Systems::MaterialRendering::Bind(*pMaterialInstance, perObjectData, perFrameData, lights);
		}

		renderer.RenderMesh(*m_pMeshes[m_selectedMesh]);
	}
}
