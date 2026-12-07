#include "pch.h"
#include <IconHelper.h>
#include "CalloutsView.h"
#include "StringHelper.h"
#include <SortHelper.h>
#include "resource.h"
#include <ranges>
#include <ClipboardHelper.h>
#include "WFPHelper.h"
#include <ThemeHelper.h>

CCalloutsView::CCalloutsView(IMainFrame* frame, WFPEngine& engine) : CGenericListViewBase(frame), m_Engine(engine) {
}

CString const& CCalloutsView::GetCalloutLayer(CalloutInfo& info) const {
	if (info.Layer.IsEmpty()) {
		auto layer = m_Engine.GetLayerByKey(info.Data->applicableLayer);
		if (layer && layer->displayData.name) {
			info.Layer = layer->displayData.name;
		}
		else {
			info.Layer = StringHelper::GuidToString(info.Data->applicableLayer);
		}
	}
	return info.Layer;
}

LRESULT CCalloutsView::OnCreate(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	m_hWndClient = m_List.Create(m_hWnd, rcDefault, nullptr,
		WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | LVS_OWNERDATA | LVS_REPORT | LVS_SHOWSELALWAYS);
	m_List.SetExtendedListViewStyle(LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP);

	auto cm = GetColumnManager(m_List);
	cm->AddColumn(L"Name", 0, 250, ColumnType::Name);
	cm->AddColumn(L"ID", LVCFMT_RIGHT, 90, ColumnType::Id, ColumnFlags::Visible | ColumnFlags::Numeric);
	cm->AddColumn(L"Key", 0, 300, ColumnType::Key, ColumnFlags::Visible | ColumnFlags::Numeric);
	cm->AddColumn(L"Flags", 0, 120, ColumnType::Flags);
	cm->AddColumn(L"Provider", 0, 250, ColumnType::Provider);
	cm->AddColumn(L"Applicable Layer", 0, 250, ColumnType::Layer);
	cm->AddColumn(L"Driver", 0, 110, ColumnType::Driver);
	cm->AddColumn(L"Driver File", 0, 280, ColumnType::DriverFile);
	cm->AddColumn(L"Driver Company", 0, 160, ColumnType::DriverCompany);
	cm->AddColumn(L"Provider Data", LVCFMT_RIGHT, 90, ColumnType::ProviderData);
	cm->AddColumn(L"Description", 0, 300, ColumnType::Desc);

	SetListIcons({ IDI_CALLOUT });

	return 0;
}

LRESULT CCalloutsView::OnRefresh(WORD, WORD, HWND, BOOL&) {
	Refresh();
	return 0;
}

void CCalloutsView::SetLayer(GUID const& layer) {
	m_LayerKey = layer;
}

void CCalloutsView::Refresh() {
	WFPCalloutEnumerator cenum(m_Engine.Handle());
	if (m_LayerKey != GUID_NULL) {
		m_Callouts = cenum.NextFiltered<CalloutInfo>([&](auto c) { return c->applicableLayer == m_LayerKey; }, 2048);
	}
	else {
		m_Callouts = cenum.Next<CalloutInfo>(2048);
	}
	auto drivers = CalloutDrivers::Query();
	for (auto& info : m_Callouts)
		if (auto it = drivers.find(info.Data->calloutId); it != drivers.end())
			info.Driver = it->second;
	Sort(m_List);
	m_List.SetItemCountEx((int)m_Callouts.size(), LVSICF_NOSCROLL);
	Frame()->SetStatusText(5, std::format(L"{} Callouts", m_Callouts.size()).c_str());
}

CString CCalloutsView::GetColumnText(HWND, int row, int col) {
	auto& info = m_Callouts[row];
	switch (GetColumnManager(m_List)->GetColumnTag<ColumnType>(col)) {
		case ColumnType::Key: return StringHelper::GuidToString(info.Data->calloutKey);
		case ColumnType::Layer: return GetCalloutLayer(info);
		case ColumnType::Provider: return GetCalloutProvider(info);

		case ColumnType::Name: return GetCalloutName(info);
		case ColumnType::Desc: return GetCalloutDesc(info);
		case ColumnType::ProviderData:
			return info.Data->providerData.size == 0 ? L"" : std::format(L"{} Bytes", info.Data->providerData.size).c_str();

		case ColumnType::Flags:
			if (info.Data->flags == 0)
				return L"0";
			return std::format(L"0x{:X} ({})", info.Data->flags,
				(PCWSTR)StringHelper::WFPCalloutFlagsToString(info.Data->flags)).c_str();

		case ColumnType::Id: return std::to_wstring(info.Data->calloutId).c_str();
		case ColumnType::Driver: return info.Driver ? info.Driver->ServiceName : CString();
		case ColumnType::DriverFile: return info.Driver ? info.Driver->ImagePath : CString();
		case ColumnType::DriverCompany: return info.Driver ? info.Driver->Company : CString();
	}
	return CString();
}

void CCalloutsView::DoSort(SortInfo const* si) {
	auto col = GetColumnManager(m_List)->GetColumnTag<ColumnType>(si->SortColumn);
	auto asc = si->SortAscending;

	auto DriverText = [](CalloutInfo const& info, CString CalloutDriver::* field) {
		return info.Driver ? info.Driver->*field : CString();
	};
	auto compare = [&](auto& c1, auto& c2) {
		auto d1 = c1.Data, d2 = c2.Data;
		switch (col) {
			case ColumnType::Key: return SortHelper::Sort(StringHelper::GuidToString(d1->calloutKey), StringHelper::GuidToString(d2->calloutKey), asc);
			case ColumnType::Layer: return SortHelper::Sort(GetCalloutLayer(c1), GetCalloutLayer(c2), asc);
			case ColumnType::Name: return SortHelper::Sort(GetCalloutName(c1), GetCalloutName(c2), asc);
			case ColumnType::Desc: return SortHelper::Sort(GetCalloutDesc(c1), GetCalloutDesc(c2), asc);
			case ColumnType::Flags: return SortHelper::Sort(d1->flags, d2->flags, asc);
			case ColumnType::Provider: return SortHelper::Sort(GetCalloutProvider(c1), GetCalloutProvider(c2), asc);
			case ColumnType::Id: return SortHelper::Sort(d1->calloutId, d2->calloutId, asc);
			case ColumnType::ProviderData: return SortHelper::Sort(d1->providerData.size, d2->providerData.size, asc);
			case ColumnType::Driver: return SortHelper::Sort(DriverText(c1, &CalloutDriver::ServiceName), DriverText(c2, &CalloutDriver::ServiceName), asc);
			case ColumnType::DriverFile: return SortHelper::Sort(DriverText(c1, &CalloutDriver::ImagePath), DriverText(c2, &CalloutDriver::ImagePath), asc);
			case ColumnType::DriverCompany: return SortHelper::Sort(DriverText(c1, &CalloutDriver::Company), DriverText(c2, &CalloutDriver::Company), asc);
		}
		return false;
	};
	std::ranges::sort(m_Callouts, compare);
}

int CCalloutsView::GetSaveColumnRange(HWND, int&) const {
	return 1;
}

int CCalloutsView::GetRowImage(HWND, int row, int col) const {
	return 0;
}

LRESULT CCalloutsView::OnCopy(WORD, WORD, HWND, BOOL&) {
	auto text = ListViewHelper::GetSelectedRowsAsString(m_List, L",");
	ClipboardHelper::CopyText(m_hWnd, text);

	return 0;
}

LRESULT CCalloutsView::OnDelete(WORD, WORD, HWND, BOOL&) {
	auto selected = m_List.GetSelectedCount();
	ATLASSERT(selected == 1);
	auto& co = m_Callouts[m_List.GetNextItem(-1, LVNI_SELECTED)];
	if (!m_Engine.DeleteCallout(co.Data->calloutKey))
		AtlMessageBox(m_hWnd, L"Failed to delete callout", IDS_TITLE, MB_ICONERROR);
	else
		Refresh();
	return 0;
}

LRESULT CCalloutsView::OnProperties(WORD, WORD, HWND, BOOL&) {
	auto selected = m_List.GetSelectedCount();
	ATLASSERT(selected == 1);
	auto& co = m_Callouts[m_List.GetNextItem(-1, LVNI_SELECTED)];
	WFPHelper::ShowCalloutProperties(m_Engine, co.Data);

	return 0;
}

LRESULT CCalloutsView::OnActivate(UINT, WPARAM active, LPARAM, BOOL&) const {
	if (active)
		UpdateUI();
	return 0;
}

void CCalloutsView::OnStateChanged(HWND, int from, int to, UINT oldState, UINT newState) const {
	if ((newState & LVIS_SELECTED) || (oldState & LVIS_SELECTED))
		UpdateUI();
}

void CCalloutsView::UpdateUI() const {
	auto& ui = Frame()->UI();
	auto selected = m_List.GetSelectedCount();
	ui.UIEnable(ID_EDIT_COPY, selected > 0);
	ui.UIEnable(ID_EDIT_DELETE, selected == 1);
	ui.UIEnable(ID_EDIT_PROPERTIES, selected == 1);
}

bool CCalloutsView::OnDoubleClickList(HWND, int row, int col, POINT const& pt) {
	LRESULT result;
	return ProcessWindowMessage(m_hWnd, WM_COMMAND, ID_EDIT_PROPERTIES, 0, result, 1);
}

CString CCalloutsView::GetDefaultSaveFile() const {
	return L"callouts.csv";
}

CString const& CCalloutsView::GetCalloutProvider(CalloutInfo& info) const {
	if (info.Provider.IsEmpty() && info.Data->providerKey) {
		auto sl = m_Engine.GetProviderByKey(*info.Data->providerKey);
		if (sl)
			info.Provider = StringHelper::ParseMUIString(sl->displayData.name);
		else
			info.Provider = StringHelper::GuidToString(*info.Data->providerKey);
	}
	return info.Provider;
}

CString const& CCalloutsView::GetCalloutName(CalloutInfo& info) const {
	if (info.Name.IsEmpty())
		info.Name = StringHelper::ParseMUIString(info.Data->displayData.name);
	return info.Name;
}

CString const& CCalloutsView::GetCalloutDesc(CalloutInfo& info) const {
	if (info.Desc.IsEmpty())
		info.Desc = StringHelper::ParseMUIString(info.Data->displayData.description);
	return info.Desc;
}

bool CCalloutsView::OnRightClickList(HWND, int row, int col, POINT const& pt) const {
	if (row < 0)
		return false;

	CMenu menu;
	menu.LoadMenu(IDR_CONTEXT);

	return Frame()->TrackPopupMenu(menu.GetSubMenu(4), 0, pt.x, pt.y);	// "callout"
}

LRESULT CCalloutsView::OnShowMap(WORD, WORD id, HWND, BOOL&) {
	int selected = m_List.GetNextItem(-1, LVNI_SELECTED);
	if (selected < 0)
		return 0;
	auto callout = m_Callouts[selected].Data;
	if (id == ID_CALLOUT_SHOWLAYERMAP)
		Frame()->ShowLayerMap(callout->applicableLayer, callout->calloutKey);
	else
		Frame()->ShowCalloutMap(callout->calloutKey);
	return 0;
}

