/********************************************************************************/
/* Copyright (C) 2022 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/SplitVertical.h"

#include "Widgets/Container.h"
#include "Widgets/Layout.h"
#include "Widgets/Split.h"
#include "Widgets/WidgetMgr.h"

namespace Widgets
{
	SplitVertical::SplitVertical()
		: Widget()
		, m_pLeftContainer(nullptr)
		, m_pRightContainer(nullptr)
		, m_pSplit(nullptr)
		, m_pLayout(nullptr)
		, m_resizePolicy(KeepLeftSize)
	{
		m_pLayout = new Layout(Layout::Horizontal, FILL, FILL);
		Widget::AddWidget(m_pLayout);

		m_pLeftContainer = new Container(200, 0);
		m_pLeftContainer->SetSizePolicy(FIXED, FILL);
		m_pLayout->AddWidget(m_pLeftContainer);

		m_pSplit = new Split(true);
		m_pSplit->SetSizePolicy(FIXED, FILL);
		m_pSplit->OnDrag([this](const Core::Int2& mousePosition) { Split_OnDrag(mousePosition); });

		m_pLayout->AddWidget(m_pSplit);

		m_pRightContainer = new Container(200, 0);
		m_pRightContainer->SetSizePolicy(FILL, FILL);
		m_pLayout->AddWidget(m_pRightContainer);
	}

	SplitVertical::~SplitVertical()
	{}

	void SplitVertical::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		Widget::Draw(windowSize, scissor);
	}

	void SplitVertical::Resize(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize)
	{
		const Core::UInt2 oldSize = m_size;
		ReComputeSize(parentSize);
		ReComputePosition(parentAbsPos, parentSize);

		m_visibleRect = Core::Rect(m_absPos.x, m_absPos.x + m_size.x, m_absPos.y, m_absPos.y + m_size.y);

		//old ratio
		switch (m_resizePolicy)
		{
		case KeepLeftSize:
		{
			//nothig to do
		}
		break;

		case KeepRightSize:
		{
			Core::UInt2 oldRightContainerSize = m_pRightContainer->GetSize();
			int leftContainerWidth = m_size.x - oldRightContainerSize.x - m_pSplit->GetWidth();
			m_pLeftContainer->SetSize(Core::UInt2(leftContainerWidth, 0));
		}
		break;
		}

		for (Widget* pChild : m_children)
			pChild->Resize(m_absPos, m_size);
	}

	void SplitVertical::AddWidget(Widget* pWidget)
	{
		assert(false && "You must use AddLeftPanel or AddRightPanel in a Split2Way widget.");
	}

	void SplitVertical::AddLeftPanel(Widget* pWidget)
	{
		m_pLeftContainer->AddWidget(pWidget);
	}

	void SplitVertical::AddRightPanel(Widget* pWidget)
	{
		m_pRightContainer->AddWidget(pWidget);
	}

	void SplitVertical::SetLeftPanelWidth(int width)
	{
		assert(m_resizePolicy == KeepLeftSize && "You can't set the left panel width if the resize policy is not KeepLeftSize");
		m_fixedSize = width;
	}

	void SplitVertical::SetRightPanelWidth(int width)
	{
		assert(m_resizePolicy == KeepRightSize && "You can't set the right panel width if the resize policy is not KeepRightSize");
		m_fixedSize = width;
	}

	void SplitVertical::SetResizePolicy(ResizePolicy policy)
	{
		m_resizePolicy = policy;
	}

	Core::UInt2 SplitVertical::MeasureContent(const Core::UInt2& availableSize)
	{
		if (m_resizePolicy == KeepLeftSize)
		{
			m_pLeftContainer->SetWidth(m_fixedSize);
		}
		else //KeepRightSize
		{
			int32_t leftSize = availableSize.x - m_fixedSize - m_pSplit->GetWidth();
			m_pLeftContainer->SetWidth(leftSize);
		}

		return Widget::MeasureContent(availableSize);
	}

	void SplitVertical::Split_OnDrag(const Core::Int2& mousePosition)
	{
		const int MIN_SIZE = 50;

		Core::UInt2 leftContainerSize = m_pLeftContainer->GetSize();

		int offset = mousePosition.x - (m_pLeftContainer->GetScreenX() + leftContainerSize.x);
		int newLeftContainerWidth = leftContainerSize.x + offset;
		if (newLeftContainerWidth < MIN_SIZE)
			return;

		Core::UInt2 rightContainerSize = m_pRightContainer->GetSize();
		int newRightContainerWidth = rightContainerSize.x - offset;
		if (newRightContainerWidth < MIN_SIZE)
			return;

		if (m_resizePolicy == KeepLeftSize)
			m_fixedSize = newLeftContainerWidth;
		else
			m_fixedSize = newRightContainerWidth;

		WidgetMgr::Get().RequestResize();
	}
}
