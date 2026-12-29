/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include <cstdint>

namespace Widgets
{
	class Margin
	{
	public:
		Margin();
		Margin(int32_t left, int32_t right, int32_t top, int32_t bottom);
		~Margin();

		int32_t m_top;
		int32_t m_bottom;
		int32_t m_left;
		int32_t m_right;
	};
}
