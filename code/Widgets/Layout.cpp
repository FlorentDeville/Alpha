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

	Layout::Layout(uint32_t w, uint32_t h, int32_t x, int32_t y)
		: Widget(w, h, x, y)
		, m_space(0, 0)
		, m_dir(Layout::Direction::Horizontal)
		, m_defaultStyle()
	{}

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

	void Layout::Resize(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize)
	{
		m_absPos.x = parentAbsPos.x + m_margin.m_left;
		m_absPos.y = parentAbsPos.y + m_margin.m_top;
		m_absPos.z = parentAbsPos.z - 1;

		//compute the final rect of the layout
		ReComputeSize(parentSize);
		ReComputePosition(parentAbsPos, parentSize);

		if (m_children.empty())
			return;

		//make the list of children
		std::vector<Widget*> fixedOrContentChildren;
		std::vector<Widget*> fillChildren;
		
		fixedOrContentChildren.reserve(static_cast<uint32_t>(m_children.size()));
		fillChildren.reserve(static_cast<uint32_t>(m_children.size()));
		
		for (Widget* pChild : m_children)
		{
			if (!pChild->IsEnabled())
				continue;
		
			if (m_dir == Horizontal)
			{
				if (pChild->GetWidthSizePolicy() == FIXED || pChild->GetWidthSizePolicy() == CONTENT)
					fixedOrContentChildren.push_back(pChild);
				else
					fillChildren.push_back(pChild);
			} 
			
			if (m_dir == Vertical)
			{
				if (pChild->GetHeightSizePolicy() == FIXED || pChild->GetHeightSizePolicy() == CONTENT)
					fixedOrContentChildren.push_back(pChild);
				else
					fillChildren.push_back(pChild);
			}
		}
		
		//compute the available size for children
		int32_t childrenCount = static_cast<int32_t>(fixedOrContentChildren.size() + fillChildren.size());
		Core::UInt2 contentSize = m_size;
		if (m_dir == Horizontal)
			contentSize.x -= (m_space.x * (childrenCount - 1));
		else
			contentSize.y -= (m_space.y * (childrenCount - 1));
		
		//compute the size of fixed and content children
		for (Widget* pChild : fixedOrContentChildren)
		{
			pChild->Resize(m_absPos, contentSize);
		
			if (m_dir == Horizontal)
				contentSize.x -= pChild->GetWidth();
		
			if (m_dir == Vertical)
				contentSize.y -= pChild->GetHeight();
		}
		
		
		//compute the size of content children using the space left
		if (fillChildren.size() > 0)
		{
			Core::UInt2 leftSpace = contentSize;
			if (m_dir == Horizontal)
				leftSpace.x = contentSize.x / static_cast<int32_t>(fillChildren.size());
			else
				leftSpace.y = contentSize.y / static_cast<int32_t>(fillChildren.size());
		
			for (Widget* pChild : fillChildren)
			{
				//if the layout is content, children size should be the default size
				pChild->Resize(m_absPos, leftSpace);
			}
		}
		
		//compute the location of children
		int32_t start = 0;
		int32_t end = static_cast<int32_t>(m_children.size());
		int32_t inc = 1;
		
		Core::Int3 cursor = m_absPos;
		
		for(int ii = start; ii != end; ii += inc)
		{
			Widget* pChild = m_children[ii];
			if (!pChild->IsEnabled())
				continue;
		
			Core::UInt2 size = pChild->GetSize();
			pChild->Resize(cursor, size);
		
			if (m_dir == Horizontal)
				cursor.x += size.x + m_space.x;
		
			if (m_dir == Vertical)
				cursor.y += size.y + m_space.y;
		}
		
		ReComputeSize_PostChildren();


		//Core::UInt2 contentSize = m_size;
		//int32_t pos = 0;
		//for (Widget* pWidget : m_children)
		//{
		//	if (!pWidget->IsEnabled())
		//		continue;
		//
		//	switch (m_dir)
		//	{
		//	case Horizontal:
		//	case Horizontal_Reverse:
		//		//compute first the new position
		//		pWidget->SetX(pos);
		//		pWidget->SetY(0);
		//
		//		//now compute the size
		//		pWidget->Resize(m_absPos, contentSize);
		//
		//		//move the position for the next widgets
		//		pos = pWidget->GetX() + pWidget->GetWidth() + m_space.x;
		//		break;
		//
		//	case Vertical:
		//	case Vertical_Reverse:
		//		pWidget->SetY(pos);
		//		pWidget->SetX(0);
		//
		//		pWidget->Resize(m_absPos, contentSize);
		//		pos = pWidget->GetY() + pWidget->GetHeight() + m_space.y;
		//		break;
		//
		//	default:
		//		assert(false);
		//		break;
		//	}
		//}
		//
		//// To compute correctly the horizontal reverse, I first compute the size and location as if it was horizontal. This
		//// let's me compute the correct size of all the children widgets. Then I reverse the positions.
		//if (m_dir == Horizontal_Reverse)
		//{
		//	pos = contentSize.x;
		//
		//	for (Widget* pWidget : m_children)
		//	{
		//		if (!pWidget->IsEnabled())
		//			continue;
		//
		//		pos -= pWidget->GetWidth() - m_space.x;
		//		pWidget->SetX(pos);
		//
		//		// Do not call Resize because it will change the size. 
		//		// I only need ReComputePosition to compute the absolute position and ResizeChildren to recursively recompute the absolute position of children.
		//		pWidget->ReComputePosition(m_absPos, contentSize);
		//		pWidget->ResizeChildren();
		//	}
		//}
		//else if (m_dir == Vertical_Reverse)
		//{
		//	pos = contentSize.y;
		//
		//	for (Widget* pWidget : m_children)
		//	{
		//		if (!pWidget->IsEnabled())
		//			continue;
		//
		//		pos -= pWidget->GetHeight() - m_space.y;
		//		pWidget->SetY(pos);
		//
		//		// Do not call Resize because it will change the size. 
		//		// I only need ReComputePosition to compute the absolute position and ResizeChildren to recursively recompute the absolute position of children.
		//		pWidget->ReComputePosition(m_absPos, contentSize);
		//		pWidget->ResizeChildren();
		//	}
		//}
		//
		//ReComputeSize_PostChildren();

		m_visibleRect = Core::Rect(m_absPos.x, m_absPos.x + m_size.x, m_absPos.y, m_absPos.y + m_size.y);
	}

	void Layout::ReComputeSize_PostChildren()
	{
		if (m_layout.m_widthPolicy == CONTENT)
		{
			int maxSize = 0;
			for (const Widget* pChild : m_children)
			{
				if (!pChild->IsEnabled())
					continue;

				int max = pChild->GetWidth() + pChild->GetScreenX() - GetScreenX();
				if (max > maxSize) maxSize = max;
			}

			m_size.x = maxSize;
		}
		if (m_layout.m_heightPolicy == CONTENT)
		{
			int maxSize = 0;
			for (const Widget* pChild : m_children)
			{
				if (!pChild->IsEnabled())
					continue;

				int max = pChild->GetHeight() + pChild->GetScreenY() - GetScreenY();
				if (max > maxSize) maxSize = max;
			}

			m_size.y = maxSize;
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
