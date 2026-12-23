/********************************************************************************/
/* Copyright (C) 2025 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Editors/Widgets/Dialog/UserInputDialog.h"

#include "Widgets/Button.h"
#include "Widgets/Label.h"
#include "Widgets/Layout.h"
#include "Widgets/TextBox.h"
#include "Widgets/WidgetMgr.h"

namespace Editors
{
	UserInputDialog::UserInputDialog(const std::string& title, const std::string& defaultValue)
		: Widgets::ModalWindow(title)
	{
		const int WINDOW_WIDTH = 500;
		const int WINDOW_HEIGHT = 70;
		const int OK_CANCEL_HEIGHT = 50;

		SetSize(Core::UInt2(WINDOW_WIDTH, WINDOW_HEIGHT));
		SetSizeStyle(Widgets::HSIZE_DEFAULT, Widgets::VSIZE_DEFAULT);
		SetPositionStyle(Widgets::Widget::HPOSITION_STYLE::CENTER, Widgets::Widget::VPOSITION_STYLE::MIDDLE);

		//vlayout
		Widgets::Layout* pVLayout = new Widgets::Layout();
		pVLayout->SetDirection(Widgets::Layout::Vertical);
		pVLayout->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		AddWidget(pVLayout);

		//input
		m_pTextBox = new Widgets::TextBox();
		m_pTextBox->SetText(defaultValue);
		m_pTextBox->SetSize(Core::UInt2(0, 20));
		m_pTextBox->SetSizeStyle(Widgets::HSIZE_STRETCH | Widgets::VSIZE_DEFAULT);
		m_pTextBox->OnValidate([this](const std::string& text) { OnOk(); });
		m_pTextBox->OnEscape([this]() { OnCancel(); });
		pVLayout->AddWidget(m_pTextBox);

		//ok cancel button
		Widgets::Layout* pHLayout = new Widgets::Layout();
		pHLayout->SetDirection(Widgets::Layout::Horizontal);
		pHLayout->SetSizeStyle(Widgets::HSIZE_STRETCH, Widgets::VSIZE_STRETCH);
		pVLayout->AddWidget(pHLayout);

		Widgets::Button* pOkButton = new Widgets::Button(250, OK_CANCEL_HEIGHT, 0, 0);
		Widgets::Label* pOkLabel = new Widgets::Label(0, 0, 1, "Ok");
		pOkLabel->SetSizeStyle(Widgets::HSIZE_FIT, Widgets::VSIZE_FIT);
		pOkLabel->SetPositionStyle(Widget::HPOSITION_STYLE::CENTER, Widget::VPOSITION_STYLE::MIDDLE);
		pOkButton->AddWidget(pOkLabel);
		pOkButton->SetSizeStyle(Widgets::HSIZE_DEFAULT | Widgets::VSIZE_STRETCH);
		pOkButton->OnClick([this]() { OnOk(); });

		pHLayout->AddWidget(pOkButton);

		Widgets::Button* pCancelButton = new Widgets::Button(250, OK_CANCEL_HEIGHT, 0, 0);
		Widgets::Label* pCancelLabel = new Widgets::Label(0, 0, 1, "Cancel");
		pCancelLabel->SetSizeStyle(Widgets::HSIZE_FIT, Widgets::VSIZE_FIT);
		pCancelLabel->SetPositionStyle(Widget::HPOSITION_STYLE::CENTER, Widget::VPOSITION_STYLE::MIDDLE);
		pCancelButton->AddWidget(pCancelLabel);
		pCancelButton->SetSizeStyle(Widgets::HSIZE_DEFAULT | Widgets::VSIZE_STRETCH);
		pCancelButton->OnClick([this]() { OnCancel(); });
		pHLayout->AddWidget(pCancelButton);
	}

	UserInputDialog::~UserInputDialog()
	{ }

	void UserInputDialog::Open()
	{
		Widgets::WidgetMgr::Get().OpenModalWindow(this);
		m_pTextBox->SetFocus();
	}

	void UserInputDialog::OnOk()
	{
		m_onInputValidated(m_pTextBox->GetText());

		Close();
	}

	void UserInputDialog::OnCancel()
	{
		Close();
	}
}
