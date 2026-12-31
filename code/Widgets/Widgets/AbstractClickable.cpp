/********************************************************************************/
/* Copyright (C) 2023 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Widgets/AbstractClickable.h"

#include "Widgets/Events/GlobalEvent.h"

namespace Widgets
{
	AbstractClickable::AbstractClickable()
		: Widget()
		, m_mouseDownEvent(false)
	{}

	AbstractClickable::AbstractClickable(uint32_t width, uint32_t height, int32_t marginLeft, int32_t marginTop)
		: Widget()
		, m_mouseDownEvent(false)
	{
		SetSize(width, height);
		SetMargin(marginLeft, 0, marginTop, 0);
	}

	AbstractClickable::~AbstractClickable()
	{}

	bool AbstractClickable::Handle(const GlobalEvent& ev)
	{
		if (ev.m_id == EventType::kMouseDown)
		{
			bool leftClick = ev.m_param.m_mouseEvent.HasButton(MouseButton::LeftButton);
			if(leftClick)
				m_mouseDownEvent = true;

			return ParentClass::Handle(ev);
		}

		if (ev.m_id == EventType::kMouseExit)
		{
			m_mouseDownEvent = false;
			return ParentClass::Handle(ev);
		}

		if (ev.m_id == EventType::kMouseUp)
		{
			bool leftClick = ev.m_param.m_mouseEvent.HasButton(MouseButton::LeftButton);

			//first handle the mouse up event then do a click
			bool handled = ParentClass::Handle(ev);

			if (leftClick && m_mouseDownEvent && m_onClick)
			{
				m_onClick();
				handled = true;
			}

			return handled;
		}

		return ParentClass::Handle(ev);
	}
}
