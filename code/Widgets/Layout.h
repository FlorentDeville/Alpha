/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include "Widgets/Widget.h"
#include "Widgets/Style/Layout/LayoutStyle.h"
#include "Widgets/Tools/SizeStyle.h"

namespace Widgets
{
	class Layout : public Widget
	{
	public:
		enum Direction
		{
			Horizontal,				//left to right
			Horizontal_Reverse,		//right to left
			Vertical,				//top to bottom
			Vertical_Reverse		//bottom to top
		};

		Layout();
		Layout(uint32_t w, uint32_t h, int32_t x, int32_t y);
		Layout(Direction dir, SIZE_STYLE sizeStyle);
		Layout(Direction dir, SIZE_STYLE widthStyle, SIZE_STYLE heightStyle);

		virtual ~Layout();

		void Resize(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize) override;

		void ReComputeSize_PostChildren() override;

		void Draw(const Core::Float2& windowSize, const Core::Rect& scissor) override;

		bool Handle(const GlobalEvent& ev) override;

		void SetDirection(Direction dir);
		void SetSpace(const Core::Int2& space);

		LayoutStyle& GetDefaultStyle();
		LayoutStyle& GetHoverStyle();

	private:
		Direction m_dir;

		Core::Int2 m_space; //space to add between widgets

		LayoutStyle m_defaultStyle;
		LayoutStyle m_hoverStyle;
	};
}
