/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Widgets/ScrollContainer.h"

#include "Widgets/Container.h"
#include "Widgets/Events/GlobalEvent.h"
#include "Widgets/WidgetMgr.h"

namespace Widgets
{
	static uint32_t max(uint32_t a, uint32_t b) { return a > b ? a : b; }
	static uint32_t min(uint32_t a, uint32_t b) { return a < b ? a : b; }

	static int32_t saturate(int32_t value, int32_t min, int32_t max)
	{
		if (value < min) return min;
		if (value > max) return max;
		return value;
	}

	ScrollContainer::ScrollContainer()
		: Widget()
		, m_absPosOffset(0, 0)
		, m_scrollingDistance(0, 0)
		, m_showVScrollBar(false)
		, m_isDraggingScrollBar(false)
		, m_draggingStartMousePos(0, 0)
		, m_vScrollContainerSize(0)
		, m_hScrollContainerSize(0)
		, m_showHScrollBar(false)
		, m_externalWidgets()
		, m_enableHorizontalScroll(true)
		, m_enableVerticalScroll(true)
	{
		m_virtualSize.x = 100000;
		m_virtualSize.y = 100000;

		const Color scrollContainerColor(46, 46, 46);
		const Color scrollBarColor(77, 77, 77);
		const Color scrollBarHoverColor(153, 153, 153);

		{
			m_pVScrollContainer = new Container();
			m_pVScrollContainer->SetSizePolicy(FIXED, FIXED);
			m_pVScrollContainer->SetSize(Core::UInt2(SCROLL_CONTAINER_SIZE, SCROLL_CONTAINER_SIZE));
			m_pVScrollContainer->SetPositionStyle(Widget::HPOSITION_STYLE::NONE, Widget::VPOSITION_STYLE::NONE);
			m_pVScrollContainer->GetDefaultStyle().SetBackgroundColor(scrollContainerColor);
			m_pVScrollContainer->GetHoverStyle().SetBackgroundColor(scrollContainerColor);
			m_pVScrollContainer->Disable();
			Parent::AddWidget(m_pVScrollContainer);
		}

		{
			m_pVScrollBar = new Container();
			m_pVScrollBar->SetSizePolicy(FIXED, FIXED);
			m_pVScrollBar->SetSize(Core::UInt2(SCROLLBAR_CONTAINER_SIZE, SCROLLBAR_CONTAINER_SIZE));
			m_pVScrollBar->SetPositionStyle(Widget::HPOSITION_STYLE::NONE, Widget::VPOSITION_STYLE::NONE);
			m_pVScrollBar->GetDefaultStyle().SetBackgroundColor(scrollBarColor);
			m_pVScrollBar->GetHoverStyle().SetBackgroundColor(scrollBarHoverColor);
			m_pVScrollBar->Disable();
			m_pVScrollBar->OnMouseDown([this](const Widgets::MouseEvent& ev) { VScrollBar_OnMouseDown(ev); });
			m_pVScrollBar->OnMouseUp([this](const Widgets::MouseEvent& ev) { VScrollBar_OnMouseUp(ev); });
			m_pVScrollBar->OnMouseMove([this](const Widgets::MouseEvent& ev) { VScrollBar_OnMouseMove(ev); });
			Parent::AddWidget(m_pVScrollBar);
		}

		{
			m_pHScrollContainer = new Container();
			m_pHScrollContainer->SetSizePolicy(FIXED, FIXED);
			m_pHScrollContainer->SetSize(Core::UInt2(SCROLL_CONTAINER_SIZE, SCROLL_CONTAINER_SIZE));
			m_pHScrollContainer->SetPositionStyle(Widget::HPOSITION_STYLE::NONE, Widget::VPOSITION_STYLE::NONE);
			m_pHScrollContainer->GetDefaultStyle().SetBackgroundColor(scrollContainerColor);
			m_pHScrollContainer->GetHoverStyle().SetBackgroundColor(scrollContainerColor);
			m_pHScrollContainer->Disable();
			Parent::AddWidget(m_pHScrollContainer);
		}

		{
			m_pHScrollBar = new Container();
			m_pHScrollBar->SetSizePolicy(FIXED, FIXED);
			m_pHScrollBar->SetSize(Core::UInt2(SCROLLBAR_CONTAINER_SIZE, SCROLLBAR_CONTAINER_SIZE));
			m_pHScrollBar->SetPositionStyle(Widget::HPOSITION_STYLE::NONE, Widget::VPOSITION_STYLE::NONE);
			m_pHScrollBar->GetDefaultStyle().SetBackgroundColor(scrollBarColor);
			m_pHScrollBar->GetHoverStyle().SetBackgroundColor(scrollBarHoverColor);
			m_pHScrollBar->Disable();
			m_pHScrollBar->OnMouseDown([this](const Widgets::MouseEvent& ev) { HScrollBar_OnMouseDown(ev); });
			m_pHScrollBar->OnMouseUp([this](const Widgets::MouseEvent& ev) { HScrollBar_OnMouseUp(ev); });
			m_pHScrollBar->OnMouseMove([this](const Widgets::MouseEvent& ev) { HScrollBar_OnMouseMove(ev); });
			Parent::AddWidget(m_pHScrollBar);
		}
	}

	ScrollContainer::~ScrollContainer()
	{
		Parent::DeleteChild(m_pVScrollContainer);
		Parent::DeleteChild(m_pVScrollBar);
		Parent::DeleteChild(m_pHScrollContainer);
		Parent::DeleteChild(m_pHScrollBar);
	}

	void ScrollContainer::AddWidget(Widget* pWidget)
	{
		Parent::AddWidget(pWidget);
		m_externalWidgets.PushBack(pWidget);
	}

	void ScrollContainer::InsertWidget(Widget* pWidget, int position)
	{
		const int32_t INTERNAL_WIDGETS_COUNT = 4;
		Parent::InsertWidget(pWidget, position + INTERNAL_WIDGETS_COUNT);
		m_externalWidgets.PushBack(pWidget);
	}

	void ScrollContainer::DeleteChild(Widget* pWidget)
	{
		Parent::DeleteChild(pWidget);
		m_externalWidgets.Erase(pWidget);
	}

	void ScrollContainer::DeleteAllChildren()
	{
		for (Widget* pExternalWidget : m_externalWidgets)
			Parent::DeleteChild(pExternalWidget);

		m_externalWidgets.Clear();
	}

	void ScrollContainer::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		Core::Rect fullRect;
		fullRect.m_left = m_absPos.x;
		fullRect.m_right = m_absPos.x + m_size.x;
		fullRect.m_top = m_absPos.y;
		fullRect.m_bottom = m_absPos.y + m_size.y;

		Core::Rect innerRect = fullRect;
		if(m_showVScrollBar)
			innerRect.m_right = m_absPos.x + m_size.x - SCROLL_CONTAINER_SIZE;
		if(m_showHScrollBar)
			innerRect.m_bottom = m_absPos.y + m_size.y - SCROLL_CONTAINER_SIZE;

		for (Widget* pChild : m_externalWidgets)
			pChild->Draw(windowSize, innerRect);

		if (m_showVScrollBar)
		{
			m_pVScrollContainer->Draw(windowSize, fullRect);
			m_pVScrollBar->Draw(windowSize, fullRect);
		}

		if (m_showHScrollBar)
		{
			m_pHScrollContainer->Draw(windowSize, fullRect);
			m_pHScrollBar->Draw(windowSize, fullRect);
		}
	}

	bool ScrollContainer::Handle(const GlobalEvent& ev)
	{
		switch (ev.m_id)
		{
		case EventType::kMouseWheel:
		{
			if (m_scrollingDistance.y == 0 || !m_showVScrollBar)
				return true;

			const int INCREMENT = 20;
			const MouseWheelEvent& wheelEvent = ev.m_param.m_mouseWheelEvent;
			if (wheelEvent.GetWheelDistance() > 0) //forward
			{
				m_absPosOffset.y += INCREMENT;
			}
			else //backward
			{
				m_absPosOffset.y -= INCREMENT;
			}

			m_absPosOffset.y = saturate(m_absPosOffset.y, -static_cast<int32_t>(m_scrollingDistance.y), 0);

			Widgets::WidgetMgr::Get().RequestResize();
			return true;
		}
		break;

		default:
			return Parent::Handle(ev);
		break;

		}
	}

	void ScrollContainer::ScrollToHeight(uint32_t height)
	{
		if (!m_showVScrollBar)
			return;

		//compute the min and max offset value so height is visible
		int32_t min = -static_cast<int32_t>(height);	//scroll value so the height is at the top
		int32_t max = min + m_size.y;					//scroll value so the hight is at the bottom
		if (m_showHScrollBar) max -= SCROLL_CONTAINER_SIZE;

		min = saturate(min, -static_cast<int32_t>(m_scrollingDistance.y), 0);
		max = saturate(max, -static_cast<int32_t>(m_scrollingDistance.y), 0);

		if (m_absPosOffset.y <= min)
			m_absPosOffset.y = min;
		else if (m_absPosOffset.y >= max)
			m_absPosOffset.y = max;
	}

	Size ScrollContainer::MeasureContent(const Size& availableSize)
	{
		//first measure pass as if there is no scroll bar displayed
		uint32_t width = m_enableHorizontalScroll ? Size::Infinity : availableSize.m_width;
		uint32_t height = m_enableVerticalScroll ? Size::Infinity : availableSize.m_height;
		Size contentAvailableSize(width, height);
		Size maxContentDesiredSize;
		for (Widget* pChild : m_externalWidgets)
		{
			if (!pChild->IsEnabled())
				continue;

			Size contentDesiredSize = pChild->Measure(contentAvailableSize);

			maxContentDesiredSize.m_width = max(maxContentDesiredSize.m_width, contentDesiredSize.m_width);
			maxContentDesiredSize.m_height = max(maxContentDesiredSize.m_height, contentDesiredSize.m_height);
		}

		//check if the scroll bar must be visible
		uint32_t innerWidth = m_showVScrollBar ? availableSize.m_width - SCROLL_CONTAINER_SIZE : availableSize.m_width;
		if (maxContentDesiredSize.m_width > innerWidth && m_enableHorizontalScroll)
		{
			m_pHScrollContainer->Enable();
			m_pHScrollBar->Enable();
			m_showHScrollBar = true;
		}
		else
		{
			m_pHScrollContainer->Disable();
			m_pHScrollBar->Disable();
			m_showHScrollBar = false;
		}

		uint32_t innerHeight = m_showHScrollBar ? availableSize.m_height - SCROLL_CONTAINER_SIZE : availableSize.m_height;
		if (maxContentDesiredSize.m_height > innerHeight && m_enableVerticalScroll)
		{
			m_pVScrollContainer->Enable();
			m_pVScrollBar->Enable();
			m_showVScrollBar = true;
		}
		else
		{
			m_pVScrollContainer->Disable();
			m_pVScrollBar->Disable();
			m_showVScrollBar = false;
		}

		//set the size of the scroll bar because their size policy is fixed so it needs to bet set explicitly here
		// so it can be used during the Arrange.
		// Maybe a more elegant way would be to set the scroll container to fill and pass the size to measure.
		if(m_showHScrollBar)
		{
			m_hScrollContainerSize = availableSize.m_width;
			if (m_showVScrollBar)
				m_hScrollContainerSize -= SCROLL_CONTAINER_SIZE;

			Core::UInt2 hScrollSize(m_hScrollContainerSize, SCROLL_CONTAINER_SIZE);
			m_pHScrollContainer->SetSize(hScrollSize);
			m_pHScrollContainer->Measure(Size(hScrollSize.x, hScrollSize.y));

			Core::UInt2 scrollBarSize(m_hScrollContainerSize / 2, SCROLLBAR_CONTAINER_SIZE);
			m_pHScrollBar->SetSize(scrollBarSize);
			m_pHScrollBar->Measure(Size(scrollBarSize.x, scrollBarSize.y));
		}

		if(m_showVScrollBar)
		{
			m_vScrollContainerSize = availableSize.m_height;
			if (m_showHScrollBar)
				m_vScrollContainerSize -= SCROLL_CONTAINER_SIZE;

			Core::UInt2 vScrollSize(SCROLL_CONTAINER_SIZE, m_vScrollContainerSize);
			m_pVScrollContainer->SetSize(vScrollSize);
			m_pVScrollContainer->Measure(Size(vScrollSize.x, vScrollSize.y));

			Core::UInt2 scrollBarSize(SCROLLBAR_CONTAINER_SIZE, m_vScrollContainerSize / 2);
			m_pVScrollBar->SetSize(scrollBarSize);
			m_pVScrollBar->Measure(Size(scrollBarSize.x, scrollBarSize.y));
		}

		//now if a scroll bar appears, measure again but this time taking into account the space used by the scroll bars
		bool measureAgain = false;
		if (!m_enableHorizontalScroll && m_showVScrollBar)
		{
			contentAvailableSize.m_width -= SCROLL_CONTAINER_SIZE;
			measureAgain = true;
		}
		if (!m_enableVerticalScroll && m_showHScrollBar)
		{
			contentAvailableSize.m_height -= SCROLL_CONTAINER_SIZE;
			measureAgain = true;
		}

		if (measureAgain)
		{
			for (Widget* pChild : m_externalWidgets)
			{
				if (!pChild->IsEnabled())
					continue;

				pChild->Measure(contentAvailableSize);
			}
		}
		return maxContentDesiredSize;
	}

	void ScrollContainer::ArrangeContent(const Core::UInt2& parentSize, const Core::Int3& parentPosition)
	{
		Core::UInt2 innerSize = parentSize;
		if (m_showHScrollBar) innerSize.y -= SCROLL_CONTAINER_SIZE;
		if (m_showVScrollBar) innerSize.x -= SCROLL_CONTAINER_SIZE;

		Core::UInt2 childrenMax = Core::UInt2(0, 0);

		for (Widget* pChild : m_externalWidgets)
		{
			Core::UInt2 desiredSize = pChild->GetDesiredSize();

			Core::UInt2 childSize;
			childSize.x = max(innerSize.x, desiredSize.x);
			childSize.y = max(innerSize.y, desiredSize.y);

			Core::Int3 childPosition = parentPosition;
			childPosition.x += m_absPosOffset.x;
			childPosition.y += m_absPosOffset.y;
			pChild->Arrange(childSize, childPosition);

			childrenMax.x = max(childrenMax.x, pChild->GetWidth());
			childrenMax.y = max(childrenMax.y, pChild->GetHeight());
		}

		m_scrollingDistance.x = childrenMax.x > static_cast<uint32_t>(m_hScrollContainerSize) ? childrenMax.x - m_hScrollContainerSize : 0;
		m_absPosOffset.x = saturate(m_absPosOffset.x, -static_cast<int32_t>(m_scrollingDistance.x), 0);

		m_scrollingDistance.y = childrenMax.y > static_cast<uint32_t>(m_vScrollContainerSize) ? childrenMax.y - m_vScrollContainerSize : 0;
		m_absPosOffset.y = saturate(m_absPosOffset.y, -static_cast<int32_t>(m_scrollingDistance.y), 0);

		//now place the scroll bar
		if (m_showHScrollBar)
		{
			Core::Int3 scrollAbsPos = parentPosition;
			scrollAbsPos.y += (parentSize.y - SCROLL_CONTAINER_SIZE);

			m_pHScrollContainer->Arrange(parentSize, scrollAbsPos);

			Core::Int3 scrollBarAbsPos = parentPosition;
			float ratio = -m_absPosOffset.x / static_cast<float>(m_scrollingDistance.x);
			int32_t scrollBarXPos = static_cast<int32_t>((m_hScrollContainerSize / 2) * ratio);
			scrollBarAbsPos.x += scrollBarXPos;
			scrollBarAbsPos.y += (m_size.y - SCROLL_CONTAINER_SIZE + ((SCROLL_CONTAINER_SIZE - SCROLLBAR_CONTAINER_SIZE) / 2));
			scrollBarAbsPos.z -= 2;

			m_pHScrollBar->Arrange(parentSize, scrollBarAbsPos);
		}

		if (m_showVScrollBar)
		{
			Core::UInt2 scrollSize(SCROLL_CONTAINER_SIZE, m_vScrollContainerSize);
			Core::Int3 scrollAbsPos = parentPosition;
			scrollAbsPos.x += (parentSize.x - SCROLL_CONTAINER_SIZE);

			m_pVScrollContainer->Arrange(parentSize, scrollAbsPos);

			Core::Int3 scrollBarAbsPos = parentPosition;
			float ratio = -m_absPosOffset.y / static_cast<float>(m_scrollingDistance.y);
			int32_t scrollBarYPos = static_cast<int32_t>((m_vScrollContainerSize / 2) * ratio);
			scrollBarAbsPos.x += (m_size.x - SCROLL_CONTAINER_SIZE + ((SCROLL_CONTAINER_SIZE - SCROLLBAR_CONTAINER_SIZE) / 2));
			scrollBarAbsPos.y += scrollBarYPos;
			scrollBarAbsPos.z -= 2;

			m_pVScrollBar->Arrange(parentSize, scrollBarAbsPos);
		}
	}

	void ScrollContainer::HorizontalScroll(bool enable)
	{
		m_enableHorizontalScroll = enable;
	}

	void ScrollContainer::VerticalScroll(bool enable)
	{
		m_enableVerticalScroll = enable;
	}

	void ScrollContainer::UpdateVScrollBarPositionFromOffset()
	{
		float ratio = -m_absPosOffset.y / static_cast<float>(m_scrollingDistance.y);
		int32_t scrollBarYPos = static_cast<int32_t>((m_vScrollContainerSize / 2) * ratio);
		m_pVScrollBar->GetMargin().m_top = scrollBarYPos;
	}

	void ScrollContainer::VScrollBar_OnMouseDown(const Widgets::MouseEvent& ev)
	{
		m_pVScrollBar->CaptureMouse();
		m_isDraggingScrollBar = true;
		m_draggingStartMousePos = Core::Int2(ev.GetX(), ev.GetY());
		m_draggingStartPosOffset = m_absPosOffset;
	}

	void ScrollContainer::VScrollBar_OnMouseUp(const Widgets::MouseEvent& ev)
	{
		m_pVScrollBar->ReleaseMouse();
		m_isDraggingScrollBar = false;
	}

	void ScrollContainer::VScrollBar_OnMouseMove(const Widgets::MouseEvent& ev)
	{
		if (!m_isDraggingScrollBar)
			return;

		int32_t distance = ev.GetY() - m_draggingStartMousePos.y; //+ is down, - is up
		float ratio = distance / static_cast<float>((m_vScrollContainerSize / 2));
		m_absPosOffset.y = static_cast<int32_t>(-ratio * m_scrollingDistance.y) + m_draggingStartPosOffset.y;
		m_absPosOffset.y = saturate(m_absPosOffset.y, -static_cast<int32_t>(m_scrollingDistance.y), 0);

		WidgetMgr::Get().RequestResize();
	}

	void ScrollContainer::HScrollBar_OnMouseDown(const Widgets::MouseEvent& ev)
	{
		m_pHScrollBar->CaptureMouse();
		m_isDraggingScrollBar = true;
		m_draggingStartMousePos = Core::Int2(ev.GetX(), ev.GetY());
		m_draggingStartPosOffset = m_absPosOffset;
	}

	void ScrollContainer::HScrollBar_OnMouseUp(const Widgets::MouseEvent& ev)
	{
		m_pHScrollBar->ReleaseMouse();
		m_isDraggingScrollBar = false;
	}

	void ScrollContainer::HScrollBar_OnMouseMove(const Widgets::MouseEvent& ev)
	{
		if (!m_isDraggingScrollBar)
			return;

		int32_t distance = ev.GetX() - m_draggingStartMousePos.x; //+ is left, - is right
		float ratio = distance / static_cast<float>((m_hScrollContainerSize / 2));
		m_absPosOffset.x = static_cast<int32_t>(-ratio * m_scrollingDistance.x) + m_draggingStartPosOffset.x;
		m_absPosOffset.x = saturate(m_absPosOffset.x, -static_cast<int32_t>(m_scrollingDistance.x), 0);

		WidgetMgr::Get().RequestResize();
	}
}
