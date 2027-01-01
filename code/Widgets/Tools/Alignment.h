/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include <cstdint>

namespace Widgets
{
	//Horizontal and vertical alignment for widgets. I use 2 different enums instead of 1 enum containing all the values
	//so the user can't mix up alignment (like passing a horizontal alignment for a vertical one).


	enum class HAlignment
	{
		LEFT,
		CENTER,
		RIGHT
	};

	enum class VAlignment
	{
		TOP,
		MIDDLE,
		BOTTOM
	};
}
