/********************************************************************************/
/* Copyright (C) 2023 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/MenuBar.h"

#include "Widgets/Button.h"
#include "Widgets/Events/FocusEvent.h"
#include "Widgets/Label.h"
#include "Widgets/Layout.h"
#include "Widgets/Menu.h"
#include "Widgets/Tools/SizeStyle.h"
#include "Widgets/WidgetMgr.h"

//#pragma optimize("", off)

namespace Widgets
{
	MenuBar::MenuBar()
		:Widget()
		, m_ignoreClick(false)
	{
		SetSizePolicy(FILL, CONTENT);

		m_pLayout = new Layout();
		m_pLayout->SetDirection(Layout::Direction::Horizontal);
		m_pLayout->SetSizePolicy(FILL, CONTENT);
		AddWidget(m_pLayout);
	}

	MenuBar::~MenuBar()
	{
		for (Widget* pMenu : m_menusArray)
		{
			pMenu->DeleteAllChildren();
			delete pMenu;
		}

		m_menusArray.clear();
	}

	Menu* MenuBar::AddMenu(const std::string& name)
	{
		//create the menu button
		Button* pNewButton = new Button(name);
		pNewButton->GetHoverStyle().SetBorderColor(Color(0.44f, 0.44f, 0.44f, 1.f));

		m_pLayout->AddWidget(pNewButton);

		m_buttonsArray.push_back(pNewButton);

		//now create the real menu
		Menu* pNewMenu = new Menu();
		pNewMenu->Disable();
		m_menusArray.push_back(pNewMenu);

		pNewButton->OnClick([this, pNewButton, pNewMenu]() -> bool { return OnClick_MenuButton(pNewButton, pNewMenu); });
		pNewMenu->OnFocusLost([this, pNewButton, pNewMenu](const FocusEvent& ev) { OnLoseFocus_Menu(ev, pNewButton, pNewMenu); });
		pNewMenu->OnOpen([this, pNewButton, pNewMenu]()
			{
				Margin& margin = pNewMenu->GetMargin();
				margin.m_left = pNewButton->GetScreenX();
				margin.m_top = pNewButton->GetScreenY() + pNewButton->GetHeight();
				OnOpen_Menu(pNewButton);
			});
		pNewMenu->OnClose([this, pNewButton]() { OnClose_Menu(pNewButton); });
		pNewMenu->SetParent(this);
		return pNewMenu;
	}

	Button* MenuBar::AddButton(const std::string& title)
	{
		Button* pNewButton = new Button(title);
		pNewButton->GetHoverStyle().SetBorderColor(Color(0.44f, 0.44f, 0.44f, 1.f));

		m_pLayout->AddWidget(pNewButton);
		return pNewButton;
	}

	void MenuBar::AddSeparator()
	{
		Container* pContainer = new Container(2, 20);
		pContainer->GetDefaultStyle().SetBackgroundColor(Color(61, 61, 61));
		m_pLayout->AddWidget(pContainer);
	}

	void MenuBar::Resize(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize)
	{
		Widget::Resize(parentAbsPos, parentSize);

		//recompute the position of every menu
		for(int ii = 0; ii < m_menusArray.size(); ++ii)
		{
			Menu* pMenu = m_menusArray[ii];
			Button* pButton = m_buttonsArray[ii];

			Core::Int3 position;
			position.x = pButton->GetScreenX();
			position.y = pButton->GetScreenY() + pButton->GetHeight();
			position.z = 10;

			pMenu->Resize(position, parentSize);
		}
	}

	void MenuBar::ResizeChildren()
	{
		m_pLayout->Resize(m_absPos, m_size);
	}

	void MenuBar::ReComputeSize_PostChildren()
	{
		if (m_layout.m_widthPolicy == CONTENT)
		{
			int max = m_pLayout->GetWidth() + m_pLayout->GetMargin().m_left + m_pLayout->GetMargin().m_right;
			m_size.x = max;
		}

		if (m_layout.m_heightPolicy == CONTENT)
		{
			int max = m_pLayout->GetHeight() + m_pLayout->GetMargin().m_top + m_pLayout->GetMargin().m_bottom;
			m_size.y = max;
		}
	}

	void MenuBar::Enable(bool recursive)
	{
		Widget::Enable(false);
		m_pLayout->Enable(recursive);
	}

	void MenuBar::Disable(bool recursive)
	{
		Widget::Disable(false);
		m_pLayout->Disable(recursive);
	}

	void MenuBar::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		m_pLayout->Draw(windowSize, scissor);
	}

	bool MenuBar::OnClick_MenuButton(Button* pButton, Menu* pMenu)
	{
		if (m_ignoreClick)
		{
			m_ignoreClick = false;
			return true;
		}

		if (!pMenu->IsEnabled())
		{
			pMenu->OpenMenu();
		}
		else
		{
			pMenu->CloseMenu();
		}
		
		return true;
	}

	void MenuBar::OnLoseFocus_Menu(const FocusEvent& ev, Button* pButton, Menu* pMenu)
	{
		//the menu is open and I clicked on the button. It should close it. But in the same frame, the focus will be lost
		//(the menu will close) and the button will receive the click event (the menu will reopen). But what I want is to close the menu. 
		if (ev.m_pFocusGained == pButton)
			m_ignoreClick = true;

		pMenu->CloseMenu();
	}

	void MenuBar::OnOpen_Menu(Button* pButton)
	{
		pButton->Select();
	}

	void MenuBar::OnClose_Menu(Button* pButton)
	{
		pButton->Unselect();
	}
}
