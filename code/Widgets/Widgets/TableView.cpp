/********************************************************************************/
/* Copyright (C) 2023 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Widgets/Widgets/TableView.h"

#include "Core/Math/Mat44f.h"
#include "Core/Math/Vec4f.h"

#include "Rendering/Mesh/MeshMgr.h"
#include "Rendering/PipelineState/PipelineStateMgr.h"

#include "Widgets/Events/MouseEvent.h"
#include "Widgets/Models/AbstractViewModel.h"
#include "Widgets/Models/ModelIndex.h"
#include "Widgets/Models/SelectionModel.h"
#include "Widgets/Models/SelectionRow.h"
#include "Widgets/Widgets/TableViewStyle.h"

#include "Widgets/Label.h"
#include "Widgets/Layout.h"
#include "Widgets/Split.h"
#include "Widgets/Tools/AlternateColorCBuffer.h"
#include "Widgets/WidgetMgr.h"

namespace Widgets
{
	TableView::TableView()
		: Parent()
		, m_pModel(nullptr)
		, m_oddRowBackgroundColor(TableViewStyle::s_oddRowBackgroundColor)
		, m_evenRowBackgroundColor(TableViewStyle::s_evenRowBackgroundColor)
		, m_hoverBackgroundColor(TableViewStyle::s_hoverBackgroundColor)
		, m_selectedBorderColor(TableViewStyle::s_selectedBorderColor)
		, m_headerBackgroundColor(TableViewStyle::s_headerBackgroundColor)
		, m_defaultRowBackgroundColor(0.f, 0.f, 0.f, 0.f)
		, m_multiSelectionEnabled(false)
		, m_cellDefaultSize(75, 20)
		, m_columnWidth()
	{
		SetSizeStyle(SIZE_STYLE::HSIZE_STRETCH, SIZE_STYLE::VSIZE_STRETCH);

		m_pLayout = new Layout();
		m_pLayout->SetSizeStyle(SIZE_STYLE::HSIZE_FIT, SIZE_STYLE::VSIZE_FIT);
		m_pLayout->SetDirection(Layout::Vertical);
		m_pLayout->GetDefaultStyle().SetBackgroundColor(Color(0.f, 0.f, 0.f, 0.f)); //transparent
		m_pLayout->GetHoverStyle().SetBackgroundColor(Color(0.f, 0.f, 0.f, 0.f)); //transparent
		AddWidget(m_pLayout);
	}

	TableView::~TableView()
	{
		if (m_pModel)
		{
			delete m_pModel;
			m_pModel = nullptr;
		}
	}

	const AbstractViewModel* TableView::GetModel() const
	{
		return m_pModel;
	}

	void TableView::Draw(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		DrawBackground(windowSize, scissor);

		Parent::Draw(windowSize, scissor);
	}

	void TableView::SetModel(AbstractViewModel* pModel)
	{
		if (m_pModel == pModel)
			return;

		if (m_pModel)
		{
			delete m_pModel;
			m_pModel = nullptr;
		}

		m_pModel = pModel;
		m_pModel->OnCommitInsertRows([this](int start, int count, const ModelIndex& parent) { Model_OnCommitInsertRows(start, count, parent); });
		m_pModel->OnBeforeRemoveRows([this](int start, int count, const ModelIndex& parent) { Model_OnBeforeRemoveRows(start, count, parent); });
		m_pModel->OnAfterRemoveRows([this](int start, int count, const ModelIndex& parent) { Model_OnAfterRemoveRows(start, count, parent); });
		m_pModel->OnDataChanged([this](const ModelIndex& index) { OnDataChanged_SelectionModel(index); });

		SelectionModel* pSelectionModel = m_pModel->GetSelectionModel();
		pSelectionModel->OnSelectionChanged([this](const std::vector<SelectionRow>& selected, const std::vector<SelectionRow>& deselected) { OnSelectionChanged_SelectionModel(selected, deselected); });

		m_columnWidth.Resize(static_cast<uint32_t>(m_pModel->GetColumnCount(Widgets::ModelIndex())), m_cellDefaultSize.x);

		CreateHeader();
		CreateView();
	}

	void TableView::SetMultiSelection(bool enable)
	{
		m_multiSelectionEnabled = enable;
	}

	void TableView::SetColumnWidth(int column, int width)
	{
		if (!m_pModel)
			return;

		int columnCount = m_pModel->GetColumnCount(Widgets::ModelIndex());
		if (column < 0 || column >= columnCount)
			return;

		if (m_columnWidth.GetSize() < static_cast<uint32_t>(columnCount))
			m_columnWidth.Resize(columnCount, m_cellDefaultSize.x);

		m_columnWidth[column] = width;

		std::vector<Widgets::Widget*> rows = m_pLayout->GetChildren();

		//first resize the header
		{
			Widgets::Widget* pHeaderRow = rows[0];
			Widgets::Widget* pCell = pHeaderRow->GetChildren()[column * 2];
			pCell->SetWidth(width);
		}

		//now resize the rows
		for(size_t ii = 1; ii < rows.size(); ++ii)
		{
			Widgets::Widget* pRow = rows[ii];
			Widgets::Widget* pCell = pRow->GetChildren()[column];
			Core::UInt2 size = pCell->GetSize();
			size.x = width;
			pCell->SetSize(size);
		}
	}

	void TableView::CreateHeader()
	{
		Layout* pHeaderLayout = new Layout();
		pHeaderLayout->SetSizeStyle(SIZE_STYLE::HSIZE_STRETCH | SIZE_STYLE::VSIZE_FIT);
		pHeaderLayout->SetDirection(Layout::Horizontal);
		pHeaderLayout->GetDefaultStyle().SetBackgroundColor(m_headerBackgroundColor);
		pHeaderLayout->GetHoverStyle().SetBackgroundColor(m_headerBackgroundColor);

		int columnCount = m_pModel->GetColumnCount(Widgets::ModelIndex());
		for (int jj = 0; jj < columnCount; ++jj)
		{
			std::string data = "  " + m_pModel->GetHeaderData(jj);

			Label* pLabel = new Label(data);

			pLabel->SetSizeStyle(SIZE_STYLE::HSIZE_DEFAULT, SIZE_STYLE::VSIZE_DEFAULT);
			pLabel->SetSize(m_cellDefaultSize);

			pHeaderLayout->AddWidget(pLabel);

			if (jj != columnCount - 1)
			{
				Split* pSplit = new Split(true);
				pSplit->SetSizeStyle(VSIZE_STRETCH);
				pSplit->SetWidth(4);
				pSplit->SetBackgroundColor(Color(61, 61, 61));
				pSplit->OnDrag([this, pLabel, jj](const Core::Int2& mousePosition) { HeaderSplit_OnDrag(mousePosition, pLabel, jj);	});

				pHeaderLayout->AddWidget(pSplit);
			}
		}

		m_pLayout->AddWidget(pHeaderLayout);
	}

	void TableView::CreateView()
	{
		ModelIndex root;

		int rowCount = m_pModel->GetRowCount(root);
		int columnCount = m_pModel->GetColumnCount(root);

		for (int ii = 0; ii < rowCount; ++ii)
		{
			Layout* pRowLayout = CreateItem(ii, columnCount, root);
			m_pLayout->AddWidget(pRowLayout);
		}
	}

	void TableView::OnMouseDown_ItemLayout(const Widgets::MouseEvent& ev, Widgets::Layout* pRowLayout)
	{
		if (!ev.HasButton(MouseButton::LeftButton))
			return;

		int row = GetRowIndex(pRowLayout);
		if (row < 0)
			return;

		ModelIndex start = m_pModel->GetIndex(row, 0, ModelIndex());
		ModelIndex end = m_pModel->GetIndex(row, m_pModel->GetColumnCount(ModelIndex()) - 1, ModelIndex());
		SelectionRow clickedRow(start, end);

		SelectionModel* pSelectionModel = m_pModel->GetSelectionModel();
		bool rowSelected = pSelectionModel->IsRowSelected(clickedRow);

		if (rowSelected)
		{
			//deselect
			SetDeselectedRowStyle(row);
			pSelectionModel->DeselectRow(clickedRow);
		}
		else
		{
			//select
			if (m_multiSelectionEnabled)
			{
				SetSelectedRowStyle(row);
				pSelectionModel->SelectRow(clickedRow);
			}
			else
			{
				const std::list<SelectionRow>& selection = pSelectionModel->GetSelectedRows();
				for (const SelectionRow& sel : selection)
					SetDeselectedRowStyle(sel.GetStartIndex().GetRow());

				SetSelectedRowStyle(row);
				pSelectionModel->SetSelectionRow(clickedRow);
			}
		}
	}

	void TableView::OnMouseDoubleClick_ItemLayout(const Widgets::MouseEvent& ev, Widgets::Layout* pRowLayout)
	{
		int row = GetRowIndex(pRowLayout);
		if (row < 0)
			return;

		ModelIndex idx = m_pModel->GetIndex(row, 0, ModelIndex());
		m_onItemDoubleClick(idx);
	}

	void TableView::SetSelectedRowStyle(int row)
	{
		Widgets::Layout* pLayout = GetRowWidget(row, 0, Widgets::ModelIndex());
		pLayout->GetDefaultStyle().SetBackgroundColor(m_hoverBackgroundColor);
		pLayout->GetDefaultStyle().ShowBorder(true);
		pLayout->GetDefaultStyle().SetBorderColor(m_selectedBorderColor);

		pLayout->GetHoverStyle().SetBackgroundColor(m_hoverBackgroundColor);
		pLayout->GetHoverStyle().ShowBorder(true);
		pLayout->GetHoverStyle().SetBorderColor(m_selectedBorderColor);
	}

	void TableView::SetDeselectedRowStyle(int row)
	{
		Layout* pLayout = GetRowWidget(row, 0, Widgets::ModelIndex());

		pLayout->GetDefaultStyle().SetBackgroundColor(m_defaultRowBackgroundColor);
		pLayout->GetHoverStyle().SetBackgroundColor(m_hoverBackgroundColor);
		pLayout->GetHoverStyle().ShowBorder(false);
		pLayout->GetDefaultStyle().ShowBorder(false);
	}

	void TableView::Model_OnCommitInsertRows(int start, int count, const ModelIndex& parent)
	{
		//This is a table, only root can have children
		if (parent.IsValid())
			return;

		ModelIndex root;
		int columnCount = m_pModel->GetColumnCount(root);
		
		//handle selection!!!!

		for (int ii = start; ii < start + count; ++ii)
		{
			Layout* pRowLayout = CreateItem(ii, columnCount, root);

			int layoutIndex = GetRowLayoutIndex(ii);
			m_pLayout->InsertWidget(pRowLayout, layoutIndex);
		}

		Widgets::WidgetMgr::Get().RequestResize();
	}

	void TableView::Model_OnBeforeRemoveRows(int start, int count, const ModelIndex& parent)
	{
		if (parent.IsValid())
			return;

		Layout* pLayout = GetRowWidget(start, 0, parent);
		if (!pLayout)
			return;

		m_pLayout->DeleteChild(pLayout);
	}

	void TableView::Model_OnAfterRemoveRows(int start, int count, const ModelIndex& parent)
	{
		WidgetMgr::Get().RequestResize();
	}

	void TableView::OnSelectionChanged_SelectionModel(const std::vector<SelectionRow>& selected, const std::vector<SelectionRow>& deselected)
	{
		for (const SelectionRow& deselectedRow : deselected)
		{
			//if the row was removed, it's possible deselected contains an out of range index
			size_t childrenCount = m_pLayout->GetChildren().size();
			int row = deselectedRow.GetStartIndex().GetRow();
			
			if (row < 0 || row >= childrenCount)
				continue;

			SetDeselectedRowStyle(deselectedRow.GetStartIndex().GetRow());
		}

		for (const SelectionRow& selectedRow : selected)
		{
			SetSelectedRowStyle(selectedRow.GetStartIndex().GetRow());
		}
	}

	void TableView::OnDataChanged_SelectionModel(const ModelIndex& index)
	{
		Label* pLabel = GetItem(index.GetRow(), index.GetColumn(), index.GetParent());
		if (!pLabel)
			return;

		std::string value = m_pModel->GetData(index);
		pLabel->SetText(value);
	}

	Widgets::Layout* TableView::CreateItem(int row, int columnCount, const ModelIndex& parent)
	{
		Layout* pRowLayout = new Layout();
		pRowLayout->SetSpace(Core::Int2(5, 0));
		pRowLayout->SetSizeStyle(SIZE_STYLE::HSIZE_FIT | SIZE_STYLE::VSIZE_FIT);
		pRowLayout->SetDirection(Layout::Horizontal);
		pRowLayout->GetHoverStyle().SetBackgroundColor(m_hoverBackgroundColor);
		pRowLayout->OnMouseDown([this, pRowLayout](const Widgets::MouseEvent& ev) { OnMouseDown_ItemLayout(ev, pRowLayout); });
		pRowLayout->OnMouseDoubleClick([this, pRowLayout](const Widgets::MouseEvent& ev) { OnMouseDoubleClick_ItemLayout(ev, pRowLayout); });
		pRowLayout->GetDefaultStyle().SetBackgroundColor(m_defaultRowBackgroundColor);

		for (int jj = 0; jj < columnCount; ++jj)
		{
			ModelIndex rowIndex = m_pModel->GetIndex(row, jj, parent);
			if (!rowIndex.IsValid())
				continue;

			std::string data = m_pModel->GetData(rowIndex);

			Label* pLabel = new Label(data);
			pLabel->SetSizeStyle(SIZE_STYLE::HSIZE_DEFAULT, SIZE_STYLE::VSIZE_DEFAULT);
			Core::UInt2 cellSize(m_columnWidth[jj], m_cellDefaultSize.y);
			pLabel->SetSize(cellSize);

			pRowLayout->AddWidget(pLabel);
		}

		return pRowLayout;
	}

	Label* TableView::GetItem(int row, int column, const ModelIndex& parent)
	{
		Layout* pRowLayout = GetRowWidget(row, column, parent);
		if (!pRowLayout)
			return nullptr;

		Widget* pCell = pRowLayout->GetChildren()[column];
		if (!pCell)
			return nullptr;

		Label* pLabel = static_cast<Label*>(pCell);
		return pLabel;
	}

	Layout* TableView::GetRowWidget(int row, int column, const ModelIndex& parent)
	{
		if (parent.IsValid())
			return nullptr;

		int layoutIndex = GetRowLayoutIndex(row);
		Widget* pRow = m_pLayout->GetChildren()[layoutIndex]; //+1 because the first row is the header
		if (!pRow)
			return nullptr;

		Layout* pRowLayout = static_cast<Layout*>(pRow);
		return pRowLayout;
	}

	int TableView::GetRowIndex(const Layout* pLayout) const
	{
		const std::vector<Widgets::Widget*> children = m_pLayout->GetChildren();
		std::vector<Widgets::Widget*>::const_iterator it = std::find(children.cbegin(), children.cend(), pLayout);

		if (it == children.cend())
			return -1;

		int index = static_cast<int>(std::distance(children.cbegin(), it));
		index = index - 1; //-1 because the first row is the header
		return index;
	}

	int TableView::GetRowLayoutIndex(int row) const
	{
		return row + 1; //+1 because the first row is the header.
	}

	void TableView::HeaderSplit_OnDrag(const Core::Int2& mousePosition, Label* pHeader, int columnIndex)
	{
		int labelRight = pHeader->GetScreenX() + pHeader->GetWidth();
		int offset = mousePosition.x - labelRight;
		int newWidth = pHeader->GetWidth() + offset;

		const int MIN_COLUMN_WIDTH = 10;
		if (newWidth < MIN_COLUMN_WIDTH)
			return;

		SetColumnWidth(columnIndex, newWidth);
		WidgetMgr::Get().RequestResize();
	}

	void TableView::DrawBackground(const Core::Float2& windowSize, const Core::Rect& scissor)
	{
		Core::Mat44f wvp;
		ComputeBackgroundMatrix(windowSize, wvp);
		int valueShowBorder = m_showBorder ? 1 : 0;
		float rect[2] = { (float)m_virtualSize.x, (float)m_virtualSize.y };

		Core::Rect localScissor = scissor;
		if (localScissor.m_left < m_absPos.x) localScissor.m_left = m_absPos.x;
		if (localScissor.m_right > m_absPos.x + (int32_t)m_size.x) localScissor.m_right = m_absPos.x + m_size.x;
		if (localScissor.m_top < m_absPos.y) localScissor.m_top = m_absPos.y;
		if (localScissor.m_bottom > m_absPos.y + (int32_t)m_size.y) localScissor.m_bottom = m_absPos.y + m_size.y;

		if (m_showVScrollBar)
			localScissor.m_right -= SCROLL_CONTAINER_SIZE;
		if (m_showHScrollBar)
			localScissor.m_bottom -= SCROLL_CONTAINER_SIZE;

		{
			WidgetMgr& widgetMgr = WidgetMgr::Get();
			Rendering::RenderModule& render = Rendering::RenderModule::Get();
			Rendering::PipelineStateMgr& psoMgr = Rendering::PipelineStateMgr::Get();

			render.SetScissorRectangle(localScissor);

			const Rendering::PipelineState* pPso = psoMgr.GetPipelineState(widgetMgr.GetBaseWidgetPsoId());
			render.BindMaterial(*pPso);

			render.SetConstantBuffer(0, sizeof(wvp), &wvp, 0);
			render.SetConstantBuffer(1, sizeof(m_backgroundColor), &m_backgroundColor, 0);
			render.SetConstantBuffer(2, sizeof(valueShowBorder), &valueShowBorder, 0);
			render.SetConstantBuffer(3, sizeof(m_borderColor), &m_borderColor, 0);
			render.SetConstantBuffer(4, sizeof(rect), &rect, 0);
			render.SetConstantBuffer(5, sizeof(m_borderWidth), &m_borderWidth, 0);

			AlternateColorCBuffer altColor;
			altColor.m_color1 = m_evenRowBackgroundColor;
			altColor.m_color2 = m_oddRowBackgroundColor;
			altColor.m_size = 20;
			render.SetConstantBuffer(6, sizeof(AlternateColorCBuffer), &altColor, 0);

			const Rendering::Mesh* pMesh = Rendering::MeshMgr::Get().GetMesh(widgetMgr.GetQuadMeshId());
			render.RenderMesh(*pMesh);

			altColor.m_size = 0;
			render.SetConstantBuffer(6, sizeof(AlternateColorCBuffer), &altColor, 0);
		}
	}

	void TableView::ComputeBackgroundMatrix(const Core::Float2& windowSize, Core::Mat44f& wvp)
	{
		float width = static_cast<float>(m_virtualSize.x);
		float height = static_cast<float>(m_virtualSize.y);
		Core::Mat44f scale = Core::Mat44f::CreateScaleMatrix(width, height, 0);

		//position : top left corner
		float windowWidth = windowSize.x;
		float windowHeight = windowSize.y;

		//compute the position on the screen.
		//this is in screen space coordinate but the unit is a pixel
		//so the origin is the center of the screen and it goes from [-window size / 2; window size / 2]
		float x = (float)(m_absPos.x + m_absPosOffset.x) + (width * 0.5f) - (windowWidth * 0.5f);
		float y = -(m_absPos.y + m_absPosOffset.y) - (height * 0.5f) + (windowHeight * 0.5f);
		float z = (float)m_absPos.z;
		Core::Mat44f position = Core::Mat44f::CreateTranslationMatrix(x, y, z);

		Core::Mat44f view = Core::Mat44f::CreateLookAt(Core::Vec4f(0, 0, 0, 1), Core::Vec4f(0, 0, 10, 0), Core::Vec4f(0, 1, 0, 1));

		float halfProjWidth = windowWidth * 0.5f;
		float halfProjHeight = windowHeight * 0.5f;
		Core::Mat44f projection = Core::Mat44f::CreateOrthographic(-halfProjWidth, halfProjWidth, -halfProjHeight, halfProjHeight, NEAR_CAMERA_PLANE, FAR_CAMERA_PLANE);

		wvp = scale * position * view * projection;
	}
}
