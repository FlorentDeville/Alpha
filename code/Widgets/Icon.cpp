/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Icon.h"

#include "Core/Math/Mat44f.h"

#include "Rendering/Mesh/MeshMgr.h"
#include "Rendering/PipelineState/PipelineStateMgr.h"
#include "Rendering/RenderModule.h"
#include "Rendering/Texture/Texture.h"
#include "Rendering/Texture/TextureMgr.h"

#include "Widgets/WidgetMgr.h"

namespace Widgets
{
	Icon::Icon()
		: Widget()
		, m_pTexture(nullptr)
		, m_isHidden(false)
	{}

	Icon::Icon(Rendering::TextureId textureId)
	{
		m_isHidden = false;
		m_pTexture = Rendering::TextureMgr::Get().GetTexture(textureId);
		uint32_t w = static_cast<uint32_t>(m_pTexture->GetWidth());
		uint32_t h = static_cast<uint32_t>(m_pTexture->GetHeight());
		SetSize(Core::UInt2(w, h));
		SetX(0);
		SetY(0);
	}

	Icon::Icon(const std::string& path)
		: Widget()
	{
		m_isHidden = false;
		Rendering::TextureId id;
		Rendering::TextureMgr::Get().CreateTexture(&m_pTexture, id);

		m_pTexture->Init(path);

		uint32_t w = static_cast<uint32_t>(m_pTexture->GetWidth());
		uint32_t h = static_cast<uint32_t>(m_pTexture->GetHeight());
		SetSize(Core::UInt2(w, h));
		SetX(0);
		SetY(0);
	}

	Icon::Icon(const DirectX::XMINT2& pos, const DirectX::XMUINT2 size, const std::string& path)
		: Widget(size.x, size.y, pos.x, pos.y)
	{
		m_isHidden = false;
		Rendering::TextureId id;
		Rendering::TextureMgr::Get().CreateTexture(&m_pTexture, id);

		m_pTexture->Init(path);
	}

	Icon::~Icon()
	{}

	void Icon::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		if (m_isHidden || !m_pTexture)
			return;

		Core::Mat44f wvp;
		ComputeWVPMatrix(windowSize, wvp);

		WidgetMgr& widgetMgr = WidgetMgr::Get();
		Rendering::RenderModule& renderer = Rendering::RenderModule::Get();
		Rendering::PipelineStateMgr& psoMgr = Rendering::PipelineStateMgr::Get();

		const Rendering::PipelineState* pPso = psoMgr.GetPipelineState(widgetMgr.GetIconWidgetPsoId());
		renderer.BindMaterial(*pPso);

		renderer.SetConstantBuffer(0, sizeof(wvp), &wvp, 0);

		ID3D12DescriptorHeap* pSrv = m_pTexture->GetSRV();
		ID3D12DescriptorHeap* pDescriptorHeap[] = { pSrv };
		renderer.GetRenderCommandList()->SetDescriptorHeaps(_countof(pDescriptorHeap), pDescriptorHeap);
		renderer.GetRenderCommandList()->SetGraphicsRootDescriptorTable(1, pSrv->GetGPUDescriptorHandleForHeapStart());

		const Rendering::Mesh* pMesh = Rendering::MeshMgr::Get().GetMesh(widgetMgr.m_quadMeshId);
		renderer.RenderMesh(*pMesh);
	}

	void Icon::SetTextureId(Rendering::TextureId tid)
	{
		m_pTexture = Rendering::TextureMgr::Get().GetTexture(tid);
	}

	void Icon::SetTexture(Rendering::Texture* pTexture)
	{
		m_pTexture = pTexture;
	}

	void Icon::Hide()
	{
		m_isHidden = true;
	}

	void Icon::Show()
	{
		m_isHidden = false;
	}
}
