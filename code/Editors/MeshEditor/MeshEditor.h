/********************************************************************************/
/* Copyright (C) 2022 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include "Editors/BaseEditor.h"

#include "Core/Math/Constants.h"
#include "Core/Math/Mat44f.h"
#include "Core/Math/Vec4f.h"
#include "Core/Math/Vectors.h"

#include "Systems/Assets/NewAssetId.h"

#include <vector>

namespace Rendering
{
	class PipelineState;
	class RenderTarget;
	class RootSignature;
	class Texture;
}

namespace Systems
{
	class AssetMetadata;
	class MeshAsset;
	class RenderPassBase;
}

namespace Widgets
{
	class Button;
	class Icon;
	class SelectionRow;
	class Viewport;
}

namespace Editors
{
	class GizmoModelAttachPoint;
	class GizmoWidget;
	class MeshListModel;
	class PropertyGridPopulator;

	class MaterialEntry
	{
	public:
		Systems::NewAssetId m_Id;

		MaterialEntry();
	};

	class MeshEditor : public BaseEditor
	{
	public:
		MeshEditor();
		~MeshEditor();

		void CreateEditor(const EditorParameter& param) override;

	private:
		//camera position
		Core::Vec4f m_cameraTarget;
		Core::Vec4f m_cameraEuler;
		Core::Vec4f m_cameraPosition;
		Core::Mat44f m_cameraView;
		Core::Mat44f m_cameraProj;

		float m_cameraDistance;
		float m_aspectRatio;
				
		std::vector<MaterialEntry> m_allMaterials;

		Systems::NewAssetId m_materialId; //material to use to render the mesh

		Widgets::Icon* m_pWorldAxisIcon;
		Rendering::RenderTarget* m_pWorldAxisRenderTarget; //uses msaa so I need to resolve it in a texture
		Rendering::Texture* m_pWorldAxisTexture;
		float m_pWorldAxisRTRatio;

		Core::Int2 m_mousePreviousPos;
		bool m_firstFrameMouseDown;

		std::vector<Widgets::Button*> m_allEntryButton;
		
		MeshListModel* m_pMeshListModel;

		Systems::MeshAsset* m_pSelectedMesh;

		PropertyGridPopulator* m_pPopulator;

		Widgets::Viewport* m_pViewport;

		GizmoModelAttachPoint* m_pGizmoModel;
		GizmoWidget* m_pGizmo;

		Systems::RenderPassBase* m_pRenderPassBase;
		Rendering::RootSignature* m_pCopyRootSig;
		Rendering::PipelineState* m_pCopyPso;

		static constexpr float FOV = 45.f;
		static constexpr float FOV_RAD = FOV * Core::PI_OVER_180;

		uint32_t m_selectedAttachPoint;

		bool OnMaterialClicked(int entryIndex);

		void OnClicked_File_Save();
		void OnClicked_File_Import();
		void OnClicked_File_Reimport();
		void OnClicked_File_Rename();
		void OnClicked_File_Delete();

		void Viewport_OnUpdate();
		void Viewport_OnRender();
		void Viewport_OnPreRender();

		void MeshTableView_OnSelectionChanged(const std::vector<Widgets::SelectionRow>& selected, const std::vector<Widgets::SelectionRow>& deselected);

		void ComputeCameraPositionAndView();

		void Module_OnMeshCreated(const Systems::AssetMetadata& metadata);
	};
}
