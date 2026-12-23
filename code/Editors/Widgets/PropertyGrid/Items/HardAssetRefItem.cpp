/********************************************************************/
/* © 2025 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************/

#include "Editors/Widgets/PropertyGrid/Items/HardAssetRefItem.h"

#include "Core/Reflection/FieldDescriptor.h"

#include "Editors/ObjectWatcher/ObjectWatcher.h"
#include "Editors/Widgets/Dialog/AssetDialog.h"

#include "Systems/Assets/AssetMgr.h"
#include "Systems/Assets/AssetRef/HardAssetRefRaw.h"

#include "Widgets/Button.h"
#include "Widgets/Label.h"
#include "Widgets/Layout.h"
#include "Widgets/TextBox.h"

namespace Editors
{
	HardAssetRefItem::HardAssetRefItem(void* pObj, const Core::FieldDescriptor* pField, uint32_t index)
		: PropertyGridItem(pObj, pField, index)
		, m_pTextbox()
	{ }

	HardAssetRefItem::~HardAssetRefItem()
	{ }

	void HardAssetRefItem::CreateWidgets()
	{
		Widgets::Layout* pLayout = new Widgets::Layout(Widgets::Layout::Horizontal_Reverse, Widgets::HSIZE_STRETCH, Widgets::VSIZE_FIT);

		Widgets::Label* pLabel = new Widgets::Label("...");
		pLabel->SetSizeStyle(Widgets::HSIZE_FIT, Widgets::VSIZE_FIT);
		pLabel->SetPositionStyle(Widgets::Widget::HPOSITION_STYLE::CENTER, Widgets::Widget::VPOSITION_STYLE::MIDDLE);

		Widgets::Button* pButton = new Widgets::Button(30, 20, 0, 0);
		pButton->SetSizeStyle(Widgets::HSIZE_DEFAULT, Widgets::VSIZE_DEFAULT);
		pButton->AddWidget(pLabel);
		pButton->OnClick([this]()
			{
				const Core::TypeDescriptor* pTemplateParamType = m_pField->GetType()->GetTemplateParamType();
				const Systems::NewAssetType* pAssetType = Systems::AssetMgr::Get().GetAssetTypeFromClassName(pTemplateParamType->GetSid());
				if (!pAssetType)
					return;

				AssetDialog* pDialog = new AssetDialog(pAssetType->GetSid());
				pDialog->Open();
				pDialog->OnOk([this](Systems::NewAssetId id)
					{
						ObjectWatcher::OPERATION op = m_pField->GetType()->IsContainer() ? ObjectWatcher::SET_ELEMENT : ObjectWatcher::SET_FIELD;

						Systems::HardAssetRefRaw hardRef(id);
						hardRef.Load(Systems::LoadingDomain::EDITOR);

						ObjectWatcher::Get().ModifyField(m_pObj, m_pField, op, m_index, &hardRef);
					});
			});

		pLayout->AddWidget(pButton);

		m_pTextbox = new Widgets::TextBox();
		m_pTextbox->SetReadOnly(true);
		pLayout->AddWidget(m_pTextbox);

		UpdateValue();

		m_pNameWidget = CreateDefaultItemLabel();
		m_pEditingWidget = pLayout;
	}

	void HardAssetRefItem::UpdateValue()
	{
		Systems::HardAssetRefRaw* pRaw = m_pField->GetDataPtr<Systems::HardAssetRefRaw>(m_pObj);
		Systems::NewAssetId id = pRaw->GetAssetId();
		Systems::AssetMetadata* pMetadata = Systems::AssetMgr::Get().GetMetadata(id);
		if (pMetadata)
			m_pTextbox->SetText(pMetadata->GetVirtualName() + " (" + pMetadata->GetAssetId().ToString() + ")");
		else
			m_pTextbox->SetText("Unknown");

		pRaw->Load(Systems::LoadingDomain::EDITOR);
	}
}
