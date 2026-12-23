/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Label.h"

#include "Rendering/Font/FontMgr.h"
#include "Rendering/RenderModule.h"

#include "Widgets/Tools/SizeStyle.h"
#include "Widgets/WidgetMgr.h"

namespace Widgets
{
	Label::Label()
		: Widget(0, 20, 0, 0)
		, m_fontScale(1)
		, m_text()
	{
		SetSizePolicy(FILL, FIXED);
		m_focusPolicy = Widget::FOCUS_POLICY::NO_FOCUS;
	}

	Label::Label(const std::string& text)
		: Label(0, 0, 1, text)
	{
		Rendering::FontId fontId = WidgetMgr::Get().GetUIFontId();
		const Rendering::Font* pFont = Rendering::FontMgr::Get().GetFont(fontId);
		DirectX::XMUINT2 size;
		pFont->ComputeRect(text, size);

		Core::UInt2 coreSize(size.x, size.y);
		SetSize(coreSize);
		SetSizePolicy(FILL, FIXED);
	}

	Label::Label(int32_t locX, int32_t locY, float scale, const std::string& text)
		: Widget(0, 0, locX, locY)
		, m_fontScale(scale)
		, m_text(text)
	{
		Rendering::FontId fontId = WidgetMgr::Get().GetUIFontId();
		const Rendering::Font* pFont = Rendering::FontMgr::Get().GetFont(fontId);
		DirectX::XMUINT2 size;
		pFont->ComputeRect(text, size);
		
		Core::UInt2 coreSize(size.x, size.y);
		SetSize(coreSize);

		SetSizePolicy(FILL, FIXED);
		m_focusPolicy = Widget::FOCUS_POLICY::NO_FOCUS;
	}

	Label::~Label()
	{}

	void Label::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		if (m_isVisibleRectDirty)
		{
			m_visibleRect = Core::Rect(m_absPos.x, m_absPos.x + m_size.x, m_absPos.y, m_absPos.y + m_size.y);
			Core::Rect parent(scissor.m_left, scissor.m_right, scissor.m_top, scissor.m_bottom);

			m_visibleRect.Intersect(parent);
			m_isVisibleRectDirty = false;
		}

		DirectX::XMFLOAT3 uiPos((float)m_absPos.x, (float)m_absPos.y, (float)m_absPos.z);

		D3D12_RECT localScissorRect;
		localScissorRect.left = m_absPos.x;
		localScissorRect.right = m_absPos.x + m_size.x;
		localScissorRect.top = m_absPos.y;
		localScissorRect.bottom = m_absPos.y + m_size.y;

		//Discard the text if it goes out of the scissor vertically. I still send the
		//render request if it goes out horizontally because the rendering will only discard the
		//characters outside.
		if (localScissorRect.bottom > scissor.m_bottom)
			return;

		if (localScissorRect.top < scissor.m_top)
			return;

		//intersect the scissor with the box of the widget
		if (localScissorRect.left < scissor.m_left) localScissorRect.left = scissor.m_left;
		if (localScissorRect.top < scissor.m_top) localScissorRect.top = scissor.m_top;
		if (localScissorRect.right > scissor.m_right) localScissorRect.right = scissor.m_right;

		if (localScissorRect.left >= localScissorRect.right || localScissorRect.top >= localScissorRect.bottom)
			return;

		DirectX::XMUINT4 localScissor(localScissorRect.left, localScissorRect.top, localScissorRect.right - localScissorRect.left, localScissorRect.bottom - localScissorRect.top);
		Rendering::RenderModule::Get().PrepareRenderText(m_text, WidgetMgr::Get().GetUIFontId(), uiPos, DirectX::XMFLOAT2(m_fontScale, m_fontScale), localScissor, Widget::NEAR_CAMERA_PLANE, Widget::FAR_CAMERA_PLANE);
	}

	Core::UInt2 Label::MeasureContent(const Core::UInt2& availableSize)
	{
		Rendering::FontId fid = WidgetMgr::Get().GetUIFontId();
		const Rendering::Font* pFont = Rendering::FontMgr::Get().GetFont(fid);
	
		DirectX::XMUINT2 textSize;
		pFont->ComputeRect(m_text, textSize);

		Core::UInt2 desiredSize(textSize.x, textSize.y);
		m_desiredSize = desiredSize;
		return desiredSize;
	}

	void Label::ReComputeSize(const Core::UInt2& parentSize)
	{
		bool anyNotFit = (m_layout.m_widthPolicy != CONTENT) && (m_layout.m_heightPolicy != CONTENT);
		bool anyFit = (m_layout.m_widthPolicy == CONTENT) || (m_layout.m_heightPolicy == CONTENT);

		if (anyNotFit)
		{
			Widget::ReComputeSize(parentSize);
		}

		if (anyFit)
		{
			Rendering::FontId fid = WidgetMgr::Get().GetUIFontId();
			const Rendering::Font* pFont = Rendering::FontMgr::Get().GetFont(fid);

			DirectX::XMUINT2 textSize;
			pFont->ComputeRect(m_text, textSize);

			if (m_layout.m_widthPolicy == CONTENT)
			{
				m_size.x = textSize.x;
			}

			if (m_layout.m_heightPolicy == CONTENT)
			{
				m_size.y = textSize.y;
			}
		}
	}

	void Label::ReComputeSize_PostChildren()
	{
		//don't do anything
	}

	void Label::SetFontScale(float scale)
	{
		m_fontScale = scale;
	}

	void Label::SetText(const std::string& text)
	{
		m_text = text;
	}
}
