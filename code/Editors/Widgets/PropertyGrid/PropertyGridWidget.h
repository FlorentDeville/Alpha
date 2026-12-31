/********************************************************************************/
/* Copyright (C) 2025 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include "Core/Collections/Array.h"

#include "Widgets/Widgets/ScrollContainer.h"

namespace Widgets
{
	class Label;
	class Layout;
}

namespace Editors
{
	class PropertyGridItem;

	class PropertyGridWidget : public Widgets::ScrollContainer
	{
	public:
		using Parent = Widgets::ScrollContainer;

		PropertyGridWidget();
		~PropertyGridWidget();

		void AddProperty(PropertyGridItem* pProperty, int depth = 0);
		void InsertProperty(PropertyGridItem* pNewProperty, const PropertyGridItem* pInsertAfter, int depth = 0);

		void RemoveProperty(PropertyGridItem* pProperty);

		void SetClassName(const std::string& className);

		void ClearAllItems();

		Core::Array<PropertyGridItem*>& GetPropertyGridItems();

	private:
		Core::Array<PropertyGridItem*> m_properties;

		Widgets::Layout* m_pInternalLayout;

		Widgets::Label* m_pClassName;

		//Width of the name column
		uint32_t m_nameColumnWidth;
		uint32_t m_rowHeight;
	};
}
