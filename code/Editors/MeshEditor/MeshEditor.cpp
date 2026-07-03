/********************************************************************************/
/* Copyright (C) 2022 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Editors/MeshEditor/MeshEditor.h"

#include "Core/Log/LogModule.h"
#include "Core/Math/Aabb.h"
#include "Core/Math/Constants.h"
#include "Core/Math/Intersection.h"
#include "Core/Math/Ray.h"

#include "Editors/EditorParameter.h"
#include "Editors/MeshEditor/MeshEditorModule.h"
#include "Editors/MeshEditor/MeshListModel.h"
#include "Editors/Widgets/Dialog/OkCancelDialog.h"
#include "Editors/Widgets/Dialog/UserInputDialog.h"
#include "Editors/Widgets/Gizmo/GizmoModelAttachPoint.h"
#include "Editors/Widgets/Gizmo/GizmoWidget.h"
#include "Editors/Widgets/PropertyGrid/ItemFactory/PropertyGridItemFactory_AttachPoint.h"
#include "Editors/Widgets/PropertyGrid/PropertyGridPopulator.h"
#include "Editors/Widgets/PropertyGrid/PropertyGridWidget.h"

#include "Inputs/InputMgr.h"

#include "OsWin/FileDialog.h"

#include "Rendering/Camera.h"
#include "Rendering/ConstantBuffer/LightsCBuffer.h"
#include "Rendering/ConstantBuffer/PerFrameCBuffer.h"
#include "Rendering/ConstantBuffer/PerObjectCBuffer.h"
#include "Rendering/PipelineState/PipelineState.h"
#include "Rendering/PipelineState/PipelineStateDesc.h"
#include "Rendering/RenderModule.h"
#include "Rendering/RenderTargets/RenderTarget.h"
#include "Rendering/RootSignature/RootSignatureMgr.h"
#include "Rendering/Shaders/ShaderMgr.h"
#include "Rendering/Texture/Texture.h"

#include "Systems/Assets/AssetObjects/AssetUtil.h"
#include "Systems/Assets/AssetObjects/Material/MaterialAsset.h"
#include "Systems/Assets/AssetObjects/Mesh/MeshAsset.h"
#include "Systems/Clock/Clock.h"
#include "systems/Rendering/Debug/DebugRenderer.h"
#include "Systems/Rendering/MaterialRendering.h"
#include "Systems/Rendering/Renderable/RenderableScene.h"
#include "Systems/Rendering/RenderPass/RenderPassBase.h"
#include "Systems/Rendering/RenderSettings.h"

#include "Widgets/Icon.h"
#include "Widgets/Menu.h"
#include "Widgets/MenuBar.h"
#include "Widgets/MenuItem.h"
#include "Widgets/Models/SelectionModel.h"
#include "Widgets/Models/SelectionRow.h"
#include "Widgets/Label.h"
#include "Widgets/Layout.h"
#include "Widgets/SplitHorizontal.h"
#include "Widgets/SplitVertical.h"
#include "Widgets/Tab.h"
#include "Widgets/TabContainer.h"
#include "Widgets/Text.h"
#include "Widgets/Widgets/TableView.h"
#include "Widgets/Widgets/Viewport.h"

namespace Editors
{
	static void RenderAttachPoint(const Core::Mat44f& tx, const Core::Mat44f& viewProj)
	{
		Core::Mat44f wvp = tx * viewProj;

		Rendering::RenderModule& renderer = Rendering::RenderModule::Get();

		constexpr float SCALE_LENGTH = 1;
		constexpr float SCALE_DIAMETER = 0.15f;
		constexpr float HALF_SCALE_LENGTH = SCALE_LENGTH * 0.5f;
		Core::Mat44f scale = Core::Mat44f::CreateScaleMatrix(SCALE_DIAMETER, SCALE_LENGTH, SCALE_DIAMETER);

		//x axis
		{
			//rotate everything 90 degres around z axis
			Core::Mat44f rotation = Core::Mat44f::CreateRotationZ(-Core::PI_OVER_TWO);

			Core::Float4 red(1, 0, 0, 1);
			Systems::DebugRenderer::RenderPrimitiveCylinder(scale * rotation * wvp, red, false);
		}

		//y axis
		{
			Core::Float4 green(0, 1, 0, 1);

			Systems::DebugRenderer::RenderPrimitiveCylinder(scale * wvp, green, false);
		}

		//z axis
		{
			//rotate everything 90 degres around z axis
			Core::Mat44f rotation = Core::Mat44f::CreateRotationX(Core::PI_OVER_TWO);

			Core::Float4 blue(0, 0, 1, 1);
			Systems::DebugRenderer::RenderPrimitiveCylinder(scale * rotation * wvp, blue, false);
		}
	}

	MaterialEntry::MaterialEntry()
		: m_Id()
	{}

	MeshEditor::MeshEditor()
		: BaseEditor()
		, m_cameraDistance(10.f)
		, m_materialId()
		, m_aspectRatio(0.f)
		, m_firstFrameMouseDown(true)
		, m_mousePreviousPos(0, 0)
		, m_allEntryButton()
		, m_allMaterials()
		, m_pSelectedMesh(nullptr)
		, m_pMeshListModel(nullptr)
		, m_pPopulator(nullptr)
		, m_pWorldAxisRenderTarget(nullptr)
		, m_pWorldAxisRTRatio(0)
		, m_pWorldAxisIcon(nullptr)
		, m_pViewport(nullptr)
		, m_pGizmo(nullptr)
		, m_pGizmoModel(nullptr)
		, m_selectedAttachPoint(UINT32_MAX)
		, m_pRenderPassBase(nullptr)
		, m_pCopyPso(nullptr)
		, m_pCopyRootSig(nullptr)
		, m_pWorldAxisTexture(nullptr)
	{
		m_cameraEuler = Core::Vec4f(0, 0, 0, 1);
		m_cameraTarget = Core::Vec4f(0, 0, 0, 1);
	}

	MeshEditor::~MeshEditor()
	{
		delete m_pPopulator;
		m_pPopulator = nullptr;

		delete m_pWorldAxisRenderTarget;
		m_pWorldAxisRenderTarget = nullptr;

		delete m_pGizmo;
		m_pGizmo = nullptr;

		delete m_pRenderPassBase;
		m_pRenderPassBase = nullptr;

		delete m_pCopyPso;
		m_pCopyPso = nullptr;

		delete m_pWorldAxisTexture;
		m_pWorldAxisTexture = nullptr;
	}

	void MeshEditor::CreateEditor(const EditorParameter& param)
	{
		CreateDefaultWidgets(param.m_pParent, "Mesh");

		//create the file menu
		{
			Widgets::Menu* pFileMenu = m_pMenuBar->AddMenu("File");

			Widgets::MenuItem* pNewItem = pFileMenu->AddMenuItem("Import...");
			pNewItem->OnClick([this]() { OnClicked_File_Import(); });

			Widgets::MenuItem* pReimportItem = pFileMenu->AddMenuItem("Reimport");
			pReimportItem->SetShortcut("Ctrl+F5");
			pReimportItem->OnClick([this]() { OnClicked_File_Reimport(); });

			Widgets::MenuItem* pSaveItem = pFileMenu->AddMenuItem("Save");
			pSaveItem->SetShortcut("Ctrl+S");
			pSaveItem->OnClick([this]() { OnClicked_File_Save(); });

			Widgets::MenuItem* pRenameItem = pFileMenu->AddMenuItem("Rename...");
			pRenameItem->SetShortcut("F2");
			pRenameItem->OnClick([this]() { OnClicked_File_Rename(); });

			Widgets::MenuItem* pDeleteItem = pFileMenu->AddMenuItem("Delete...");
			pDeleteItem->SetShortcut("Del");
			pDeleteItem->OnClick([this]() { OnClicked_File_Delete(); });
		}

		//create the split
		Widgets::SplitVertical* pSplit = new Widgets::SplitVertical();
		pSplit->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		pSplit->SetLeftPanelWidth(400);
		m_pInternalLayout->AddWidget(pSplit);

		//create right side vertical split
		Widgets::SplitHorizontal* pRightSideSplit = new Widgets::SplitHorizontal();
		pRightSideSplit->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		pRightSideSplit->SetTopPanelHeight(700);
		pSplit->AddRightPanel(pRightSideSplit);
		
		//create left viewport
		const int VIEWPORT_WIDTH = 1280;
		const int VIEWPORT_HEIGHT = 720;
		m_aspectRatio = VIEWPORT_WIDTH / static_cast<float>(VIEWPORT_HEIGHT);
		m_pViewport = new Widgets::Viewport(VIEWPORT_WIDTH, VIEWPORT_HEIGHT);
		m_pViewport->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		m_pViewport->OnUpdate([this](uint64_t dt) { Viewport_OnUpdate(); });
		m_pViewport->OnRender([this]() { Viewport_OnRender(); });
		m_pViewport->OnPreRender([this]() { Viewport_OnPreRender(); });
		pRightSideSplit->AddTopPanel(m_pViewport);

		m_pRenderPassBase = new Systems::RenderPassBase(1980, 1080);

		//pso and rootsig to copy to the viewport
		m_pCopyRootSig = Rendering::RootSignatureMgr::Get().GetRootSignature(Rendering::EngineRootSigs::COPY_RENDER_TARGET);

		Rendering::PipelineStateDesc desc;
		desc.m_depthStencilDesc.m_depthFunction = Rendering::DepthComparisonMode::ALWAYS;
		desc.m_cullMode = Rendering::CullMode::NONE;
		desc.m_pVs = Rendering::ShaderMgr::Get().GetShader(Rendering::EngineShaders::COPY_RENDER_TARGET_VS);
		desc.m_pPs = Rendering::ShaderMgr::Get().GetShader(Rendering::EngineShaders::COPY_RENDER_TARGET_PS);
		desc.m_pRs = m_pCopyRootSig;

		m_pCopyPso = new Rendering::PipelineState();
		m_pCopyPso->Init_Generic(desc);

		//create property grid
		PropertyGridWidget* pPropertyGrid = new PropertyGridWidget();
		pRightSideSplit->AddBottomPanel(pPropertyGrid);
		
		m_pPopulator = new PropertyGridPopulator();
		m_pPopulator->Init(pPropertyGrid);
		m_pPopulator->RegisterItemFactory(Core::TypeResolver<Systems::AttachPoint>::GetTypenameSid(), new PropertyGridItemFactory_AttachPoint());

		//split the left panel to, top for the list of meshes, bottom for the logs and materials
		Widgets::SplitHorizontal* pLeftPanelSplit = new Widgets::SplitHorizontal();
		pLeftPanelSplit->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		pSplit->AddLeftPanel(pLeftPanelSplit);

		{
			Widgets::TableView* pMeshTableView = new Widgets::TableView();
			pLeftPanelSplit->AddTopPanel(pMeshTableView);

			m_pMeshListModel = new MeshListModel();
			m_pMeshListModel->GetSelectionModel()->OnSelectionChanged([this](const std::vector<Widgets::SelectionRow>& selected, const std::vector<Widgets::SelectionRow>& deselected)
				{
					MeshTableView_OnSelectionChanged(selected, deselected);
				});

			pMeshTableView->SetModel(m_pMeshListModel);
			pMeshTableView->SetColumnWidth(MeshListModel::Columns::Id, 120);
			pMeshTableView->SetColumnWidth(MeshListModel::Columns::Name, 300);
		}

		//bottom split : tab container for materials and logs
		Widgets::TabContainer* pTabContainer = new Widgets::TabContainer();
		pTabContainer->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		pLeftPanelSplit->AddBottomPanel(pTabContainer);

		Widgets::Tab* pMaterialTab = new Widgets::Tab();
		pTabContainer->AddTab("Material", pMaterialTab);

		Widgets::Layout* pMaterialLayout = new Widgets::Layout(0, 0, 0, 0);
		pMaterialLayout->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_STRETCH);
		pMaterialLayout->SetDirection(Widgets::Layout::Vertical);
		pMaterialTab->AddWidget(pMaterialLayout);

		pTabContainer->SetSelectedTab(0);

		//load all material
		Systems::AssetMgr& assetMgr = Systems::AssetMgr::Get();

		assetMgr.ForEachMetadata([this, pMaterialLayout](const Systems::AssetMetadata& metadata)
			{
				if (!metadata.IsA<Systems::MaterialInstanceAsset>())
					return;

				//create entry
				int materialIndex = static_cast<int>(m_allMaterials.size());
				m_allMaterials.push_back(MaterialEntry());
				MaterialEntry& materialEntry = m_allMaterials.back();
				materialEntry.m_Id = metadata.GetAssetId();

				//material widget
				const int LINE_HEIGHT = 20;
				Widgets::Button* pButton = new Widgets::Button(0, LINE_HEIGHT, 0, 0);
				pButton->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_DEFAULT);
				pButton->OnClick([this, materialIndex]() -> bool { return OnMaterialClicked(materialIndex); });
				pMaterialLayout->AddWidget(pButton);

				const int LABEL_OFFSET_X = 10;
				Widgets::Label* pLabel = new Widgets::Label(LABEL_OFFSET_X, 0, 1, metadata.GetVirtualName());
				pButton->AddWidget(pLabel);
			});

		//by default use the first material
		if (!m_allMaterials.empty())
			m_materialId = m_allMaterials.front().m_Id;

		//world axis render target
		{
			const int WIDTH = 100;
			const int HEIGHT = 100;
			m_pWorldAxisRenderTarget = new Rendering::RenderTarget(WIDTH, HEIGHT, Rendering::BufferFormat::R16G16B16A16_FLOAT, Core::Vec4f(),
				Systems::RenderSettings::s_msaaSampleCount, Systems::RenderSettings::s_msaaQualityLevel);

			m_pWorldAxisTexture = new Rendering::Texture();
			float clearColor[4] = { 0, 0, 0, 0 };
			m_pWorldAxisTexture->InitAsRenderTarget(WIDTH, HEIGHT, clearColor, Rendering::BufferFormat::R16G16B16A16_FLOAT);
			m_pWorldAxisRTRatio = WIDTH / HEIGHT;
		}

		m_pWorldAxisIcon = new Widgets::Icon();
		m_pWorldAxisIcon->SetSize(Core::UInt2(100, 100));
		m_pWorldAxisIcon->SetTexture(m_pWorldAxisTexture);
		m_pViewport->AddWidget(m_pWorldAxisIcon);

		//projection
		float nearDistance = 0.1f;
		m_cameraProj = Core::Mat44f::CreatePerspective(FOV_RAD, m_aspectRatio, nearDistance, 1000.f);

		ComputeCameraPositionAndView();

		//gizmo
		m_pGizmoModel = new GizmoModelAttachPoint();

		m_pGizmo = new GizmoWidget();
		m_pGizmo->SetEnable(true);
		m_pGizmo->SetModel(m_pGizmoModel);

		MeshEditorModule& meshModule = MeshEditorModule::Get();
		meshModule.OnMeshCreated([this](const Systems::AssetMetadata& metadata) { Module_OnMeshCreated(metadata); });
		meshModule.OnMeshRenamed([this](const Systems::AssetMetadata& metadata) { m_pMeshListModel->OnMeshRenamed(metadata); });
		meshModule.OnBeforeMeshDeleted([this](const Systems::AssetMetadata& metadata) { m_pMeshListModel->RemoveRow(metadata.GetAssetId()); });
	}

	bool MeshEditor::OnMaterialClicked(int entryIndex)
	{
		const MaterialEntry& materialEntry = m_allMaterials[entryIndex];
		m_materialId = materialEntry.m_Id;
		Systems::AssetUtil::LoadAsset<Systems::MaterialInstanceAsset>(m_materialId, Systems::LoadingDomain::EDITOR);

		return true;
	}

	void MeshEditor::OnClicked_File_Save()
	{
		if (!m_pSelectedMesh)
			return;

		bool res = MeshEditorModule::Get().SaveMesh(m_pSelectedMesh->GetId());

		const Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(m_pSelectedMesh->GetId());
		if (!pMetadata)
		{
			Core::LogModule::Get().LogError("Failed to find metadata for asset %s", m_pSelectedMesh->GetId().ToString().c_str());
			return;
		}

		if(res)
			Core::LogModule::Get().LogInfo("Mesh %s saved.", pMetadata->GetVirtualName().c_str());
		else
			Core::LogModule::Get().LogError("Failed to save mesh %s.", pMetadata->GetVirtualName().c_str());
	}

	void MeshEditor::OnClicked_File_Import()
	{
		std::string filename;
		bool res = Os::OpenFileDialog(filename);
		if (!res)
			return;

		MeshEditorModule::Get().ImportMesh(filename);
	}

	void MeshEditor::OnClicked_File_Reimport()
	{
		const Widgets::SelectionModel* pSelectionModel = m_pMeshListModel->GetSelectionModel();
		if (!pSelectionModel)
			return;

		const std::list<Widgets::SelectionRow>& rows = pSelectionModel->GetSelectedRows();
		if (rows.empty())
		{
			Core::LogModule::Get().LogError("Can't reimport mesh because there is no selection.");
			return;
		}
		
		MeshEditorModule& module = MeshEditorModule::Get();
		Systems::AssetMgr& assetMgr = Systems::AssetMgr::Get();

		for (const Widgets::SelectionRow& row : rows)
		{
			Systems::NewAssetId id = m_pMeshListModel->GetAssetId(row.GetStartIndex());
			if (!id.IsValid())
				continue;

			const Systems::AssetMetadata* pMetadata = assetMgr.GetMetadata(id);
			if (!pMetadata)
			{
				Core::LogModule::Get().LogError("Failed to find metadata for asset %s", m_pSelectedMesh->GetId().ToString().c_str());
				continue;
			}

			bool importResult = module.ReimportMesh(id);
			if (!importResult)
				Core::LogModule::Get().LogError("Failed to reimport %s", pMetadata->GetVirtualName().c_str());
			else
				Core::LogModule::Get().LogInfo("Mesh %s reimported.", pMetadata->GetVirtualName().c_str());
		}
	}

	void MeshEditor::OnClicked_File_Rename()
	{
		if (!m_pSelectedMesh)
			return;

		Systems::NewAssetId selectedMeshId = m_pSelectedMesh->GetId();
		Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(selectedMeshId);
		if (!pMetadata)
			return;

		const int BUFFER_SIZE = 256;
		char buffer[BUFFER_SIZE] = { '\0' };
		snprintf(buffer, BUFFER_SIZE, "Rename texture %s", pMetadata->GetVirtualName().c_str());

		UserInputDialog* pDialog = new UserInputDialog(buffer, pMetadata->GetVirtualName());
		pDialog->OnInputValidated([selectedMeshId](const std::string& input)
			{
				MeshEditorModule::Get().RenameMesh(selectedMeshId, input);
			});
		pDialog->Open();
	}

	void MeshEditor::OnClicked_File_Delete()
	{
		if (!m_pSelectedMesh)
			return;

		Systems::NewAssetId selectedAssetId = m_pSelectedMesh->GetId();

		Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(selectedAssetId);
		if (!pMetadata)
			return;

		const int BUFFER_SIZE = 256;
		char buffer[BUFFER_SIZE] = { '\0' };
		snprintf(buffer, BUFFER_SIZE, "Are you sure you want to delete the mesh %s?", pMetadata->GetVirtualName().c_str());

		OkCancelDialog* pDialog = new OkCancelDialog("Delete", buffer);
		pDialog->OnOk([selectedAssetId]() { MeshEditorModule::Get().DeleteMesh(selectedAssetId); });
		pDialog->Open();
	}

	void MeshEditor::Viewport_OnUpdate()
	{
		Inputs::InputMgr& inputs = Inputs::InputMgr::Get();
		if (inputs.IsMouseRightButtonDown())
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

		ComputeCameraPositionAndView();

		{
			Core::Int2 mouseAbsPos = Inputs::InputMgr::Get().GetMousePosition();

			//clamp mouse abs position to the viewport
			Core::UInt2 clampedMousePos;
			if (mouseAbsPos.x < m_pViewport->GetScreenX())
				clampedMousePos.x = m_pViewport->GetScreenX();
			else if (mouseAbsPos.x > static_cast<int32_t>(m_pViewport->GetScreenX() + m_pViewport->GetWidth()))
				clampedMousePos.x = m_pViewport->GetScreenX() + m_pViewport->GetWidth();
			else
				clampedMousePos.x = mouseAbsPos.x;

			if (mouseAbsPos.y < m_pViewport->GetScreenY())
				clampedMousePos.y = m_pViewport->GetScreenY();
			else if (mouseAbsPos.y > static_cast<int32_t>(m_pViewport->GetScreenY() + m_pViewport->GetHeight()))
				clampedMousePos.y = m_pViewport->GetScreenY() + m_pViewport->GetHeight();
			else
				clampedMousePos.y = mouseAbsPos.y;

			Core::Vec4f mouse3dPosition = m_pViewport->Compute3dPosition(clampedMousePos, m_cameraView, m_cameraProj);
			
			m_pGizmo->Update(mouse3dPosition, m_cameraPosition, FOV_RAD);
			
			bool selectAttachPoint = !m_pGizmo->IsHovering() && !m_pGizmo->IsManipulating();

			if (m_pSelectedMesh && inputs.IsMouseLeftButtonDown() && selectAttachPoint)
			{
				m_selectedAttachPoint = UINT32_MAX;
				m_pGizmoModel->SetAttachPoint(m_pSelectedMesh, UINT32_MAX);

				Core::Vec4f rayDirection = mouse3dPosition - m_cameraPosition;
				rayDirection.Normalize();
				Core::Ray ray(m_cameraPosition, rayDirection);

				Core::Array<Systems::AttachPoint>& attachPointList = m_pSelectedMesh->GetAttachPoints();
				for(uint32_t ii = 0; ii < attachPointList.GetSize(); ++ii)
				{
					Systems::AttachPoint& attachPoint = attachPointList[ii];

					const float BOX_SIZE = 0.5f;
					Core::Aabb box(attachPoint.GetLocator().GetTranslation() - Core::Vec4f(BOX_SIZE, BOX_SIZE, BOX_SIZE, 0),
						attachPoint.GetLocator().GetTranslation() + Core::Vec4f(BOX_SIZE, BOX_SIZE, BOX_SIZE, 0));
					bool res = Core::Intersection::RayVsAabb(ray, box);
					if (res && m_selectedAttachPoint != ii)
					{
						m_selectedAttachPoint = ii;
						m_pGizmoModel->SetAttachPoint(m_pSelectedMesh, m_selectedAttachPoint);
						break;
					}
				}
			}
			
		}
	}

	void MeshEditor::Viewport_OnRender()
	{
		Systems::RenderableScene scene;
		scene.m_camera.m_fov = FOV_RAD;
		scene.m_camera.m_position = m_cameraPosition;
		scene.m_camera.m_proj = m_cameraProj;
		scene.m_camera.m_view = m_cameraView;
		scene.m_time = Systems::Clock::Get().GetApplicationTime();

		if (m_pSelectedMesh)
		{
			//render the mesh
			Systems::RenderableObject& obj = scene.m_opaqueObjects.PushBackDefault();
			obj.m_pMesh = m_pSelectedMesh->GetRenderingMesh();

			Systems::MaterialInstanceAsset* pMaterial = Systems::AssetUtil::GetAsset<Systems::MaterialInstanceAsset>(m_materialId, Systems::LoadingDomain::EDITOR);
			obj.m_pMaterial = pMaterial;

			obj.m_view = Systems::RenderView::Game;

			Core::Mat44f world = Core::Mat44f::CreateIdentity();
			obj.m_worldTx = world;
		}

		m_pRenderPassBase->PreRender(scene);
		m_pRenderPassBase->Render(scene);

		//render the attach points
		if (m_pSelectedMesh)
		{
			Core::Mat44f viewProj = m_cameraView * m_cameraProj;
			for (const Systems::AttachPoint& attachPoint : m_pSelectedMesh->GetAttachPoints())
			{
				const Core::Sqt& sqt = attachPoint.GetLocator();
				RenderAttachPoint(sqt.GetMatrix(), viewProj);
			}

			m_pGizmo->Render(viewProj, m_cameraPosition, FOV_RAD);
		}

		m_pRenderPassBase->PostRender(scene);

		//now copy the base pass to the viewport
		m_pViewport->BeginScene();

		{
			Rendering::RenderTarget* pFinalRT = m_pRenderPassBase->GetRenderTarget();
			Rendering::Texture* pFinalTexture = pFinalRT->GetColorTexture();
			pFinalTexture->TransitionToShaderResource();

			Rendering::RenderModule& renderer = Rendering::RenderModule::Get();
			renderer.BindMaterial(*m_pCopyPso, *m_pCopyRootSig);

			{
				ID3D12DescriptorHeap* pSrv = pFinalTexture->GetSRV();
				ID3D12DescriptorHeap* pDescriptorHeap[] = { pSrv };

				//I should have only 2 giant descriptor heaps, one for cbv,srv,uav and another one for sampler.
				renderer.GetRenderCommandList()->SetDescriptorHeaps(_countof(pDescriptorHeap), pDescriptorHeap);
				renderer.GetRenderCommandList()->SetGraphicsRootDescriptorTable(0, pSrv->GetGPUDescriptorHandleForHeapStart());
			}

			renderer.RenderNoBufferTriangle();
		}

		m_pViewport->EndScene();
	}

	void MeshEditor::Viewport_OnPreRender()
	{
		Rendering::RenderModule& renderer = Rendering::RenderModule::Get();
		Core::Vec4f dir = m_cameraTarget - m_cameraPosition;
		dir.Normalize();
		const float CAMERA_DISTANCE = 10;
		Core::Mat44f view = Core::Mat44f::CreateView(dir * -CAMERA_DISTANCE, dir, Core::Vec4f(0, 1, 0, 0));
		Core::Mat44f proj = Core::Mat44f::CreatePerspective(45 * Core::PI_OVER_180, m_pWorldAxisRTRatio, 0.1f, 1000);
		Core::Mat44f viewProj = view * proj;

		m_pWorldAxisRenderTarget->BeginScene();

		DirectX::XMMATRIX identity = DirectX::XMMatrixIdentity();

		constexpr float SCALE_LENGTH = 2;
		constexpr float SCALE_DIAMETER = 0.5;
		constexpr float HALF_SCALE_LENGTH = SCALE_LENGTH * 0.5f;
		Core::Mat44f scale = Core::Mat44f::CreateScaleMatrix(SCALE_DIAMETER, SCALE_LENGTH, SCALE_DIAMETER);

		//x axis
		{
			Core::Mat44f translation = Core::Mat44f::CreateTranslationMatrix(HALF_SCALE_LENGTH, 0, 0);

			//rotate everything 90 degres around z axis
			Core::Mat44f rotation = Core::Mat44f::CreateRotationZ(-Core::PI_OVER_TWO);

			Core::Float4 red(1, 0, 0, 1);
			Systems::DebugRenderer::RenderPrimitiveCylinder(scale * rotation * translation * viewProj, red, false);
		}

		//y axis
		{
			Core::Mat44f translation = Core::Mat44f::CreateTranslationMatrix(0, HALF_SCALE_LENGTH, 0);
			Core::Float4 green(0, 1, 0, 1);

			Systems::DebugRenderer::RenderPrimitiveCylinder(scale * translation * viewProj, green, false);
		}

		//z axis
		{
			Core::Mat44f translation = Core::Mat44f::CreateTranslationMatrix(0, 0, HALF_SCALE_LENGTH);

			//rotate everything 90 degres around z axis
			Core::Mat44f rotation = Core::Mat44f::CreateRotationX(Core::PI_OVER_TWO);

			Core::Float4 blue(0, 0, 1, 1);
			Systems::DebugRenderer::RenderPrimitiveCylinder(scale * rotation * translation * viewProj, blue, false);
		}

		m_pWorldAxisRenderTarget->EndScene();

		//now resolve the msaa back buffer
		Rendering::Texture* pSrcTexture = m_pWorldAxisRenderTarget->GetColorTexture();
		pSrcTexture->TransitionTo(Rendering::BufferState::RESOLVE_SOURCE);

		m_pWorldAxisTexture->TransitionTo(Rendering::BufferState::RESOLVE_DEST);
		m_pWorldAxisTexture->ResolveSubresource(pSrcTexture);

		m_pWorldAxisTexture->TransitionToShaderResource();
	}

	void MeshEditor::MeshTableView_OnSelectionChanged(const std::vector<Widgets::SelectionRow>& selected, const std::vector<Widgets::SelectionRow>& deselected)
	{
		m_selectedAttachPoint = UINT32_MAX;
		m_pGizmoModel->SetAttachPoint(nullptr, UINT32_MAX);

		if (selected.empty())
		{
			m_pPopulator->Populate(nullptr);
			m_pSelectedMesh = nullptr;
			return;
		}

		const Widgets::SelectionRow& selectedRow = selected[0];
		Systems::NewAssetId meshId = m_pMeshListModel->GetAssetId(selectedRow.GetStartIndex());

		m_pSelectedMesh = Systems::AssetUtil::LoadAsset<Systems::MeshAsset>(meshId, Systems::LoadingDomain::EDITOR);

		//Make sure the material is loaded
		Systems::AssetUtil::LoadAsset<Systems::MaterialInstanceAsset>(m_materialId, Systems::LoadingDomain::EDITOR);

		m_pPopulator->Populate(m_pSelectedMesh);
	}

	void MeshEditor::ComputeCameraPositionAndView()
	{
		//view
		Core::Vec4f cameraUp(0, 1, 0, 1);
		Core::Vec4f cameraLookAt(0, 0, 0, 1);

		//calculate the camera position
		Core::Mat44f rotY = Core::Mat44f::CreateRotationY(m_cameraEuler.GetY());
		Core::Mat44f rotX = Core::Mat44f::CreateRotationX(m_cameraEuler.GetX());
		Core::Mat44f orientation = rotX * rotY;

		Core::Mat44f tx = Core::Mat44f::CreateTranslationMatrix(Core::Vec4f(0, 0, m_cameraDistance, 1));

		Core::Mat44f txPos = tx * orientation;
		m_cameraPosition = m_cameraTarget * txPos;

		Core::Vec4f cameraDirection = cameraLookAt - m_cameraPosition;

		m_cameraView = Core::Mat44f::CreateView(m_cameraPosition, cameraDirection, cameraUp);
	}

	void MeshEditor::Module_OnMeshCreated(const Systems::AssetMetadata& metadata)
	{
		m_pMeshListModel->AddRow(metadata);
		m_pMeshListModel->SetSelection(metadata);
	}
}
