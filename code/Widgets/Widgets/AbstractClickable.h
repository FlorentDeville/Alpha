/********************************************************************************/
/* Copyright (C) 2023 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include "Widgets/Widget.h"

namespace Widgets
{
	class AbstractClickable : public Widget
	{
	public:
		using ParentClass = Widget;

		AbstractClickable();
		AbstractClickable(uint32_t width, uint32_t height, int32_t marginLeft, int32_t marginTop);
		~AbstractClickable();

		bool Handle(const GlobalEvent& event) override;

		EVENT_DECL(Click, void())

	private:
		bool m_mouseDownEvent;
	};
}
