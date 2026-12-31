/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Layout.h"

#include "Core/Math/Mat44f.h"

#include "Rendering/Mesh/MeshMgr.h"
#include "Rendering/PipelineState/PipelineStateMgr.h"
#include "Rendering/RenderModule.h"

#include "Widgets/Events/GlobalEvent.h"
#include "Widgets/WidgetMgr.h"

namespace Widgets
{
	Layout::Layout()
		: Widget()
		, m_space(0, 0)
		, m_dir(Layout::Direction::Horizontal)
		, m_defaultStyle()
		, m_hoverStyle()
	{}

	Layout::Layout(uint32_t width, uint32_t height, int32_t marginLeft, int32_t marginTop)
		: Widget()
		, m_space(0, 0)
		, m_dir(Layout::Direction::Horizontal)
		, m_defaultStyle()
	{
		SetSize(width, height);
		SetMargin(marginLeft, 0, marginTop, 0);
	}

	Layout::Layout(Direction dir, SizePolicy widthStyle, SizePolicy heightStyle)
		: Layout()
	{
		m_dir = dir;
		SetSizePolicy(widthStyle, heightStyle);
	}

	Layout::~Layout()
	{}

	void Layout::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		//When a TableView is cropped, the visible rect of the cropped rows are not updated correctly
		//because m_visibleRect is updated in Resize and Resize doesn't know anything about the parent visible rect.
		//This triggers a bug where a not visible table row still receive mouse events.
		Core::Rect parentRect(scissor.m_left, scissor.m_right, scissor.m_top, scissor.m_bottom);
		m_visibleRect.Intersect(parentRect);

		if (scissor.IsEmpty())
			return;

		LayoutStyle* pCurrentStyle = &m_defaultStyle;
		if (m_hover)
			pCurrentStyle = &m_hoverStyle;

		if (pCurrentStyle->m_backgroundColor.m_channels[3] != 0) // 0 is full transparent, don't render
		{
			Core::Mat44f wvp;
			ComputeWVPMatrix(windowSize, wvp);
			int valueShowBorder = pCurrentStyle->m_showBorder ? 1 : 0;
			float rect[2] = { (float)m_size.x, (float)m_size.y };

			{
				WidgetMgr& widgetMgr = WidgetMgr::Get();
				Rendering::RenderModule& render = Rendering::RenderModule::Get();
				Rendering::PipelineStateMgr& psoMgr = Rendering::PipelineStateMgr::Get();

				render.SetScissorRectangle(scissor);

				const Rendering::PipelineState* pPso = psoMgr.GetPipelineState(widgetMgr.GetBaseWidgetPsoId());
				render.BindMaterial(*pPso);

				render.SetConstantBuffer(0, sizeof(wvp), &wvp, 0);
				render.SetConstantBuffer(1, sizeof(pCurrentStyle->m_backgroundColor), &pCurrentStyle->m_backgroundColor, 0);
				render.SetConstantBuffer(2, sizeof(valueShowBorder), &valueShowBorder, 0);
				render.SetConstantBuffer(3, sizeof(pCurrentStyle->m_borderColor), &pCurrentStyle->m_borderColor, 0);
				render.SetConstantBuffer(4, sizeof(rect), &rect, 0);
				render.SetConstantBuffer(5, sizeof(pCurrentStyle->m_borderSize), &pCurrentStyle->m_borderSize, 0);

				const Rendering::Mesh* pMesh = Rendering::MeshMgr::Get().GetMesh(widgetMgr.m_quadMeshId);
				render.RenderMesh(*pMesh);
			}
		}

		for (Widget* pWidget : m_children)
		{
			if (!pWidget->IsEnabled())
				continue;

			pWidget->Draw(windowSize, scissor);
		}
	}

	bool Layout::Handle(const GlobalEvent& ev)
	{
		switch (ev.m_id)
		{
		case EventType::kMouseEnter:
		{
			m_hover = true;
		}
		break;

		case EventType::kMouseExit:
		{
			m_hover = false;
		}
		break;

		default:
			return Widget::Handle(ev);
			break;
		}

		return false;
	}

	Size Layout::MeasureContent(const Size& availableSize)
	{
		//make a list of fill children
		Core::Array<Widget*> fixedOrContentChildren;
		Core::Array<Widget*> fillChildren;
		{
			fixedOrContentChildren.Reserve(static_cast<uint32_t>(m_children.size()));
			fillChildren.Reserve(static_cast<uint32_t>(m_children.size()));

			for (Widget* pChild : m_children)
			{
				if (!pChild->IsEnabled())
					continue;

				if (m_dir == Horizontal)
				{
					if (pChild->GetWidthSizePolicy() == FIXED || pChild->GetWidthSizePolicy() == CONTENT)
						fixedOrContentChildren.PushBack(pChild);
					else
						fillChildren.PushBack(pChild);
				}
				else // m_dir == Vertical
				{
					if (pChild->GetHeightSizePolicy() == FIXED || pChild->GetHeightSizePolicy() == CONTENT)
						fixedOrContentChildren.PushBack(pChild);
					else
						fillChildren.PushBack(pChild);
				}
			}
		}

		Size desiredSize(0, 0);
		Size leftOverSize = availableSize;
		
		//compute the available size for children
		int32_t childrenCount = static_cast<int32_t>(fixedOrContentChildren.GetSize() + fillChildren.GetSize());
		if (m_dir == Horizontal)
		{
			int32_t space = m_space.x * (childrenCount - 1);
			leftOverSize.m_width -= space;
			desiredSize.m_width += space;
		}
		else
		{
			int32_t space = m_space.y * (childrenCount - 1);
			leftOverSize.m_height -= space;
			desiredSize.m_height += space;
		}

		//first calculate the size of content and fixed sized children
		for (Widget* pChild : fixedOrContentChildren)
		{
			Size childDesiredSize = pChild->Measure(leftOverSize);
			childDesiredSize.m_width += pChild->GetMargin().m_left + pChild->GetMargin().m_top;
			childDesiredSize.m_height += pChild->GetMargin().m_top + pChild->GetMargin().m_bottom;

			if (m_dir == Horizontal)
			{
				desiredSize.m_width += childDesiredSize.m_width;
				desiredSize.m_height = desiredSize.m_height > childDesiredSize.m_height ? desiredSize.m_height : childDesiredSize.m_height;
				leftOverSize.m_width -= childDesiredSize.m_width;
			}
			else //Vertical
			{
				desiredSize.m_height += childDesiredSize.m_height;
				desiredSize.m_width = desiredSize.m_width > childDesiredSize.m_width ? desiredSize.m_width : childDesiredSize.m_width;
				leftOverSize.m_height -= childDesiredSize.m_height;
			}
		}

		//split the leftover size between fill children
		if (fillChildren.GetSize() > 0)
		{
			Size leftSpace = leftOverSize;
			if (m_dir == Horizontal)
				leftSpace.m_width = leftOverSize.m_width / static_cast<int32_t>(fillChildren.GetSize());
			else
				leftSpace.m_height = leftOverSize.m_height / static_cast<int32_t>(fillChildren.GetSize());

			for (Widget* pChild : fillChildren)
			{
				pChild->Measure(leftSpace);
			}
		}

		return desiredSize;
	}

	void Layout::ArrangeContent(const Core::UInt2& availableSize, const Core::Int3& absPos)
	{
		int32_t fixedAndContentSize = 0;
		int32_t enabledChildrenCount = 0;
		int32_t fillChildrenCount = 0;

		for (Widget* pChild : m_children)
		{
			if (!pChild->IsEnabled())
				continue;

			++enabledChildrenCount;

			if (m_dir == Horizontal)
			{
				if (pChild->GetWidthSizePolicy() == FILL)
					++fillChildrenCount;
				else
					fixedAndContentSize += pChild->GetDesiredSize().x;
			}
			else // m_dir == Vertical
			{
				if (pChild->GetHeightSizePolicy() == FILL)
					++fillChildrenCount;
				else
					fixedAndContentSize += pChild->GetDesiredSize().y;
			}
		}

		//add the space size
		if (m_dir == Horizontal)
			fixedAndContentSize += m_space.x * (enabledChildrenCount - 1);
		else
			fixedAndContentSize += m_space.y * (enabledChildrenCount - 1);

		//now split the leftover space between the fill children
		int32_t spacePerFillChild = 0;
		if (fillChildrenCount != 0)
		{
			if (m_dir == Horizontal)
				spacePerFillChild = (availableSize.x - fixedAndContentSize) / fillChildrenCount;
			else
				spacePerFillChild = (availableSize.y - fixedAndContentSize) / fillChildrenCount;
		}

		//now arrange the children
		Core::Int3 cursor = absPos;
		for (Widget* pChild : m_children)
		{
			if (!pChild->IsEnabled())
				continue;

			//create the available rectangle
			Core::UInt2 childAvailableSize = availableSize;
			if (m_dir == Horizontal)
				childAvailableSize.x = pChild->GetWidthSizePolicy() == FILL ? spacePerFillChild : pChild->GetDesiredSize().x;
			else
				childAvailableSize.y = pChild->GetHeightSizePolicy() == FILL ? spacePerFillChild : pChild->GetDesiredSize().y;

			pChild->Arrange(childAvailableSize, cursor);

			if (m_dir == Horizontal)
				cursor.x += childAvailableSize.x + m_space.x + pChild->GetMargin().m_left + pChild->GetMargin().m_right;
			else
				cursor.y += childAvailableSize.y + m_space.y + pChild->GetMargin().m_top + pChild->GetMargin().m_bottom;
		}
	}

	void Layout::SetDirection(Direction dir)
	{
		m_dir = dir;
	}

	void Layout::SetSpace(const Core::Int2& space)
	{
		m_space = space;
	}

	LayoutStyle& Layout::GetDefaultStyle()
	{
		return m_defaultStyle;
	}

	LayoutStyle& Layout::GetHoverStyle()
	{
		return m_hoverStyle;
	}
}
