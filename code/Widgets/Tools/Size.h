/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include <cstdint>

namespace Widgets
{
	//Size class with support for infinity. Used to measure widgets size.
	class Size
	{
	public:

		//Infinity is the maximum value a uint32 can take. If you add to it, it will wrap around. So don't add to it!
		static const uint32_t Infinity = 0xFFFFFFFF; 

		uint32_t m_width;
		uint32_t m_height;

		Size();
		Size(uint32_t w, uint32_t h);

		bool IsInfiniteWidth() const;
		bool IsInfiniteHeight() const;
		bool IsFinite() const;
	};
}
