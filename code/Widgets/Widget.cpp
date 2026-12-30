/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widget.h"

#include "Core/Math/Mat44f.h"
#include "Core/Math/Vec4f.h"

#include "Widgets/Events/GlobalEvent.h"
#include "Widgets/Tools/SizeStyle.h"
#include "Widgets/WidgetMgr.h"

namespace Widgets
{
	const float Widget::NEAR_CAMERA_PLANE = 0.1f;
	const float Widget::FAR_CAMERA_PLANE = 100;

	static uint32_t max(uint32_t a, uint32_t b) { return a > b ? a : b; }

	Widget::Widget()
		: m_children()
		, m_size(0, 0)
		, m_margin()
		, m_absPos(0, 0, 0)
		, m_hover(false)
		, m_backgroundColor(Color(0.12f, 0.12f, 0.12f))
		, m_borderColor(Color(1.f, 1.f, 1.f))
		, m_showBorder(false)
		, m_borderWidth(0)
		, m_name()
		, m_enabled(true)
		, m_focusPolicy(FOCUS_POLICY::DEFAULT)
		, m_pParent(nullptr)
		, m_padding()
		, m_visibleRect()
		, m_isVisibleRectDirty(false)
	{
		m_layout.m_widthPolicy = FIXED;
		m_layout.m_heightPolicy = FIXED;
		m_layout.m_defaultSize = Core::UInt2(0, 0);
		m_layout.m_hPositionStyle = HPOSITION_STYLE::NONE;
		m_layout.m_vPositionStyle = VPOSITION_STYLE::NONE;
	}

	Widget::Widget(uint32_t w, uint32_t h, int32_t x, int32_t y)
		: Widget()
	{
		m_size.x = w;
		m_size.y = h;
		m_layout.m_defaultSize = m_size;
		m_margin.m_left = x;
		m_margin.m_top = y;
	}

	Widget::~Widget()
	{
		for (const Widget* pWidget : m_children)
			delete pWidget;
	}

	void Widget::Update(uint64_t dt)
	{}

	void Widget::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		if (!IsEnabled())
			return;

		for (Widget* pChild : m_children)
		{
			if(pChild->IsEnabled())
				pChild->Draw(windowSize, scissor);
		}
	}

	Size Widget::Measure(const Size& availableSize)
	{
		Size availableContentSize = availableSize;

		// calculate the available size based on the size policy.
		// for CONTENT and FILL policy, leave the available size equal to the parent so MeasureContent can measure the children
		// using as much space as possible.
		if (m_layout.m_widthPolicy == FIXED)
			availableContentSize.m_width = m_layout.m_defaultSize.x;

		if (m_layout.m_heightPolicy == FIXED)
			availableContentSize.m_height = m_layout.m_defaultSize.y;

		//remove the border if any. The border takes space even if it's not visible.
		if (m_borderWidth > 0)
		{
			if(!availableContentSize.IsInfiniteWidth())
				availableContentSize.m_width = max(0, availableContentSize.m_width - 2 * m_borderWidth);

			if(!availableContentSize.IsInfiniteHeight())
				availableContentSize.m_height = max(0, availableContentSize.m_height - 2 * m_borderWidth);
		}

		//if I had min and max size, it should be clamped here before passing to the children
		
		//measure the content or children
		Size contentSize = MeasureContent(availableContentSize);
		
		assert(contentSize.IsFinite() && "MeasureContent must return a finite size.");

		//base on policy pick the desired size
		Core::UInt2 desiredSize(0, 0);
		if (m_layout.m_widthPolicy == FIXED)
		{
			desiredSize.x = m_layout.m_defaultSize.x;
		}
		else if (m_layout.m_widthPolicy == FILL)
		{
			if (availableSize.IsInfiniteWidth())
				desiredSize.x = m_layout.m_defaultSize.x;
			else
				desiredSize.x = availableSize.m_width;
		}
		else // CONTENT
		{
			desiredSize.x = contentSize.m_width + m_borderWidth * 2;
		}

		if (m_layout.m_heightPolicy == FIXED)
		{
			desiredSize.y = m_layout.m_defaultSize.y;
		}
		else if (m_layout.m_heightPolicy == FILL)
		{
			if (availableSize.IsInfiniteHeight())
				desiredSize.y = m_layout.m_defaultSize.y;
			else
				desiredSize.y = availableSize.m_height;
		}
		else // CONTENT
		{
			desiredSize.y = contentSize.m_height + m_borderWidth * 2;
		}

		//if I had min and max, clamp it here
		
		//return the desired size. Set it as the size.
		m_desiredSize = desiredSize;
		return Size(desiredSize.x, desiredSize.y);
	}

	void Widget::Arrange(const Core::UInt2& availableSize, const Core::Int3& parentAbsPos)
	{
		//calculate the final size depending on the size policy
		switch (m_layout.m_widthPolicy)
		{
		case FILL:
			m_size.x = availableSize.x;
			break;

		case FIXED: //when FIXED, Measure already set desiredSize to defaultSize
		case CONTENT:
			m_size.x = m_desiredSize.x;
		}

		switch (m_layout.m_heightPolicy)
		{
		case FILL:
			m_size.y = availableSize.y;
			break;

		case FIXED: //when FIXED, Measure already set desiredSize to defaultSize
		case CONTENT:
			m_size.y = m_desiredSize.y;
		}
	
		//clamp to parentSize
		if (availableSize.x < m_size.x) m_size.x = availableSize.x;
		if (availableSize.y < m_size.y) m_size.y = availableSize.y;

		//calculate the final size depending on the position style
		switch (m_layout.m_hPositionStyle)
		{
		case HPOSITION_STYLE::NONE:
			m_absPos.x = parentAbsPos.x + m_margin.m_left;
			break;

		case HPOSITION_STYLE::LEFT:
			m_absPos.x = parentAbsPos.x;
			break;

		case HPOSITION_STYLE::CENTER:
			m_absPos.x = parentAbsPos.x + (availableSize.x / 2) - (m_size.x / 2);
			break;

		case HPOSITION_STYLE::RIGHT:
			m_absPos.x = parentAbsPos.x + availableSize.x - m_size.x;
			break;
		}

		switch (m_layout.m_vPositionStyle)
		{
		case VPOSITION_STYLE::NONE:
			m_absPos.y = parentAbsPos.y + m_margin.m_top;
			break;

		case VPOSITION_STYLE::TOP:
			m_absPos.y = parentAbsPos.y;
			break;

		case VPOSITION_STYLE::MIDDLE:
			m_absPos.y = parentAbsPos.y + (availableSize.y / 2) - (m_size.y / 2);
			break;

		case VPOSITION_STYLE::BOTTOM:
			m_absPos.y = parentAbsPos.y + availableSize.y - m_size.y;
			break;
		}

		m_absPos.z = parentAbsPos.z - 1;

		//pass down to the children
		ArrangeContent(m_size, m_absPos);

		m_visibleRect = Core::Rect(m_absPos.x, m_absPos.x + m_size.x, m_absPos.y, m_absPos.y + m_size.y);
	}

	Size Widget::MeasureContent(const Size& availableSize)
	{
		//by default return the max size
		Size maxSize;

		for (Widget* pChildren : m_children)
		{
			if (!pChildren->IsEnabled())
				continue;

			Size desiredSize = pChildren->Measure(availableSize);
			desiredSize.m_width += pChildren->GetMargin().m_left + pChildren->GetMargin().m_right;
			desiredSize.m_height += pChildren->GetMargin().m_top + pChildren->GetMargin().m_bottom;

			maxSize.m_width = max(maxSize.m_width, desiredSize.m_width);
			maxSize.m_height = max(maxSize.m_height, desiredSize.m_height);
		}

		return maxSize;
	}

	void Widget::ArrangeContent(const Core::UInt2& parentSize, const Core::Int3& parentPosition)
	{
		for (Widget* pChildren : m_children)
		{
			if (!pChildren->IsEnabled())
				continue;

			pChildren->Arrange(parentSize, parentPosition);
		}
	}

	void Widget::ReComputeSize(const Core::UInt2& parentSize)
	{
		if (m_layout.m_widthPolicy == FILL)
			m_size.x = parentSize.x - m_margin.m_left - m_margin.m_right;
		if (m_layout.m_heightPolicy == FILL)
			m_size.y = parentSize.y - m_margin.m_top - m_margin.m_bottom;

		//crop the size to the parent if the style is default
		//if ((m_layout.m_sizeStyle & FIXED) != 0 && m_defaultSize.x > parentSize.x - m_locPos.x)
		//	m_size.x = parentSize.x - m_locPos.x;
		//if ((m_layout.m_sizeStyle & FILL) != 0 && m_defaultSize.y > parentSize.y - m_locPos.y)
		//	m_size.y = parentSize.y - m_locPos.y;
	}

	void Widget::ReComputeSize_PostChildren()
	{
		if (m_layout.m_widthPolicy == CONTENT)
		{
			if (m_children.empty())
			{
				m_size.x = m_layout.m_defaultSize.x;
			}
			else
			{
				int maxSize = 0;
				for (const Widget* pChild : m_children)
				{
					if (!pChild->IsEnabled())
						continue;

					int max = pChild->GetWidth() + pChild->GetMargin().m_left + pChild->GetMargin().m_right;
					if (max > maxSize) maxSize = max;
				}

				m_size.x = maxSize;
			}
		}
		if (m_layout.m_heightPolicy == CONTENT)
		{
			if (m_children.empty())
			{
				m_size.y = m_layout.m_defaultSize.y;
			}
			else
			{
				int maxSize = 0;
				for (const Widget* pChild : m_children)
				{
					if (!pChild->IsEnabled())
						continue;

					int max = pChild->GetHeight() + pChild->GetMargin().m_top + pChild->GetMargin().m_bottom;
					if (max > maxSize) maxSize = max;
				}

				m_size.y = maxSize;
			}
		}
	}

	void Widget::ReComputePosition(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize)
	{
		switch (m_layout.m_hPositionStyle)
		{
		case HPOSITION_STYLE::NONE:
			m_absPos.x = parentAbsPos.x + m_margin.m_left;
			break;

		case HPOSITION_STYLE::LEFT:
			m_absPos.x = parentAbsPos.x;
			break;

		case HPOSITION_STYLE::CENTER:
			m_absPos.x = parentAbsPos.x + (parentSize.x / 2) - (m_size.x / 2);
			break;

		case HPOSITION_STYLE::RIGHT:
			m_absPos.x = parentAbsPos.x + parentSize.x - m_size.x;
			break;
		}

		switch (m_layout.m_vPositionStyle)
		{
		case VPOSITION_STYLE::NONE:
			m_absPos.y = parentAbsPos.y + m_margin.m_top;
			break;

		case VPOSITION_STYLE::TOP:
			m_absPos.y = parentAbsPos.y;
			break;

		case VPOSITION_STYLE::MIDDLE:
			m_absPos.y = parentAbsPos.y + (parentSize.y / 2) - (m_size.y / 2);
			break;

		case VPOSITION_STYLE::BOTTOM:
			m_absPos.y = parentAbsPos.y + parentSize.y - m_size.y;
			break;
		}

		m_absPos.z = parentAbsPos.z - 1;

		m_visibleRect = Core::Rect(m_absPos.x, m_absPos.x + m_size.x, m_absPos.y, m_absPos.y + m_size.y);
	}

	void Widget::ResizeChildren()
	{
		for (Widget* pChild : m_children)
		{
			if (!pChild->IsEnabled())
				continue;
			pChild->Resize(m_absPos, m_size);
		}
	}

	void Widget::Resize(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize)
	{
		//I think there is a pattern here to figure out where first the widget is sized/positioned based on the parents.
		//Then its children are resized. And finally the widget is sized/positioned again after its childrens are updated.

		ReComputeSize(parentSize);
		ReComputePosition(parentAbsPos, parentSize);

		ResizeChildren();

		Core::UInt2 oldSize = m_size;

		ReComputeSize_PostChildren();

		m_visibleRect = Core::Rect(m_absPos.x, m_absPos.x + m_size.x, m_absPos.y, m_absPos.y + m_size.y);
		m_isVisibleRectDirty = true;

		//If my children forced me to change my size then I might need to reposition the children.
		//For example the tab header have a Container with a Label. The Label stretches to contains the entire text
		//and the container fits the label. So the container.ReComputeSize_PostChildren will change the size of the container
		//to fit the label. Now I need to recompute the location of the label because it needs to be centered.
		if (oldSize != m_size)
		{
			for (Widget* pChild : m_children)
				pChild->ReComputePosition(m_absPos, m_size);
		}
	}

	bool Widget::Handle(const GlobalEvent& event)
	{
		bool handled = false;

		switch (event.m_id)
		{
		case EventType::kMouseEnter:
			m_hover = true;
			if (m_onMouseEnter)
			{
				m_onMouseEnter(event.m_param.m_mouseEvent);
				return true;
			}
			break;

		case EventType::kMouseExit:
			m_hover = false;
			if (m_onMouseExit)
			{
				m_onMouseExit(event.m_param.m_mouseEvent);
				return true;
			}
			break;

		case EventType::kMouseDown:
		{
			if (m_onMouseDown)
			{
				m_onMouseDown(event.m_param.m_mouseEvent);
				handled = true;
			}
		}
		break;

		case EventType::kMouseMove:
		{
			if (m_onMouseMove)
			{
				m_onMouseMove(event.m_param.m_mouseEvent);
				handled = true;
			}
		}
		break;

		case EventType::kMouseUp:
		{
			if (m_onMouseUp)
			{
				m_onMouseUp(event.m_param.m_mouseEvent);
				handled = true;
			}
			break;
		}

		case EventType::kMouseDoubleClick:
		{
			if (m_onMouseDoubleClick)
			{
				m_onMouseDoubleClick(event.m_param.m_mouseEvent);
				handled = true;
			}
			break;
		}
		break;

		default:
			break;
		}

		return handled;
	}

	void Widget::AddWidget(Widget* pWidget)
	{
		m_children.push_back(pWidget);
		WidgetMgr::Get().RegisterWidget(pWidget);
		pWidget->m_pParent = this;
	}

	void Widget::InsertWidget(Widget* pWidget, int position)
	{
		std::vector<Widget*>::iterator it = m_children.begin();
		std::advance(it, position);

		m_children.insert(it, pWidget);
		WidgetMgr::Get().RegisterWidget(pWidget);
		pWidget->m_pParent = this;
	}

	void Widget::DeleteChild(Widget* pWidget)
	{
		WidgetMgr::Get().UnregisterWidget(pWidget);

		std::vector<Widget*>::const_iterator it = std::find(m_children.cbegin(), m_children.cend(), pWidget);
		if (it == m_children.cend())
			return;

		m_children.erase(it);
		pWidget->DeleteAllChildren();
		
		delete pWidget;
	}

	void Widget::DeleteAllChildren()
	{
		for (Widget* pChild : m_children)
		{
			WidgetMgr::Get().UnregisterWidget(pChild);
			pChild->DeleteAllChildren();
			delete pChild;
		}

		m_children.clear();
	}

	void Widget::Enable(bool recursive)
	{
		m_enabled = true;

		if (recursive)
		{
			for (Widget* pWidget : m_children)
				pWidget->Enable(recursive);
		}
	}

	void Widget::Disable(bool recursive)
	{
		m_enabled = false;

		if (recursive)
		{
			for (Widget* pWidget : m_children)
				pWidget->Disable(recursive);
		}
	}

	Margin& Widget::GetMargin()
	{
		return m_margin;
	}

	const Margin& Widget::GetMargin() const
	{
		return m_margin;
	}

	void Widget::SetParent(Widget* pParent)
	{
		m_pParent = pParent;
	}

	void Widget::SetSize(const Core::UInt2& size)
	{
		m_layout.m_defaultSize = size;
		m_size = size;
	}

	void Widget::SetWidth(uint32_t width)
	{
		m_layout.m_defaultSize.x = width;
		m_size.x = width;
	}

	void Widget::SetHeight(uint32_t height)
	{
		m_layout.m_defaultSize.y = height;
		m_size.y = height;
	}

	void Widget::SetFocus()
	{
		Widgets::WidgetMgr& widgetMgr = Widgets::WidgetMgr::Get();
		widgetMgr.SetFocus(this);
	}

	void Widget::SetBackgroundColor(const Color& color)
	{
		m_backgroundColor = color;
	}

	void Widget::SetSizePolicy(SizePolicy width, SizePolicy height)
	{
		m_layout.m_widthPolicy = width;
		m_layout.m_heightPolicy = height;
	}

	void Widget::SetSizePolicy(SizePolicy policy)
	{
		SetSizePolicy(policy, policy);
	}

	void Widget::SetPositionStyle(Widget::HPOSITION_STYLE hStyle, Widget::VPOSITION_STYLE vStyle)
	{
		m_layout.m_hPositionStyle = hStyle;
		m_layout.m_vPositionStyle = vStyle;
	}

	void Widget::SetName(const std::string& name)
	{
		m_name = name;
	}

	void Widget::SetFocusPolicy(FOCUS_POLICY policy, bool recursive)
	{
		m_focusPolicy = policy;

		if (recursive)
		{
			for (Widget* pChild : m_children)
				pChild->SetFocusPolicy(policy, recursive);
		}
	}

	Core::UInt2 Widget::GetSize() const
	{
		return m_size;
	}

	Core::UInt2 Widget::GetDesiredSize() const
	{
		return m_desiredSize;
	}

	SizePolicy Widget::GetWidthSizePolicy() const
	{
		return m_layout.m_widthPolicy;
	}

	SizePolicy Widget::GetHeightSizePolicy() const
	{
		return m_layout.m_heightPolicy;
	}

	int32_t Widget::GetScreenX() const
	{
		return m_absPos.x;
	}

	int32_t Widget::GetScreenY() const
	{
		return m_absPos.y;
	}

	uint32_t Widget::GetWidth() const
	{
		return m_size.x;
	}

	uint32_t Widget::GetHeight() const
	{
		return m_size.y;
	}

	Widget::FOCUS_POLICY Widget::GetFocusPolicy() const
	{
		return m_focusPolicy;
	}

	bool Widget::HasFocus() const
	{
		return Widgets::WidgetMgr::Get().GetFocusedWidget() == this;
	}

	const std::vector<Widget*>& Widget::GetChildren() const
	{
		return m_children;
	}

	uint32_t Widget::GetChildrenCount() const
	{
		return static_cast<uint32_t>(m_children.size());
	}

	Widget* Widget::GetChild(int ii)
	{
		return m_children[ii];
	}

	Widget* Widget::GetParent()
	{
		return m_pParent;
	}

	bool Widget::IsInsideVisibleRect(uint32_t screenX, uint32_t screenY) const
	{
		return m_visibleRect.IsInside(screenX, screenY);
	}

	bool Widget::IsEnabled() const
	{
		return m_enabled;
	}

	void Widget::CaptureMouse()
	{
		WidgetMgr::Get().CaptureMouse(this);
	}

	void Widget::ReleaseMouse()
	{
		WidgetMgr::Get().CaptureMouse(nullptr);
	}

	void Widget::PostEvent(const PostedEventCallback& event)
	{
		WidgetMgr::Get().PostEvent(event);
	}

	void Widget::ComputeWVPMatrix(const Core::Float2& windowSize, Core::Mat44f& wvp) const
	{
		float width = static_cast<float>(m_size.x);
		float height = static_cast<float>(m_size.y);
		Core::Mat44f scale = Core::Mat44f::CreateScaleMatrix(Core::Vec4f(width, height, 0, 0));

		//position : top left corner
		float windowWidth = windowSize.x;
		float windowHeight = windowSize.y;

		//compute the position on the screen.
		//this is in screen space coordinate but the unit is a pixel
		//so the origin is the center of the screen and it goes from [-window size / 2; window size / 2]
		float x = (float)m_absPos.x + (width * 0.5f) - (windowWidth * 0.5f);
		float y = -m_absPos.y - (height * 0.5f) + (windowHeight * 0.5f);
		float z = (float)m_absPos.z;
		Core::Mat44f position = Core::Mat44f::CreateTranslationMatrix(x, y, z);

		Core::Mat44f view = Core::Mat44f::CreateLookAt(Core::Vec4f(0, 0, 0, 1), Core::Vec4f(0, 0, 10, 0), Core::Vec4f(0, 1, 0, 1));

		float halfProjWidth = windowWidth * 0.5f;
		float halfProjHeight = windowHeight * 0.5f;
		Core::Mat44f projection = Core::Mat44f::CreateOrthographic(-halfProjWidth, halfProjWidth, -halfProjHeight, halfProjHeight, NEAR_CAMERA_PLANE, FAR_CAMERA_PLANE);

		wvp = scale * position * view * projection;
	}

	void Widget::Internal_Render()
	{}
}
