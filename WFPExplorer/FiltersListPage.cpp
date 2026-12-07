#include "pch.h"
#include <IconHelper.h>
#include "FiltersListPage.h"
#include <WFPEngine.h>
#include "StringHelper.h"
#include "WFPHelper.h"
#include <SortHelper.h>

CFiltersListPage::CFiltersListPage(WFPEngine& engine, FWPM_LAYER* layer) : m_Engine(engine), m_Layer(layer) {
}

CString CFiltersListPage::GetColumnText(HWND, int row, int col) const {
	auto& f = m_Filters[row];
	switch (col) {
		case 0: return std::to_wstring(f.Index).c_str();
		case 1: return f.Data->displayData.name;
		case 2: return std::to_wstring(f.Data->numFilterConditions).c_str();
		case 3: return StringHelper::WFPValueToString(f.Data->effectiveWeight, true);
		case 4: return StringHelper::WFPFilterActionTypeToString(f.Data->action.type);
		case 5: return StringHelper::WFPActionRightToString(StringHelper::WFPFilterActionRight(*f.Data));
	}
	return CString();
}

void CFiltersListPage::DoSort(SortInfo const* si) {
	auto sort = [&](auto& f1, auto& f2) {
		switch (si->SortColumn) {
			case 0: return SortHelper::Sort(f1.Index, f2.Index, si->SortAscending);
			case 1: return SortHelper::Sort(f1.Data->displayData.name, f2.Data->displayData.name, si->SortAscending);
			case 2: return SortHelper::Sort(f1.Data->numFilterConditions, f2.Data->numFilterConditions, si->SortAscending);
			case 3: return WFPHelper::Sort(f1.Data->effectiveWeight, f2.Data->effectiveWeight, si->SortAscending);
			case 4: return SortHelper::Sort(StringHelper::WFPFilterActionTypeToString(f1.Data->action.type), StringHelper::WFPFilterActionTypeToString(f2.Data->action.type), si->SortAscending);
			case 5: return SortHelper::Sort(StringHelper::WFPFilterActionRight(*f1.Data), StringHelper::WFPFilterActionRight(*f2.Data), si->SortAscending);
		}
		return false;
		};

	std::ranges::sort(m_Filters, sort);
}

void CFiltersListPage::SetListIcons() {
	static UINT const icons[] = { IDI_FILTER, IDI_FILTER_PERMIT, IDI_FILTER_BLOCK, IDI_FILTER_REFRESH, IDI_CALLOUT };
	WFPHelper::SetListViewIcons(m_List, icons);
}

int CFiltersListPage::GetRowImage(HWND, int row, int) const {
	switch (m_Filters[row].Data->action.type) {
		case FWP_ACTION_BLOCK: return 2;
		case FWP_ACTION_PERMIT: return 1;
		case FWP_ACTION_CONTINUE: return 3;
	}
	return 4;
}

void CFiltersListPage::CreateFilterList() {
	if (!m_FilterListCreated) {
		m_FilterListCreated = true;
		WFPFilterEnumerator enumerator(m_Engine.Handle());
		DWORD count = 0;
		DWORD maxCount = 8000;
		do {
			m_Filters.Append(enumerator.NextFiltered<FilterInfo>([&](auto& filter) { return filter->layerKey == m_Layer->layerKey; }, maxCount));
			count += maxCount;
		} while (m_Filters.size() == count);
	}
}

LRESULT CFiltersListPage::OnInitDialog(UINT, WPARAM, LPARAM, BOOL&) {
	InitDynamicLayoutDpi(false);
	m_List.Attach(GetDlgItem(IDC_LIST));
	m_List.SetExtendedListViewStyle(LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT);

	CreateFilterList();

	SetListIcons();

	auto cm = GetColumnManager(m_List);
	cm->AddColumn(L"", 0, 0);
	cm->AddColumn(L"#", LVCFMT_RIGHT, 50);
	cm->AddColumn(L"Name", 0, 240);
	cm->AddColumn(L"Conditions", LVCFMT_RIGHT, 60);
	cm->AddColumn(L"Weight", LVCFMT_RIGHT, 130);
	cm->AddColumn(L"Action", 0, 110);
	cm->AddColumn(L"Hard/Soft", 0, 70);
	cm->DeleteColumn(0);

	int i = 1;
	for (auto& f : m_Filters)
		f.Index = i++;

	m_List.SetItemCount((int)m_Filters.size());
	return 0;
}
