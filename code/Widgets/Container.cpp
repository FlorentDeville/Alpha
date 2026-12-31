/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Container.h"

#include "Core/Math/Mat44f.h"

#include "Rendering/Mesh/MeshMgr.h"
#include "Rendering/PipelineState/PipelineStateMgr.h"
#include "Rendering/RenderModule.h"

#include "Widgets/Events/GlobalEvent.h"
#include "Widgets/Tools/AlternateColorCBuffer.h"
#include "Widgets/Tools/SizeStyle.h"
#include "Widgets/WidgetMgr.h"

namespace Widgets
{
	Container::Container()
		: Widget()
		, m_defaultStyle()
		, m_hoverStyle()
		, m_currentState(State::Default)
	{
		SetSizePolicy(FILL, FILL);
	}

	Container::Container(int width, int height)
		: Widget()
		, m_defaultStyle()
		, m_hoverStyle()
		, m_currentState(State::Default)
	{
		SetSize(Core::UInt2(width, height));
	}

	Container::~Container()
	{}

	void Container::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		ContainerStyle* pStyle = &m_defaultStyle;
		if (m_currentState == Hover)
			pStyle = &m_hoverStyle;

		Core::Mat44f mvpMatrix;
		ComputeWVPMatrix(windowSize, mvpMatrix);

		WidgetMgr& widgetMgr = WidgetMgr::Get();
		Rendering::RenderModule& render = Rendering::RenderModule::Get();
		Rendering::PipelineStateMgr& psoMgr = Rendering::PipelineStateMgr::Get();
		
		Core::Rect localScissorRect;
		localScissorRect.m_left = m_absPos.x;
		localScissorRect.m_right = m_absPos.x + m_size.x;
		localScissorRect.m_top = m_absPos.y;
		localScissorRect.m_bottom = m_absPos.y + m_size.y;

		//intersection with the parent scissor
		if (localScissorRect.m_left < scissor.m_left) localScissorRect.m_left = scissor.m_left;
		if (localScissorRect.m_right > scissor.m_right) localScissorRect.m_right = scissor.m_right;
		if (localScissorRect.m_top < scissor.m_top) localScissorRect.m_top = scissor.m_top;
		if (localScissorRect.m_bottom > scissor.m_bottom) localScissorRect.m_bottom = scissor.m_bottom;

		if (localScissorRect.m_left >= localScissorRect.m_right || localScissorRect.m_top >= localScissorRect.m_bottom)
			return;

		if (pStyle->m_backgroundColor.m_channels[3] != 0)
		{
			render.SetScissorRectangle(localScissorRect);

			const Rendering::PipelineState* pPso = psoMgr.GetPipelineState(widgetMgr.GetBaseWidgetPsoId());
			render.BindMaterial(*pPso);

			render.SetConstantBuffer(0, sizeof(mvpMatrix), &mvpMatrix, 0);
			render.SetConstantBuffer(1, sizeof(pStyle->m_backgroundColor), &pStyle->m_backgroundColor, 0);

			int valueShowBorder = pStyle->m_showBorder ? 1 : 0;
			render.SetConstantBuffer(2, sizeof(valueShowBorder), &valueShowBorder, 0);
			render.SetConstantBuffer(3, sizeof(pStyle->m_borderColor), &pStyle->m_borderColor, 0);

			float rect[2] = { (float)m_size.x, (float)m_size.y };
			render.SetConstantBuffer(4, sizeof(rect), &rect, 0);

			render.SetConstantBuffer(5, sizeof(pStyle->m_borderSize), &pStyle->m_borderSize, 0);

			//containers don't use alternate color but if the constant buffer is not set, it messes up the shader execution.
			AlternateColorCBuffer altColor;
			altColor.m_size = 0;
			render.SetConstantBuffer(6, sizeof(AlternateColorCBuffer), &altColor, 0);

			const Rendering::Mesh* pMesh = Rendering::MeshMgr::Get().GetMesh(widgetMgr.m_quadMeshId);
			render.RenderMesh(*pMesh);
		}

		Widget::Draw(windowSize, localScissorRect);

		//reset the scissor
		render.SetScissorRectangle(scissor);
	}

	bool Container::Handle(const GlobalEvent& ev)
	{
		switch (ev.m_id)
		{
		case EventType::kMouseEnter:
		{
			if (m_currentState == Default)
				m_currentState = Hover;
			return true;
		}
		break;

		case EventType::kMouseExit:
		{
			if (m_currentState == Hover)
				m_currentState = Default;
			return true;
		}
		break;

		default:
			return Widget::Handle(ev);
			break;
		}

		return false;
	}

	ContainerStyle& Container::GetDefaultStyle()
	{
		return m_defaultStyle;
	}

	ContainerStyle& Container::GetHoverStyle()
	{
		return m_hoverStyle;
	}
}
