/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

namespace Widgets
{
	// Defines how to compute the size of a widget
	enum SizePolicy
	{
		FIXED,	// Use the fixed size.
		FILL,	// Stretch to take all the parent space.
		CONTENT	// Shrink to wrap around the children.
	};
}
