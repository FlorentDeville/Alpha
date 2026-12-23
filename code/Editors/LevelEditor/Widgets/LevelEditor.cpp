/********************************************************************************/
/* Copyright (C) 2023 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Editors/LevelEditor/Widgets/LevelEditor.h"

#include "Core/Log/LogModule.h"
#include "Core/Math/Constants.h"

#include "Editors/EditorParameter.h"
#include "Editors/LevelEditor/LevelEditorModule.h"
#include "Editors/LevelEditor/LevelListModel.h"
#include "Editors/LevelEditor/SceneTreeModel.h"
#include "Editors/LevelEditor/SelectionMgr.h"
#include "Editors/LevelEditor/Widgets/LevelEditorViewportWidget.h"

#include "Editors/EditorManager.h"
#include "Editors/Widgets/Dialog/Model/ClassListModel.h"
#include "Editors/Widgets/Dialog/OkCancelDialog.h"
#include "Editors/Widgets/Dialog/TableDialog.h"
#include "Editors/Widgets/Dialog/UserInputDialog.h"
#include "Editors/Widgets/Gizmo/GizmoModelGameObject.h"
#include "Editors/Widgets/Gizmo/GizmoWidget.h"
#include "Editors/Widgets/PropertyGrid/ItemFactory/PropertyGridItemFactory_Transform.h"
#include "Editors/Widgets/PropertyGrid/PropertyGridPopulator.h"
#include "Editors/Widgets/PropertyGrid/PropertyGridWidget.h"

#include "Inputs/InputMgr.h"

#include "Rendering/RenderModule.h"

#include "Systems/Assets/AssetMgr.h"
#include "Systems/Clock/Clock.h"
#include "Systems/Game/GameMgr.h"
#include "Systems/Game/Subsystems/Clock/IClockSubsystem.h"
#include "Systems/Game/GameContext.h"
#include "Systems/Objects/GameObject.h"

#include "Widgets/Container.h"
#include "Widgets/Button.h"
#include "Widgets/Label.h"
#include "Widgets/Layout.h"
#include "Widgets/Menu.h"
#include "Widgets/MenuBar.h"
#include "Widgets/MenuItem.h"
#include "Widgets/ModalWindow.h"
#include "Widgets/Models/SelectionModel.h"
#include "Widgets/Models/SelectionRow.h"
#include "Widgets/SplitVertical.h"
#include "Widgets/Tab.h"
#include "Widgets/TabContainer.h"
#include "Widgets/TextBox.h"
#include "Widgets/WidgetMgr.h"
#include "Widgets/Widgets/Frame.h"
#include "Widgets/Widgets/TableView.h"
#include "Widgets/Widgets/TreeView.h"

namespace Editors
{
	LevelEditor::LevelEditor()
		: BaseEditor()
		, m_enableViewportControl(false)
		, m_pSceneTreeFrame(nullptr)
		, m_pLeftSplit(nullptr)
		, m_selectedLevelInLevelList()
		, m_pLeftTabContainer(nullptr)
		, m_pLevelTableView(nullptr)
		, m_pLevelListModel(nullptr)
		, m_pSnapItem(nullptr)
		, m_pSplit(nullptr)
		, m_pViewport(nullptr)
		, m_pSceneTree(nullptr)
		, m_pSceneTreeModel(nullptr)
		, m_pPropertyGridWidget(nullptr)
		, m_pPropertyGridPopulator(nullptr)
		, m_sceneTreeTabId()
		, m_levelBrowserTabId()
		, m_pDisplayCollision(nullptr)
	{ }

	LevelEditor::~LevelEditor()
	{
		delete m_pPropertyGridPopulator;
		m_pPropertyGridPopulator = nullptr;
	}

	void LevelEditor::CreateEditor(const EditorParameter& param)
	{
		CreateDefaultWidgets(param.m_pParent, "Level");

		//create the render target
		int width = 1280;
		int height = 720;

		CreateMenuFile(m_pMenuBar);
		CreateMenuEdit(m_pMenuBar);
		CreateMenuTransformation(m_pMenuBar);
		CreateMenuGame(m_pMenuBar);
		CreateMenuDisplay(m_pMenuBar);
		CreateMenuWindows(m_pMenuBar);

		//create the split between viewport and right panel
		m_pSplit = new Widgets::SplitVertical();
		m_pSplit->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		m_pSplit->SetRightPanelWidth(400);
		m_pSplit->SetResizePolicy(Widgets::SplitVertical::KeepRightSize);
		m_pInternalLayout->AddWidget(m_pSplit);

		m_pViewport = new LevelEditorViewportWidget(width, height);
		m_pViewport->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		m_pViewport->GetGizmoWidget()->SetEnable(false);
		m_pViewport->OnMouseEnter([this](const Widgets::MouseEvent& ev) -> bool { m_pViewport->SetFocus(); return true; });

		//create split between viewport and left panel
		m_pLeftSplit = new Widgets::SplitVertical();
		m_pLeftSplit->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		m_pLeftSplit->SetLeftPanelWidth(300);
		m_pLeftSplit->SetResizePolicy(Widgets::SplitVertical::KeepLeftSize);
		m_pLeftSplit->AddRightPanel(m_pViewport);


		m_pSplit->AddLeftPanel(m_pLeftSplit);

		CreateGameObjectPropertyGrid(m_pSplit);

		m_pLeftTabContainer = new Widgets::TabContainer(false);
		m_pLeftSplit->AddLeftPanel(m_pLeftTabContainer);

		CreateSceneTreeViewer(m_pLeftTabContainer);
		CreateLevelBrowser(m_pLeftTabContainer);

		//gizmo callback registration
		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		SelectionMgr* pSelectionMgr = levelEditorModule.GetSelectionMgr();
		pSelectionMgr->OnClear([this]() { OnSelectionCleared_Gizmo(); });
		pSelectionMgr->OnItemAdded([this](const Core::Guid& nodeGuid) { OnAddedToSelection_Gizmo(nodeGuid); });
		pSelectionMgr->OnItemRemoved([this](const Core::Guid& nodeGuid) { OnRemovedFromSelection_Gizmo(nodeGuid); });

		levelEditorModule.OnNewLevel([this](const Systems::AssetMetadata& metadata) {  m_pLevelListModel->AddNewLevel(metadata); });
		levelEditorModule.OnBeforeDeleteLevel([this](const Systems::AssetMetadata& metadata) { OnLevelEditorModule_BeforeDeleteLevel(metadata); });
		levelEditorModule.OnRenameLevel([this](Systems::NewAssetId id, const std::string& newName) { OnLevelEditorModule_RenameLevel(id, newName); });
		levelEditorModule.OnOpenLevel([this]() { OnLevelEditorModule_OpenLevel(); });
		levelEditorModule.OnClosedLevel([this](Systems::NewAssetId id) { OnLevelEditorModule_ClosedLevel(id); });
		levelEditorModule.OnAddGameObject([this](const Systems::GameObject* pGo, const Systems::GameObject* pGoParent) { OnLevelEditorModule_AddGameObject(pGo, pGoParent); });
		levelEditorModule.OnBeforeDeleteGameObject([this](const Core::Guid& guid) { OnLevelEditorModule_DeleteGameObject(guid); });
		levelEditorModule.OnReparentGameObject([this](const Systems::GameObject* pGo, const Systems::GameObject* pGoOldParent, const Systems::GameObject* pGoNewParent) { OnLevelEditorModule_ReparentGameObject(pGo, pGoOldParent, pGoNewParent); });
	}

	void LevelEditor::CreateMenuFile(Widgets::MenuBar* pMenuBar)
	{
		Widgets::Menu* pEditMenu = pMenuBar->AddMenu("File");

		Widgets::MenuItem* pNewItem = pEditMenu->AddMenuItem("New Level...");
		pNewItem->SetShortcut("Ctrl+N");
		pNewItem->OnClick([this]() { OnClickFileMenu_NewLevel(); });

		Widgets::MenuItem* pOpenItem = pEditMenu->AddMenuItem("Open");
		pOpenItem->SetShortcut("Ctrl+O");
		pOpenItem->OnClick([this]() { OnClickFileMenu_OpenLevel(); });

		Widgets::MenuItem* pSaveItem = pEditMenu->AddMenuItem("Save");
		pSaveItem->SetShortcut("Ctrl+S");
		pSaveItem->OnClick([this]() { OnClickFileMenu_SaveLevel(); });

		Widgets::MenuItem* pClosedItem = pEditMenu->AddMenuItem("Close");
		pClosedItem->SetShortcut("Ctrl+F4");
		pClosedItem->OnClick([this]() { OnClickFileMenu_CloseLevel(); });

		Widgets::MenuItem* pRenameItem = pEditMenu->AddMenuItem("Rename...");
		pRenameItem->SetShortcut("F2");
		pRenameItem->OnClick([this]() { OnClickFileMenu_RenameLevel(); });

		Widgets::MenuItem* pDeleteItem = pEditMenu->AddMenuItem("Delete Level...");
		pDeleteItem->SetShortcut("Del");
		pDeleteItem->OnClick([this]() { OnClickFileMenu_DeleteLevel(); });

		Editors::LevelEditorModule& levelEditorModule = Editors::LevelEditorModule::Get();
		levelEditorModule.OnNewLevel([pSaveItem](const Systems::AssetMetadata& metadata) { pSaveItem->SetText("Save"); });
		levelEditorModule.OnOpenLevel([pSaveItem]() { pSaveItem->SetText("Save " + Editors::LevelEditorModule::Get().GetCurrentLoadedLevelName()); });
		levelEditorModule.OnSaveLevel([pSaveItem]() { pSaveItem->SetText("Save " + Editors::LevelEditorModule::Get().GetCurrentLoadedLevelName()); });
	}

	void LevelEditor::CreateMenuEdit(Widgets::MenuBar* pMenuBar)
	{
		Widgets::Menu* pEditMenu = pMenuBar->AddMenu("Edit");

		Widgets::MenuItem* pAddItem = pEditMenu->AddMenuItem("Add Game Object...");
		pAddItem->SetShortcut("Ctrl+N");
		pAddItem->OnClick([this]() { OnClickEditMenu_AddGameObject(); });

		Widgets::MenuItem* pDeleteItem = pEditMenu->AddMenuItem("Delete Game Object");
		pDeleteItem->SetShortcut("Del");
		pDeleteItem->OnClick([this]() { OnClickEditMenu_DeleteGameObject(); });

		Widgets::MenuItem* pRenameItem = pEditMenu->AddMenuItem("Rename Game Object...");
		pRenameItem->SetShortcut("F2");
		pRenameItem->OnClick([this]() { OnClickEditMenu_RenameGameObject(); });

		Widgets::MenuItem* pDuplicateItem = pEditMenu->AddMenuItem("Duplicate");
		pDuplicateItem->SetShortcut("Ctrl+D");
		pDuplicateItem->OnClick([this]() { OnClickEditMenu_DuplicateGameObject(); });

		Widgets::MenuItem* pReparentItem = pEditMenu->AddMenuItem("Reparent Game Object...");
		pReparentItem->OnClick([this]() { OnClickEditMenu_ReparentGameObject(); });
	}

	void LevelEditor::CreateMenuTransformation(Widgets::MenuBar* pMenuBar)
	{
		Widgets::Menu* pTransformMenu = pMenuBar->AddMenu("Transformation");

		Widgets::MenuItem* pSelectionItem = pTransformMenu->AddMenuItem("Selection");
		pSelectionItem->SetShortcut("Q");
		pSelectionItem->OnClick([this]() { OnClick_SetGizmoModeSelection(); });

		Widgets::MenuItem* pTranslateItem = pTransformMenu->AddMenuItem("Translate");
		pTranslateItem->SetShortcut("W");
		pTranslateItem->OnClick([this]() { OnClick_SetGizmoModeTranslate(); });

		Widgets::MenuItem* pRotateItem = pTransformMenu->AddMenuItem("Rotate");
		pRotateItem->SetShortcut("E");
		pRotateItem->OnClick([this]() { OnClick_SetGizmoModeRotation(); });

		Widgets::MenuItem* pScaleItem = pTransformMenu->AddMenuItem("Scale");
		pScaleItem->SetShortcut("R");
		pScaleItem->OnClick([this]() { m_pViewport->GetGizmoWidget()->SetManipulatorMode(GizmoWidget::kScale); });

		pTransformMenu->AddSeparator();

		m_pSnapItem = pTransformMenu->AddMenuItem("Snap");
		m_pSnapItem->OnClick([this]() { OnClickTransformationMenu_Snap(); });

		Widgets::MenuItem* pSnapSeetings = pTransformMenu->AddMenuItem("Snap Settings...");
		pSnapSeetings->OnClick([this]() { OnClickTransformationMenu_SnapSettings(); });
	}

	void LevelEditor::CreateMenuGame(Widgets::MenuBar* pMenuBar)
	{
		Widgets::Menu* pMenu = pMenuBar->AddMenu("Game");

		Widgets::MenuItem* pPlayItem = pMenu->AddMenuItem("Play");
		pPlayItem->SetShortcut("Ctrl+F5");
		pPlayItem->OnClick([this]() { OnClickGameMenu_Play(); });
	}

	void LevelEditor::CreateMenuWindows(Widgets::MenuBar* pMenuBar)
	{
		Widgets::Menu* pMenu = pMenuBar->AddMenu("Windows");

		Widgets::MenuItem* pSceneTreeItem = pMenu->AddMenuItem("Scene Tree");
		pSceneTreeItem->OnClick([this]() { CreateSceneTreeViewer(m_pLeftTabContainer); });

		Widgets::MenuItem* pEntityItem = pMenu->AddMenuItem("Game Object Properties");
		pEntityItem->OnClick([this]() { CreateGameObjectPropertyGrid(m_pSplit); });
	}

	void LevelEditor::CreateMenuDisplay(Widgets::MenuBar* pMenuBar)
	{
		Widgets::Menu* pMenu = pMenuBar->AddMenu("Display");

		m_pDisplayCollision = pMenu->AddMenuItem("Collision");
		m_pDisplayCollision->OnClick([this]() { OnClickDisplayMenu_Collision(); });
	}

	void LevelEditor::CreateGameObjectPropertyGrid(Widgets::SplitVertical* pSplit)
	{
		Widgets::Frame* pFrame = new Widgets::Frame("Game Object Properties");
		pSplit->AddRightPanel(pFrame);

		Widgets::Layout* pLayout = new Widgets::Layout(0, 0, 0, 0);
		pLayout->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		pLayout->SetDirection(Widgets::Layout::Vertical);

		pFrame->AddWidget(pLayout);

		m_pPropertyGridWidget = new PropertyGridWidget();
		pLayout->AddWidget(m_pPropertyGridWidget);

		m_pPropertyGridPopulator = new PropertyGridPopulator();
		m_pPropertyGridPopulator->Init(m_pPropertyGridWidget);
		m_pPropertyGridPopulator->RegisterItemFactory(Core::TypeResolver<Systems::TransformComponent>::GetTypenameSid(), new PropertyGridItemFactory_Transform());

		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		SelectionMgr* pSelectionMgr = levelEditorModule.GetSelectionMgr();

		pSelectionMgr->OnClear([this]() { OnSelectionCleared_GameObjectProperties(); });
		pSelectionMgr->OnItemAdded([this](const Core::Guid& guid) { OnAddedToSelection_GameObjectProperties(guid); });
		pSelectionMgr->OnItemRemoved([this](const Core::Guid& guid) { OnRemovedFromSelection_GameObjectProperties(guid); });
	}

	void LevelEditor::CreateSceneTreeViewer(Widgets::TabContainer* pParent)
	{
		if (m_pSceneTreeFrame != nullptr)
			return;

		const std::string title = "Scene Tree";
		m_sceneTreeTabId = SID(title);

		m_pSceneTreeFrame = new Widgets::Frame(title);
		m_pSceneTreeFrame->OnClose([this, pParent]() 
			{ 
				pParent->CloseTab(m_pSceneTreeFrame); 
				m_pSceneTreeFrame = nullptr; 
				m_sceneTreeTabId = Core::INVALID_SID;
			});

		pParent->AddTab(title, m_pSceneTreeFrame);

		m_pSceneTree = new Widgets::TreeView();
		m_pSceneTree->SetMultiSelection(true);
		m_pSceneTree->SetColumnWidth(SceneTreeModel::Columns::Name, 150);
		m_pSceneTree->OnDropItem([this](const Widgets::ModelIndex& index, const Widgets::ModelIndex& parent) { OnSceneTreeView_OnDropItem(index, parent); });

		m_pSceneTreeFrame->AddWidget(m_pSceneTree);

		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		SelectionMgr* pSelectionMgr = levelEditorModule.GetSelectionMgr();

		pSelectionMgr->OnClear([this]() { OnSelectionCleared_SceneTree(); });
		pSelectionMgr->OnItemAdded([this](const Core::Guid& guid) { OnAddedToSelection_SceneTree(guid); });
		pSelectionMgr->OnItemRemoved([this](const Core::Guid& guid) { OnRemovedFromSelectionSceneTree(guid); });
	}

	void LevelEditor::CreateLevelBrowser(Widgets::TabContainer* pParent)
	{
		const char* pTitle = "Level Browser";
		m_levelBrowserTabId = SID(pTitle);

		Widgets::Frame* pLevelBrowser = new Widgets::Frame(pTitle);
		pParent->AddTab(pTitle, pLevelBrowser);

		m_pLevelTableView = new Widgets::TableView();
		pLevelBrowser->AddWidget(m_pLevelTableView);

		m_pLevelListModel = new LevelListModel();
		m_pLevelTableView->SetModel(m_pLevelListModel);
		m_pLevelTableView->SetColumnWidth(LevelListModel::Id, 120);
		m_pLevelTableView->SetColumnWidth(LevelListModel::Name, 200);

		Widgets::SelectionModel* pSelectionModel = m_pLevelListModel->GetSelectionModel();
		pSelectionModel->OnSelectionChanged([this](const std::vector<Widgets::SelectionRow>& selected, const std::vector<Widgets::SelectionRow>& deselected) 
			{
				if (!selected.empty())
				{
					Systems::NewAssetId id = m_pLevelListModel->GetAssetId(selected[0].GetStartIndex());
					if (id.IsValid())
					{
						m_selectedLevelInLevelList = id;
						return;
					}
				}

				if (!deselected.empty())
				{
					m_selectedLevelInLevelList = Systems::NewAssetId::INVALID;
				}
			});
	}

	void LevelEditor::CreateRenameModalWindow(const std::function<void(const std::string& newName)>& callback) const
	{
		//show a modal window to enter the entity name
		Widgets::ModalWindow* pWindow = new Widgets::ModalWindow("Entity Name");
		pWindow->SetSize(Core::UInt2(500, 70));
		pWindow->SetSizeStyle(Widgets::HSIZE_DEFAULT, Widgets::VSIZE_DEFAULT);
		pWindow->SetPositionStyle(Widgets::Widget::HPOSITION_STYLE::CENTER, Widgets::Widget::VPOSITION_STYLE::MIDDLE);

		//vlayout
		Widgets::Layout* pVLayout = new Widgets::Layout();
		pVLayout->SetDirection(Widgets::Layout::Vertical);
		pVLayout->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		pWindow->AddWidget(pVLayout);

		//text box for the name of the entity
		Widgets::TextBox* pNameTextBox = new Widgets::TextBox();
		pNameTextBox->SetSize(Core::UInt2(0, 20));
		pNameTextBox->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_DEFAULT);

		pNameTextBox->OnValidate([this, callback](const std::string& value) -> bool
			{
				callback(value);
				Widgets::WidgetMgr::Get().CloseModalWindow();
				return true;
			});
		pVLayout->AddWidget(pNameTextBox);

		//button ok escape
		Widgets::Layout* pHLayout = new Widgets::Layout();
		pHLayout->SetDirection(Widgets::Layout::Horizontal);
		pHLayout->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		pVLayout->AddWidget(pHLayout);

		Widgets::Button* pOkButton = new Widgets::Button(250, 25, 0, 0);
		Widgets::Label* pOkLabel = new Widgets::Label(0, 0, 1, "OK");
		pOkLabel->SetSizeStyle(Widgets::HSIZE_FIT, Widgets::VSIZE_FIT);
		pOkLabel->SetPositionStyle(Widgets::Widget::HPOSITION_STYLE::CENTER, Widgets::Widget::VPOSITION_STYLE::MIDDLE);
		pOkButton->AddWidget(pOkLabel);
		pOkButton->SetSizeStyle(Widgets::HSIZE_DEFAULT | Widgets::VSIZE_STRETCH);
		pOkButton->OnClick([this, pNameTextBox, callback]() -> bool
			{
				const std::string& text = pNameTextBox->GetText();
				callback(text);
				Widgets::WidgetMgr::Get().CloseModalWindow();
				return true;
			});
		pHLayout->AddWidget(pOkButton);

		Widgets::Button* pCancelButton = new Widgets::Button(250, 25, 0, 0);
		Widgets::Label* pCancelLabel = new Widgets::Label(0, 0, 1, "CANCEL");
		pCancelLabel->SetSizeStyle(Widgets::HSIZE_FIT, Widgets::VSIZE_FIT);
		pCancelLabel->SetPositionStyle(Widgets::Widget::HPOSITION_STYLE::CENTER, Widgets::Widget::VPOSITION_STYLE::MIDDLE);
		pCancelButton->AddWidget(pCancelLabel);
		pCancelButton->SetSizeStyle(Widgets::HSIZE_DEFAULT | Widgets::VSIZE_STRETCH);
		pCancelButton->OnClick([]() -> bool { Widgets::WidgetMgr::Get().CloseModalWindow(); return true; });
		pHLayout->AddWidget(pCancelButton);

		Widgets::WidgetMgr::Get().OpenModalWindow(pWindow);
		Widgets::WidgetMgr::Get().SetFocus(pNameTextBox);
	}

	void LevelEditor::OnClick_SetGizmoModeSelection()
	{
		//if right click, don't apply the mode
		Inputs::InputMgr& inputs = Inputs::InputMgr::Get();
		if (inputs.IsMouseRightButtonDown())
			return;

		GizmoWidget* pGizmo = m_pViewport->GetGizmoWidget();
		pGizmo->SetEnable(!pGizmo->IsEnabled());
	}

	void LevelEditor::OnClick_SetGizmoModeTranslate()
	{
		//if right click, don't apply the mode
		Inputs::InputMgr& inputs = Inputs::InputMgr::Get();
		if (inputs.IsMouseRightButtonDown())
			return;

		m_pViewport->GetGizmoWidget()->SetManipulatorMode(GizmoWidget::kTranslation);
	}

	void LevelEditor::OnClick_SetGizmoModeRotation()
	{
		//if right click, don't apply the mode
		Inputs::InputMgr& inputs = Inputs::InputMgr::Get();
		if (inputs.IsMouseRightButtonDown())
			return;

		m_pViewport->GetGizmoWidget()->SetManipulatorMode(GizmoWidget::kRotation);
	}

	void LevelEditor::OnSelectionCleared_GameObjectProperties()
	{
		m_pPropertyGridWidget->ClearAllItems();
	}

	void LevelEditor::OnAddedToSelection_GameObjectProperties(const Core::Guid& guid)
	{
		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		Systems::LevelAsset* pLevel = levelEditorModule.GetCurrentLoadedLevel();
		if (!pLevel)
			return;

		Systems::GameObject* pGo = pLevel->FindGameObject(guid);
		if (!pGo)
			return;

		m_pPropertyGridWidget->ClearAllItems();
		m_pPropertyGridPopulator->Populate(pGo);
	}

	void LevelEditor::OnRemovedFromSelection_GameObjectProperties(const Core::Guid& guid)
	{
		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		const SelectionMgr* pSelectionMgr = levelEditorModule.GetConstSelectionMgr();

		m_pPropertyGridWidget->ClearAllItems();

		const std::list<Core::Guid>& selectionList = pSelectionMgr->GetSelectionList();

		if (selectionList.empty())
			return;
		
		Systems::LevelAsset* pLevel = levelEditorModule.GetCurrentLoadedLevel();
		if (!pLevel)
			return;

		const Core::Guid& lastSelectedNodeGuid = selectionList.back();
		Systems::GameObject* pGo = pLevel->FindGameObject(lastSelectedNodeGuid);
		if (!pGo)
			return;

		m_pPropertyGridPopulator->Populate(pGo);
	}

	void LevelEditor::OnSelectionCleared_Gizmo()
	{
		GizmoModelGameObject* pGizmoModel = m_pViewport->GetGizmoModel();
		pGizmoModel->SetGameObject(nullptr);
	}

	void LevelEditor::OnAddedToSelection_Gizmo(const Core::Guid& nodeGuid)
	{
		GizmoModelGameObject* pGizmoModel = m_pViewport->GetGizmoModel();

		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		Systems::GameObject* pSelectedGo = levelEditorModule.GetCurrentLoadedLevel()->FindGameObject(nodeGuid);
		pGizmoModel->SetGameObject(pSelectedGo);
	}

	void LevelEditor::OnRemovedFromSelection_Gizmo(const Core::Guid& nodeGuid)
	{
		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		const SelectionMgr* pSelectionMgr = levelEditorModule.GetConstSelectionMgr();

		const std::list<Core::Guid>& selectionList = pSelectionMgr->GetSelectionList();
		if (selectionList.empty())
		{
			GizmoModelGameObject* pGizmoModel = m_pViewport->GetGizmoModel();
			pGizmoModel->SetGameObject(nullptr);

		}
		else
		{
			GizmoModelGameObject* pGizmoModel = m_pViewport->GetGizmoModel();
			LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
			Systems::GameObject* pSelectedGo = levelEditorModule.GetCurrentLoadedLevel()->FindGameObject(nodeGuid);
			pGizmoModel->SetGameObject(pSelectedGo);
		}
	}

	void LevelEditor::OnSelectionCleared_SceneTree()
	{
		if (!m_pSceneTreeModel)
			return;

		m_pSceneTreeModel->ClearSelection();
	}

	void LevelEditor::OnAddedToSelection_SceneTree(const Core::Guid& guid)
	{
		if (!m_pSceneTreeModel)
			return;

		m_pSceneTreeModel->SelectGameObject(guid);
	}

	void LevelEditor::OnRemovedFromSelectionSceneTree(const Core::Guid& guid)
	{
		if (!m_pSceneTreeModel)
			return;

		m_pSceneTreeModel->DeselectGameObject(guid);
	}

	void LevelEditor::OnClickFileMenu_NewLevel()
	{
		//The level browser and scene tree browser uses the same shortcuts. So to avoid triggering both commands
		//at the same time, I only trigger it for the enabled widget.
		if (!IsLevelBrowserEnabled())
			return;

		//modal windows are automatically deleted when closed,so no need to delete the dialog.
		UserInputDialog* pDialog = new UserInputDialog("New Asset Name");
		pDialog->OnInputValidated([this](const std::string& input)
			{
				Systems::LevelAsset* pLevel = LevelEditorModule::Get().CreateNewLevel(input);
			});
		pDialog->Open();
	}

	void LevelEditor::OnClickFileMenu_OpenLevel()
	{
		//The level browser and scene tree browser uses the same shortcuts. So to avoid triggering both commands
		//at the same time, I only trigger it for the enabled widget.
		if (!IsLevelBrowserEnabled())
			return;

		if (!m_selectedLevelInLevelList.IsValid())
			return;

		const Systems::Clock& clock = Systems::Clock::Get();
		float start = clock.GetRealApplicationTime();

		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		bool res = levelEditorModule.OpenLevel(m_selectedLevelInLevelList);

		const Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(m_selectedLevelInLevelList);
		assert(pMetadata);

		if (res)
		{
			m_pLeftTabContainer->SetSelectedTab(m_sceneTreeTabId);

			float end = clock.GetRealApplicationTime();
			float elapsedTime = end - start;

			Core::LogModule::Get().LogInfo("Level %s loaded in %f seconds.", pMetadata->GetVirtualName().c_str(), elapsedTime);
		}
		else
		{
			Core::LogModule::Get().LogError("Failed to load level %s.", pMetadata->GetVirtualName().c_str());
		}
	}

	void LevelEditor::OnClickFileMenu_SaveLevel()
	{
		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		Systems::NewAssetId id = levelEditorModule.GetCurrentLoadedLevelAssetId();
		if (!id.IsValid())
		{
			Core::LogModule::Get().LogError("Can't save. No level loaded.");
			return;
		}

		const Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(id);
		if (!pMetadata)
		{
			Core::LogModule::Get().LogError("Failed to find level with id %s", id.ToString().c_str());
			return;
		}

		bool res = levelEditorModule.SaveLevel();

		if(!res)
			Core::LogModule::Get().LogError("Failed to save level %s", pMetadata->GetVirtualName().c_str());
		else
			Core::LogModule::Get().LogInfo("Level %s saved.", pMetadata->GetVirtualName().c_str());
		
	}

	void LevelEditor::OnClickFileMenu_CloseLevel()
	{
		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		levelEditorModule.CloseLevel();
	}

	void LevelEditor::OnClickFileMenu_DeleteLevel()
	{
		//The level browser and scene tree browser uses the same shortcuts. So to avoid triggering both commands
		//at the same time, I only trigger it for the enabled widget.
		if (!IsLevelBrowserEnabled())
			return;

		OkCancelDialog* pDialog = new OkCancelDialog("Delete", "Are you sure you want to delete this level?");
		pDialog->OnOk([this]() { LevelEditorModule::Get().DeleteLevel(m_selectedLevelInLevelList); });
		pDialog->Open();
	}

	void LevelEditor::OnClickFileMenu_RenameLevel()
	{
		//The level browser and scene tree browser uses the same shortcuts. So to avoid triggering both commands
		//at the same time, I only trigger it for the enabled widget.
		if (!IsLevelBrowserEnabled())
			return;

		if (!m_selectedLevelInLevelList.IsValid())
		{
			Core::LogModule::Get().LogError("You need to select a level to rename.");
			return;
		}

		UserInputDialog* pDialog = new UserInputDialog("New level name");
		pDialog->OnInputValidated([this](const std::string& input)
			{
				LevelEditorModule::Get().RenameLevel(m_selectedLevelInLevelList, input);
			});
		pDialog->Open();
	}

	void LevelEditor::OnClickEditMenu_AddGameObject()
	{
		//The level browser and scene tree browser uses the same shortcuts. So to avoid triggering both commands
		//at the same time, I only trigger it for the enabled widget.
		if (!IsSceneTreeEnabled())
			return;

		ClassListModel* pModel = new ClassListModel(Core::TypeResolver<Systems::GameObject>::GetTypenameSid(), true);
		TableDialog* pDialog = new TableDialog("Select game object class", pModel);
		pDialog->SetColumnWidth(0, 498);
		pDialog->Open();
		pDialog->OnOk([this, pModel](Widgets::ModelIndex index) 
			{
				const Core::TypeDescriptor* pSelectedType = pModel->GetType(index);
				if (!pSelectedType)
					return;

				LevelEditorModule& levelEditorModule = Editors::LevelEditorModule::Get();

				SelectionMgr* pSelectionMgr = levelEditorModule.GetSelectionMgr();

				Core::Guid parentGuid;
				if (!pSelectionMgr->GetSelectionList().empty())
					parentGuid = pSelectionMgr->GetSelectionList().back();

				Core::Guid newGuid;
				levelEditorModule.AddGameObject(parentGuid, pSelectedType, newGuid);

				if (!newGuid.IsValid())
					return;

				m_pSceneTreeModel->ClearSelection();
				m_pSceneTreeModel->SelectGameObject(newGuid);
			});
	}

	void LevelEditor::OnClickEditMenu_DeleteGameObject()
	{
		//The level browser and scene tree browser uses the same shortcuts. So to avoid triggering both commands
		//at the same time, I only trigger it for the enabled widget.
		if (!IsSceneTreeEnabled())
			return;

		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		const SelectionMgr* pSelectionMgr = levelEditorModule.GetConstSelectionMgr();

		//make a copy of the selection list because the deletion operation will change the list
		const std::list<Core::Guid> selectionList = pSelectionMgr->GetSelectionList();

		for (const Core::Guid& selectedGuid : selectionList)
			levelEditorModule.DeleteGameObject(selectedGuid);
	}

	void LevelEditor::OnClickEditMenu_RenameGameObject()
	{
		//The level browser and scene tree browser uses the same shortcuts. So to avoid triggering both commands
		//at the same time, I only trigger it for the enabled widget.
		if (!IsSceneTreeEnabled())
			return;

		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();

		const SelectionMgr* pSelectionMgr = levelEditorModule.GetConstSelectionMgr();
		const std::list<Core::Guid>& selectionList = pSelectionMgr->GetSelectionList();
		if (selectionList.empty())
			return;

		const Core::Guid& lastSelectedNode = selectionList.back();

		UserInputDialog* pDialog = new UserInputDialog("New game object name");
		pDialog->OnInputValidated([lastSelectedNode](const std::string& input)
			{
				Editors::LevelEditorModule& levelEditorModule = Editors::LevelEditorModule::Get();
				levelEditorModule.RenameGameObject(lastSelectedNode, input);
			});
		pDialog->Open();
	}

	void LevelEditor::OnClickEditMenu_DuplicateGameObject()
	{
		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();

		const SelectionMgr* pSelectionMgr = levelEditorModule.GetConstSelectionMgr();
		const std::list<Core::Guid>& selectionList = pSelectionMgr->GetSelectionList();
		if (selectionList.empty())
			return;

		std::vector<Core::Guid> newNodes;
		for (const Core::Guid& selectedGuid : selectionList)
		{
			Core::Guid copy;
			levelEditorModule.DuplicateGameObject(selectedGuid, copy);
			newNodes.push_back(copy);

			const int BUFFER_SIZE = 64;
			char bufferSelectedGuid[BUFFER_SIZE] = { '\0' };
			selectedGuid.ToString(bufferSelectedGuid, BUFFER_SIZE);

			char bufferCopyGuid[BUFFER_SIZE] = { '\0' };
			copy.ToString(bufferCopyGuid, BUFFER_SIZE);

			Core::LogModule::Get().LogInfo("Game object %s duplicated to %s.", bufferSelectedGuid, bufferCopyGuid);
		}

		levelEditorModule.ClearSelection();
		for (const Core::Guid& guid : newNodes)
			levelEditorModule.AddToSelection(guid);
	}

	void LevelEditor::OnClickEditMenu_ReparentGameObject()
	{
		LevelEditorModule& levelEditorModule = LevelEditorModule::Get();
		SelectionMgr* pSelectionMgr = levelEditorModule.GetSelectionMgr();

		//reparenting will change the selection so copy the selection list.
		const std::list<Core::Guid> selectionList = pSelectionMgr->GetSelectionList();

		if (selectionList.size() < 2)
			return;

		Core::Guid newParent = selectionList.back();
		std::list<Core::Guid>::const_iterator endIt = selectionList.cend();
		--endIt;

		for (std::list<Core::Guid>::const_iterator it = selectionList.cbegin(); it != endIt; ++it)
		{
			levelEditorModule.ReparentGameObject(newParent, *it);
		}
	}

	void LevelEditor::OnClickGameMenu_Play()
	{
		Systems::NewAssetId id = LevelEditorModule::Get().GetCurrentLoadedLevelAssetId();
		if (!id.IsValid())
			return;

		Systems::GameMgr& gameMgr = Systems::GameMgr::Get();
		gameMgr.RequestLoadingLevel(id);
		gameMgr.GetWorld()->m_pClock->Start();

		EditorManager::Get().SwitchTab(TabId::GAME_PLAYER);
	}

	void LevelEditor::OnClickTransformationMenu_Snap()
	{
		GizmoWidget* pGizmo = m_pViewport->GetGizmoWidget();
		bool enabled = pGizmo->SnappingEnabled();
		pGizmo->SetSnapping(!enabled);
		m_pSnapItem->SetChecked(!enabled);
	}

	void LevelEditor::OnClickTransformationMenu_SnapSettings()
	{
		Widgets::ModalWindow* pNewWindow = new Widgets::ModalWindow("Snap Settings");

		const int WINDOW_WIDTH = 250;
		const int WINDOW_HEIGHT = 80;
		const int OK_CANCEL_HEIGHT = 30;

		pNewWindow->SetSize(Core::UInt2(WINDOW_WIDTH, WINDOW_HEIGHT));
		pNewWindow->SetSizeStyle(Widgets::HSIZE_DEFAULT, Widgets::VSIZE_DEFAULT);
		pNewWindow->SetPositionStyle(Widgets::Widget::HPOSITION_STYLE::CENTER, Widgets::Widget::VPOSITION_STYLE::MIDDLE);

		Widgets::Layout* pVLayout = new Widgets::Layout(Widgets::Layout::Vertical, Widgets::HSIZE_STRETCH, Widgets::VSIZE_FIT);
		pVLayout->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		pVLayout->SetSpace(Core::Int2(0, 5));
		pNewWindow->AddWidget(pVLayout);

		Widgets::Layout* pViewportMenuLayout = new Widgets::Layout(Widgets::Layout::Horizontal, Widgets::HSIZE_STRETCH, Widgets::VSIZE_FIT);
		pViewportMenuLayout->SetSpace(Core::Int2(3, 0));
		pVLayout->AddWidget(pViewportMenuLayout);

		const int SNAP_TEXTBOX_WIDTH = 40;
		Widgets::Label* pSnapLabel = new Widgets::Label("Snap: T");
		pSnapLabel->SetSizeStyle(Widgets::HSIZE_FIT, Widgets::VSIZE_FIT);
		pViewportMenuLayout->AddWidget(pSnapLabel);

		Widgets::TextBox* pSnapT = new Widgets::TextBox();
		pSnapT->SetSizeStyle(Widgets::HSIZE_DEFAULT, Widgets::VSIZE_DEFAULT);
		pSnapT->SetWidth(SNAP_TEXTBOX_WIDTH);
		pViewportMenuLayout->AddWidget(pSnapT);

		Widgets::Label* pSnapLabelR = new Widgets::Label("R");
		pSnapLabelR->SetSizeStyle(Widgets::HSIZE_FIT, Widgets::VSIZE_FIT);
		pViewportMenuLayout->AddWidget(pSnapLabelR);
		Widgets::TextBox* pSnapR = new Widgets::TextBox();
		pSnapR->SetWidth(SNAP_TEXTBOX_WIDTH);
		pSnapR->SetSizeStyle(Widgets::HSIZE_DEFAULT, Widgets::VSIZE_DEFAULT);
		pViewportMenuLayout->AddWidget(pSnapR);

		Widgets::Label* pSnapLabelS = new Widgets::Label("S");
		pSnapLabelS->SetSizeStyle(Widgets::HSIZE_FIT, Widgets::VSIZE_FIT);
		pViewportMenuLayout->AddWidget(pSnapLabelS);
		Widgets::TextBox* pSnapS = new Widgets::TextBox();
		pSnapS->SetWidth(SNAP_TEXTBOX_WIDTH);
		pSnapS->SetSizeStyle(Widgets::HSIZE_DEFAULT, Widgets::VSIZE_DEFAULT);
		pViewportMenuLayout->AddWidget(pSnapS);

		{
			const int BUFFER_SIZE = 8;
			char buffer[BUFFER_SIZE] = { '\0' };
			snprintf(buffer, BUFFER_SIZE, "%f", m_pViewport->GetGizmoWidget()->GetSnapDistanceTranslation());
			pSnapT->SetText(buffer);
			pSnapT->OnValidate([this](const std::string& value)
				{
					float fValue = static_cast<float>(atof(value.c_str()));
					m_pViewport->GetGizmoWidget()->SetSnapDistanceTranslation(fValue);
				});
		}

		{
			float rotationRadian = m_pViewport->GetGizmoWidget()->GetSnapDistanceRotation();
			float rotationDegree = rotationRadian * 180 / Core::PI;
			const int BUFFER_SIZE = 8;
			char buffer[BUFFER_SIZE] = { '\0' };
			snprintf(buffer, BUFFER_SIZE, "%f", rotationDegree);
			pSnapR->SetText(buffer);
			pSnapR->OnValidate([this](const std::string& value)
				{
					float fValue = static_cast<float>(atof(value.c_str()));
					float radian = fValue * Core::PI_OVER_180;
					m_pViewport->GetGizmoWidget()->SetSnapDistanceRotation(radian);
				});
		}

		{
			const int BUFFER_SIZE = 8;
			char buffer[BUFFER_SIZE] = { '\0' };
			snprintf(buffer, BUFFER_SIZE, "%f", m_pViewport->GetGizmoWidget()->GetSnapDistanceScale());
			pSnapS->SetText(buffer);
			pSnapS->OnValidate([this](const std::string& value)
				{
					float fValue = static_cast<float>(atof(value.c_str()));
					m_pViewport->GetGizmoWidget()->SetSnapDistanceScale(fValue);
				});
		}

		Widgets::Layout* pButtonLayout = new Widgets::Layout(Widgets::Layout::Horizontal, Widgets::HSIZE_STRETCH, Widgets::VSIZE_FIT);
		pVLayout->AddWidget(pButtonLayout);

		Widgets::Button* pOk = new Widgets::Button("Close", WINDOW_WIDTH - 2, OK_CANCEL_HEIGHT);
		pOk->OnClick([pNewWindow]() { pNewWindow->Close(); });
		pButtonLayout->AddWidget(pOk);

		pNewWindow->Open();
	}

	void LevelEditor::OnClickDisplayMenu_Collision()
	{
		bool newValue = !m_pViewport->GetDisplayCollision();

		m_pDisplayCollision->SetChecked(newValue);
		m_pViewport->SetDisplayCollision(newValue);
	}

	void LevelEditor::OnLevelEditorModule_BeforeDeleteLevel(const Systems::AssetMetadata& metadata)
	{
		m_pLevelListModel->RemoveLevel(metadata);
	}

	void LevelEditor::OnLevelEditorModule_RenameLevel(Systems::NewAssetId id, const std::string& newName)
	{
		m_pLevelListModel->RenameLevel(id, newName);
	}

	void LevelEditor::OnLevelEditorModule_OpenLevel()
	{
		if (!m_pSceneTree)
			return;

		const Systems::LevelAsset* pLevel = LevelEditorModule::Get().GetCurrentLoadedLevel();

		m_pSceneTreeModel = new SceneTreeModel(pLevel);
		m_pSceneTree->SetModel(m_pSceneTreeModel);

		Widgets::SelectionModel* pSelectionModel = m_pSceneTreeModel->GetSelectionModel();
		pSelectionModel->OnSelectionChanged([this](const std::vector<Widgets::SelectionRow>& selected, const std::vector<Widgets::SelectionRow>& deselected)
			{
				for (const Widgets::SelectionRow& row : deselected)
				{
					Core::Guid guid = m_pSceneTreeModel->FindGameObject(row.GetStartIndex());
					LevelEditorModule::Get().RemoveFromSelection(guid);
				}
				
				for (const Widgets::SelectionRow& row : selected)
				{
					Core::Guid guid = m_pSceneTreeModel->FindGameObject(row.GetStartIndex());
					LevelEditorModule::Get().AddToSelection(guid);
				}
			});
	}

	void LevelEditor::OnLevelEditorModule_ClosedLevel(Systems::NewAssetId levelId)
	{
		if (!m_pSceneTree)
			return;

		m_pSceneTree->Clear();
	}

	void LevelEditor::OnLevelEditorModule_AddGameObject(const Systems::GameObject* pGo, const Systems::GameObject* pGoParent)
	{
		m_pSceneTreeModel->AddGameObject(pGo, pGoParent);
	}

	void LevelEditor::OnLevelEditorModule_DeleteGameObject(const Core::Guid& guid)
	{
		m_pSceneTreeModel->RemoveGameObject(guid);
	}

	void LevelEditor::OnLevelEditorModule_ReparentGameObject(const Systems::GameObject* pGo, const Systems::GameObject* pGoOldParent, const Systems::GameObject* pGoNewParent)
	{
		m_pSceneTreeModel->ReparentGameObject(pGo, pGoOldParent, pGoNewParent);

		m_pSceneTreeModel->SelectGameObject(pGo->GetGuid());
	}

	void LevelEditor::OnSceneTreeView_OnDropItem(const Widgets::ModelIndex& index, const Widgets::ModelIndex& parent)
	{
		if (!m_pSceneTreeModel)
			return;

		Core::Guid objGuid = m_pSceneTreeModel->FindGameObject(index);
		if (!objGuid.IsValid())
			return;

		Core::Guid objParentGuid = m_pSceneTreeModel->FindGameObject(parent);
		if (!objParentGuid.IsValid())
			return;

		LevelEditorModule& module = LevelEditorModule::Get();
		module.ReparentGameObject(objParentGuid, objGuid);
	}

	bool LevelEditor::IsLevelBrowserEnabled() const
	{
		return m_pLevelTableView->IsEnabled();
	}

	bool LevelEditor::IsSceneTreeEnabled() const
	{
		return m_pSceneTree->IsEnabled();
	}
}
