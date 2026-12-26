/********************************************************************************/
/* Copyright (C) 2022 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include "Widgets/Widget.h"

namespace Widgets
{
	class Container;
	class Layout;
	class Split;
	
	class SplitVertical : public Widget
	{
	public:
		enum ResizePolicy
		{
			KeepLeftSize,	//left panel keeps constant size
			KeepRightSize	//right panel keeps constant size
		};

		SplitVertical();
		~SplitVertical();

		void Draw(const Core::Float2& windowSize, const Core::Rect& scissor) override;
		void Resize(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize) override;

		void AddWidget(Widget* pWidget) override;

		void AddLeftPanel(Widget* pWidget);
		void AddRightPanel(Widget* pWidget);

		void SetLeftPanelWidth(int width);
		void SetRightPanelWidth(int width);

		void SetResizePolicy(ResizePolicy policy);

		Core::UInt2 MeasureContent(const Core::UInt2& availableSize) override;
	private:
		Layout* m_pLayout;
		Container* m_pLeftContainer;
		Split* m_pSplit;
		Container* m_pRightContainer;

		ResizePolicy m_resizePolicy;
		int32_t m_fixedSize;	//left panel size if KeepLeftSize, right panel size if KeepRightSize

		void Split_OnDrag(const Core::Int2& mousePosition);
	};
}
