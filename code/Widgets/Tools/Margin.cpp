/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Tools/Margin.h"

namespace Widgets
{
	Margin::Margin()
		: m_top(0)
		, m_bottom(0)
		, m_left(0)
		, m_right(0)
	{ }

	Margin::Margin(int32_t left, int32_t right, int32_t top, int32_t bottom)
		: m_top(top)
		, m_bottom(bottom)
		, m_left(left)
		, m_right(right)
	{ }

	Margin::~Margin()
	{ }
}
