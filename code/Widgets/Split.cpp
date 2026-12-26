/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Split.h"

#include "Core/Math/Mat44f.h"

#include "OsWin/Cursor/Cursor.h"

#include "Rendering/Mesh/MeshMgr.h"
#include "Rendering/PipelineState/PipelineStateMgr.h"
#include "Rendering/RenderModule.h"

#include "Widgets/Events/GlobalEvent.h"
#include "Widgets/Events/MouseEvent.h"
#include "Widgets/Tools/SizeStyle.h"
#include "Widgets/WidgetMgr.h"

namespace Widgets
{

Split::Split(bool isVerticalSplit)
	: Widget()
	, m_isDragged(false)
	, m_isVerticalSplit(isVerticalSplit)
	, m_isHovered(false)
{
	SetSizePolicy(FIXED, FILL);
	m_layout.m_defaultSize.x = 10;
	m_layout.m_defaultSize.y = 10;
}

Split::~Split()
{}

void Split::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
{
	Core::Mat44f mvpMatrix;
	ComputeWVPMatrix(windowSize, mvpMatrix);

	DirectX::XMVECTOR color = DirectX::XMVectorSet(0.18f, 0.18f, 0.18f, 1);

	WidgetMgr& widgetMgr = WidgetMgr::Get();
	Rendering::RenderModule& render = Rendering::RenderModule::Get();
	Rendering::PipelineStateMgr& psoMgr = Rendering::PipelineStateMgr::Get();

	const Rendering::PipelineState* pPso = psoMgr.GetPipelineState(widgetMgr.GetBaseWidgetPsoId());
	render.BindMaterial(*pPso);

	render.SetConstantBuffer(0, sizeof(mvpMatrix), &mvpMatrix, 0);
	render.SetConstantBuffer(1, sizeof(color), &color, 0);

	int value = 1;
	render.SetConstantBuffer(2, sizeof(value), &value, 0);
	render.SetConstantBuffer(3, sizeof(m_backgroundColor), &m_backgroundColor, 0);

	float rect[2] = { (float)m_size.x, (float)m_size.y };
	render.SetConstantBuffer(4, sizeof(rect), &rect, 0);

	m_borderWidth = 3;
	render.SetConstantBuffer(5, sizeof(m_borderWidth), &m_borderWidth, 0);

	const Rendering::Mesh* pMesh = Rendering::MeshMgr::Get().GetMesh(widgetMgr.m_quadMeshId);
	render.RenderMesh(*pMesh);

	Widget::Draw(windowSize, scissor);
}

bool Split::Handle(const GlobalEvent& ev)
{
	switch (ev.m_id)
	{
	case EventType::kMouseEnter:
	{
		if (m_isVerticalSplit)
			Widgets::WidgetMgr::Get().SetCursorId(Os::CursorId::ResizeHorizontal);
		else
			Widgets::WidgetMgr::Get().SetCursorId(Os::CursorId::ResizeVertical);

		if (!m_isDragged)
			CaptureMouse();

		m_isHovered = true;

		return true;
	}
		break;

	case EventType::kMouseExit:
	{
		if (!m_isDragged)
		{
			Widgets::WidgetMgr::Get().SetCursorId(Os::CursorId::Arrow);
			ReleaseMouse();
		}

		m_isHovered = false;

		return true;
	}
		break;

	case EventType::kMouseUp:
	{
		//left button
		const MouseEvent& mouseEvent = ev.m_param.m_mouseEvent;
		if (ev.m_param.m_mouseEvent.HasButton(MouseButton::LeftButton))
		{
			ReleaseMouse();

			if (!IsInsideVisibleRect(mouseEvent.GetX(), mouseEvent.GetY()))
				Widgets::WidgetMgr::Get().SetCursorId(Os::CursorId::Arrow);

			m_isDragged = false;
			return true;
		}
	}
	break;

	case EventType::kMouseDown:
	{
		const MouseEvent& mouseEvent = ev.m_param.m_mouseEvent;
		if (mouseEvent.HasButton(MouseButton::LeftButton) && !m_isDragged)
		{
			//no need to capture the mouse here, it was already captured in the OnEnter event.

			m_isDragged = true;
			m_previousCursorPosition.x = mouseEvent.GetX();
			m_previousCursorPosition.y = mouseEvent.GetY();

			if (m_isVerticalSplit)
				Widgets::WidgetMgr::Get().SetCursorId(Os::CursorId::ResizeHorizontal);
			else
				Widgets::WidgetMgr::Get().SetCursorId(Os::CursorId::ResizeVertical);
			return true;
		}
	}
	break;

	case EventType::kMouseMove:
	{
		if (m_isDragged)
		{
			const MouseEvent& mouseEvent = ev.m_param.m_mouseEvent;

			Core::Int2 currentMousePos(mouseEvent.GetX(), mouseEvent.GetY());
			m_onDrag(currentMousePos);

			m_previousCursorPosition.x = currentMousePos.x;
			m_previousCursorPosition.y = currentMousePos.y;
		}
	}
	break;

	}

	return Widget::Handle(ev);
}

void Split::Disable(bool recursive)
{
	if (m_isHovered || m_isDragged)
	{
		m_isHovered = false;
		m_isDragged = false;
		Widgets::WidgetMgr::Get().SetCursorId(Os::CursorId::Arrow);
		ReleaseMouse();
	}

	Widget::Disable(recursive);
}

bool Split::IsDragged()
{
	return m_isDragged;
}

Core::Int2 Split::GetPreviousCursorPosition() const
{
	return m_previousCursorPosition;
}

void Split::SetPreviousCursorPosition(const Core::Int2& pos)
{
	m_previousCursorPosition = pos;
}

}
