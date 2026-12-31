/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Tools/Size.h"

namespace Widgets
{
	Size::Size()
		: m_width(0)
		, m_height(0)
	{ }

	Size::Size(uint32_t w, uint32_t h)
		: m_width(w)
		, m_height(h)
	{ }

	bool Size::IsInfiniteWidth() const
	{
		return m_width == Infinity;
	}

	bool Size::IsInfiniteHeight() const
	{
		return m_height == Infinity;
	}

	bool Size::IsFinite() const
	{
		return !IsInfiniteWidth() && !IsInfiniteHeight();
	}
}
