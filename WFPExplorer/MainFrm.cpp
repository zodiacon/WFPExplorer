// MainFrm.cpp : implementation of the CMainFrame class
//
/////////////////////////////////////////////////////////////////////////////

#include "pch.h"
#include <IconHelper.h>
#include "resource.h"
#include "AboutDlg.h"
#include "SessionsView.h"
#include "FiltersView.h"
#include "ProvidersView.h"
#include "LayersView.h"
#include "SublayersView.h"
#include "CalloutsView.h"
#include "ProviderContextView.h"
#include "MainFrm.h"
#include <ToolbarHelper.h>
#include <DpiHelper.h>
#include "WFPHelper.h"
#include "AppSettings.h"
#include "HierarchyView.h"
#include "LayerMapView.h"
#include "MapFileView.h"
#include "NetEventsView.h"
#include "ProviderDlg.h"
#include "NewFilterDlg.h"
#include "NewSubLayerDlg.h"

const int WINDOW_MENU_POSITION = 4;

BOOL CMainFrame::PreTranslateMessage(MSG* pMsg) {
	if (m_pFindDlg && m_pFindDlg->IsDialogMessageW(pMsg))
		return TRUE;

	if (CFrameWindowImpl<CMainFrame>::PreTranslateMessage(pMsg))
		return TRUE;

	return m_Tabs.PreTranslateMessage(pMsg);
}

BOOL CMainFrame::OnIdle() {
	UIUpdateToolBar();
	UIUpdateStatusBar();
	return FALSE;
}

LRESULT CMainFrame::OnCreate(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	if (!m_Engine.Open()) {
		AtlMessageBox(nullptr, L"Failed to open WFP Engine", IDR_MAINFRAME, MB_ICONERROR);
		return -1;
	}

	CreateSimpleStatusBar();
	m_StatusBar.SubclassWindow(m_hWndStatusBar);
	SetStatusParts();

	CreateSimpleReBar(ATL_SIMPLE_REBAR_NOBORDER_STYLE);
	m_ToolBar = ToolbarHelper::CreateAndInitToolBar(m_hWnd, s_ToolBarButtons, _countof(s_ToolBarButtons));
	AddSimpleReBarBand(m_ToolBar);
	UIAddToolBar(m_ToolBar);

	//m_view.m_bTabCloseButton = false;
	m_hWndClient = m_Tabs.Create(m_hWnd, rcDefault, nullptr,
		WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	// room for the titles of the map tabs ("Map: <layer>", "Callout: <callout>")
	m_Tabs.SetMaxTabTextLength(60);
	SetTabIcons();

	CMessageLoop* pLoop = _Module.GetMessageLoop();
	pLoop->AddMessageFilter(this);
	pLoop->AddIdleHandler(this);

	CMenuHandle menuMain = GetMenu();
	m_Tabs.SetWindowMenu(menuMain.GetSubMenu(WINDOW_MENU_POSITION));

	CreateFonts();

	if (!m_Engine.Open()) {
		AtlMessageBox(nullptr, L"Failed to open WFP Engine", IDR_MAINFRAME, MB_ICONERROR);
	}

	InitMenu(menuMain);
	UIAddMenu(menuMain);
	UISetCheck(ID_VIEW_STATUS_BAR, 1);

	UpdateUI();

	if (AppSettings::Get().DarkMode()) {
		UISetCheck(ID_OPTIONS_DARKMODE, true);
	}

	ApplyFont();

	PostMessage(WM_COMMAND, ID_VIEW_HIERARCHY);

	return 0;
}

ToolBarButtonInfo const CMainFrame::s_ToolBarButtons[18] = {
	{ ID_VIEW_REFRESH, IDI_REFRESH },
	{ 0 },
	{ ID_EDIT_PROPERTIES, IDI_PROPERTIES },
	{ 0 },
	{ ID_VIEW_HIERARCHY, IDI_TREE },
	{ ID_VIEW_SESSIONS, IDI_SESSION },
	{ ID_VIEW_PROVIDERS, IDI_PROVIDER },
	{ ID_VIEW_FILTERS, IDI_FILTER },
	{ ID_VIEW_LAYERS, IDI_LAYERS },
	{ ID_VIEW_NETWORKEVENTS, IDI_EVENT },
	{ ID_VIEW_SUBLAYERS, IDI_SUBLAYER },
	{ ID_VIEW_CALLOUTS, IDI_CALLOUT },
	{ ID_VIEW_PROVIDERCONTEXTS, IDI_CONTEXT },
	{ 0 },
	{ ID_EDIT_FIND, IDI_FIND },
	{ ID_EDIT_FINDNEXT, IDI_FIND_NEXT },
	{ 0},
	{ ID_OPTIONS_ALWAYSONTOP, IDI_PIN },
};

// the status bar's parts: their right edges at 96 DPI, scaled to the window's
void CMainFrame::SetStatusParts() {
	int parts[] = { 120, 240, 360, 480, 600, 720, 840 };
	UINT dpi = DpiHelper::GetDpi(m_hWnd);
	for (auto& part : parts)
		part = DpiHelper::Scale(part, dpi);
	m_StatusBar.SetParts(_countof(parts), parts);
	m_StatusBar.RedrawWindow();
}

// the tabs' icons (the indices AddPage gets) in the small icon size for the window's DPI
void CMainFrame::SetTabIcons() {
	static UINT const icons[] = {
		IDI_SESSION, IDI_FILTER, IDI_PROVIDER, IDI_LAYERS, IDI_SUBLAYER, IDI_CALLOUT,
		IDI_CONTEXT, IDI_TREE, IDI_EVENT,
	};
	// the tab view destroys the image list it has when it's destroyed, but not one it gives back
	if (auto old = m_Tabs.SetImageList(WFPHelper::CreateIconList(m_hWnd, icons)))
		ImageList_Destroy(old);
}

//
// the fonts the frame makes, for the window's DPI: the control font (the views' font, unless the user picked one)
// and the monospaced font of the numeric columns
//
void CMainFrame::CreateFonts() {
	UINT dpi = DpiHelper::GetDpi(m_hWnd);
	if (m_DefaultFont)
		m_DefaultFont.DeleteObject();
	m_DefaultFont.Attach(DpiHelper::CreateControlFont(dpi));

	LOGFONT lf;
	m_DefaultFont.GetLogFont(lf);
	wcscpy_s(lf.lfFaceName, L"Consolas");
	if (m_MonoFont)
		m_MonoFont.DeleteObject();
	m_MonoFont.CreateFontIndirect(&lf);
}

//
// the tool bar's images in the size for its DPI, and its band sized to fit its buttons (as AddSimpleReBarBand does)
//
void CMainFrame::UpdateToolBar() {
	ToolbarHelper::UpdateToolBarImages(m_ToolBar, s_ToolBarButtons, _countof(s_ToolBarButtons));
	int count = m_ToolBar.GetButtonCount();
	if (count == 0)
		return;

	CRect last, first;
	m_ToolBar.GetItemRect(count - 1, &last);
	m_ToolBar.GetItemRect(0, &first);
	CReBarCtrl rebar(m_hWndToolBar);
	int band = rebar.IdToIndex(0);
	if (band < 0)
		band = 0;
	REBARBANDINFO rbbi{ sizeof(rbbi) };
	rbbi.fMask = RBBIM_CHILDSIZE | RBBIM_SIZE | RBBIM_IDEALSIZE;
	rbbi.cxMinChild = first.right;
	rbbi.cyMinChild = last.Height();
	rbbi.cx = rbbi.cxIdeal = last.right;
	rebar.SetBandInfo(band, &rbbi);
	UpdateLayout();
}

//
// the window moved to a monitor with another DPI (or its monitor's DPI changed). The tab view's tabs get their icons
// now, before the tab control lays itself out for the DPI (its WM_DPICHANGED_AFTERPARENT comes after this);
// the window takes the rectangle Windows suggests. The views and their controls get WM_DPICHANGED_AFTERPARENT
// after this returns: the fonts are set on them after that (see OnAfterDpiChanged), so that a control scaling
// its font for the DPI doesn't scale a font that's already for it
//
LRESULT CMainFrame::OnDpiChanged(UINT, WPARAM, LPARAM lp, BOOL&) {
	SetTabIcons();
	SetStatusParts();
	InitMenu(GetMenu());
	DrawMenuBar();

	auto rc = reinterpret_cast<RECT const*>(lp);
	SetWindowPos(nullptr, rc, SWP_NOZORDER | SWP_NOACTIVATE);

	PostMessage(WM_AFTER_DPICHANGED);
	return 0;
}

LRESULT CMainFrame::OnAfterDpiChanged(UINT, WPARAM, LPARAM, BOOL&) {
	UpdateToolBar();
	CreateFonts();
	ApplyFont();
	return 0;
}

void CMainFrame::SetStatusText(int index, PCWSTR text) {
	m_StatusBar.SetText(index, text, 0);
}

CUpdateUIBase& CMainFrame::UI() {
	return *this;
}

HFONT CMainFrame::GetMonoFont() const {
	return m_MonoFont.m_hFont;
}

bool CMainFrame::TrackPopupMenu(HMENU hMenu, DWORD flags, int x, int y, HWND hWnd) {
	InitMenu(hMenu);
	return ::TrackPopupMenu(hMenu, flags, x, y, 0, hWnd ? hWnd : m_hWnd, nullptr);
}

CFindReplaceDialog* CMainFrame::GetFindDialog() const {
	return m_pFindDlg;
}

void CMainFrame::InitMenu(HMENU hMenu) {
	MenuItemData commands[] {
		{ ID_EDIT_COPY, IDI_COPY },
		{ ID_EDIT_CUT, IDI_CUT },
		{ ID_EDIT_PASTE, IDI_PASTE },
		{ ID_VIEW_SESSIONS, IDI_SESSION },
		{ ID_VIEW_FILTERS, IDI_FILTER },
		{ ID_VIEW_CALLOUTS, IDI_CALLOUT },
		{ ID_VIEW_REFRESH, IDI_REFRESH },
		{ ID_VIEW_PROVIDERS, IDI_PROVIDER },
		{ ID_VIEW_LAYERS, IDI_LAYERS },
		{ ID_VIEW_SUBLAYERS, IDI_SUBLAYER },
		{ ID_EDIT_DELETE, IDI_DELETE },
		{ ID_VIEW_PROVIDERCONTEXTS, IDI_CONTEXT },
		{ ID_EDIT_PROPERTIES, IDI_PROPERTIES },
		{ ID_VIEW_HIERARCHY, IDI_TREE },
		{ ID_VIEW_LAYERMAP, IDI_LAYERS },
		{ ID_VIEW_CALLOUTMAP, IDI_CALLOUT },
		{ ID_VIEW_NETWORKEVENTS, IDI_EVENT },
		{ ID_FILE_OPEN, IDI_OPEN },
		{ ID_FILE_SAVE, IDI_SAVE },
		{ ID_EDIT_FIND, IDI_FIND },
		{ ID_EDIT_FINDNEXT, IDI_FIND_NEXT },
		{ ID_NEW_FILTER, IDI_FILTER },
		{ ID_NEW_PROVIDER, IDI_PROVIDER },
		{ ID_NEW_SUBLAYER, IDI_SUBLAYER },
	};
	// the icons in the small icon size for the window's DPI
	WTLHelper::InitMenu(hMenu, commands, _countof(commands), DpiHelper::SmallIconSize(m_hWnd));
}

void CMainFrame::UpdateUI() {
	bool anyPage = m_Tabs.GetPageCount() > 0;
	UIEnable(ID_FILE_SAVE, anyPage);
	UIEnable(ID_EDIT_COPY, false);
	UIEnable(ID_EDIT_CUT, false);
	UIEnable(ID_EDIT_PASTE, false);
	UIEnable(ID_EDIT_DELETE, false);
	UIEnable(ID_VIEW_REFRESH, anyPage);
	UIEnable(ID_EDIT_PROPERTIES, false);
	UIEnable(ID_EDIT_FIND, anyPage);
}

void CMainFrame::SetAlwaysOnTop(bool onTop) {
	SetWindowPos(onTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	UISetCheck(ID_OPTIONS_ALWAYSONTOP, onTop);
}

LRESULT CMainFrame::OnDestroy(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& bHandled) {
	// with the DPI it's for (MainWindowPlacementDpi)
	AppSettings::Get().SaveWindowPosition(m_hWnd, L"MainWindowPlacement");
	auto pLoop = _Module.GetMessageLoop();
	pLoop->RemoveMessageFilter(this);
	pLoop->RemoveIdleHandler(this);

	bHandled = FALSE;
	return 1;
}

LRESULT CMainFrame::OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL& bHandled) {
	return 1;
}

LRESULT CMainFrame::OnShowWindow(UINT, WPARAM, LPARAM, BOOL&) {
	static bool shown = false;
	if (!shown) {
		shown = true;
		// on its monitor, in the size it was saved with, scaled if that monitor's DPI is different now
		auto& settings = AppSettings::Get();
		if (settings.MainWindowPlacement().showCmd)
			settings.LoadWindowPosition(m_hWnd, L"MainWindowPlacement");
		SetAlwaysOnTop(AppSettings::Get().AlwaysOnTop());
	}
	return 0;
}

LRESULT CMainFrame::OnFileExit(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	PostMessage(WM_CLOSE);
	return 0;
}

LRESULT CMainFrame::OnViewSessions(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	auto view = new CSessionsView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Sessions", 0, view);

	return 0;
}

LRESULT CMainFrame::OnViewFilters(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	auto view = new CFiltersView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Filters", 1, view);
	view->Refresh();

	return 0;
}

LRESULT CMainFrame::OnViewProviders(WORD, WORD, HWND, BOOL&) {
	auto view = new CProvidersView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Providers", 2, view);

	return 0;
}

LRESULT CMainFrame::OnViewProviderContexts(WORD, WORD, HWND, BOOL&) {
	auto view = new CProviderContextView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Provider Contexts", 6, view);

	return 0;
}

LRESULT CMainFrame::OnViewLayers(WORD, WORD, HWND, BOOL&) {
	auto view = new CLayersView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Layers", 3, view);

	return 0;
}

LRESULT CMainFrame::OnViewNetEvents(WORD, WORD, HWND, BOOL&) {
	auto view = new CNetEventsView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Net Events", 8, view);

	return 0;
}

LRESULT CMainFrame::OnViewLayerMap(WORD, WORD, HWND, BOOL&) {
	ShowLayerMap(GUID_NULL);
	return 0;
}

//
// a map saved by a map view (File > Save, as a WFP Map), in a tab of its own
//
LRESULT CMainFrame::OnFileOpen(WORD, WORD, HWND, BOOL&) {
	CSimpleFileDialog dlg(TRUE, L"wfpmap", nullptr, OFN_EXPLORER | OFN_ENABLESIZING | OFN_FILEMUSTEXIST,
		L"WFP Map (*.wfpmap)\0*.wfpmap\0All Files\0*.*\0", m_hWnd);
	WTLHelper::SuspendHook();
	auto ok = IDOK == dlg.DoModal();
	WTLHelper::ResumeHook();
	if (!ok)
		return 0;

	auto view = new CMapFileView(this);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	if (!view->Load(dlg.m_szFileName)) {
		view->DestroyWindow();		// the view deletes itself
		AtlMessageBox(m_hWnd, L"The file isn't a map saved by WFP Explorer, or it can't be read.", IDR_MAINFRAME, MB_ICONERROR);
		return 0;
	}
	m_Tabs.AddPage(view->m_hWnd, view->GetTitle(), 3, view);
	return 0;
}

LRESULT CMainFrame::OnViewCalloutMap(WORD, WORD, HWND, BOOL&) {
	ShowCalloutMap(GUID_NULL);
	return 0;
}

void CMainFrame::ShowLayerMap(GUID const& layer, GUID const& callout) {
	auto view = new CLayerMapView(this, m_Engine, CLayerMapView::MapKind::Layer);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	if (layer != GUID_NULL)
		view->Select(layer);
	// the view picks its layer while it's created, before it has a tab to name
	m_Tabs.AddPage(view->m_hWnd, view->GetTitle(), 3, view);
	// once the tab shows the view at its size
	if (callout != GUID_NULL)
		view->FocusCallout(callout);
}

void CMainFrame::ShowCalloutMap(GUID const& callout) {
	auto view = new CLayerMapView(this, m_Engine, CLayerMapView::MapKind::Callout);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	if (callout != GUID_NULL)
		view->Select(callout);
	m_Tabs.AddPage(view->m_hWnd, view->GetTitle(), 5, view);
}

void CMainFrame::SetViewTitle(HWND hView, PCWSTR title) {
	if (int page = m_Tabs.PageIndexFromHwnd(hView); page >= 0)
		m_Tabs.SetPageTitle(page, title);
}

LRESULT CMainFrame::OnViewHierarchy(WORD, WORD, HWND, BOOL&) {
	auto view = new CHierarchyView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Hierarchy", 7, view);

	return 0;
}

LRESULT CMainFrame::OnViewSublayers(WORD, WORD, HWND, BOOL&) {
	auto view = new CSublayersView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Sublayers", 4, view);

	return 0;
}

LRESULT CMainFrame::OnViewCallouts(WORD, WORD, HWND, BOOL&) {
	auto view = new CCalloutsView(this, m_Engine);
	view->Create(m_Tabs, rcDefault, nullptr, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0);
	m_Tabs.AddPage(view->m_hWnd, L"Callouts", 5, view);
	view->Refresh();

	return 0;
}

LRESULT CMainFrame::OnViewStatusBar(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	auto bVisible = !::IsWindowVisible(m_hWndStatusBar);
	::ShowWindow(m_hWndStatusBar, bVisible ? SW_SHOWNOACTIVATE : SW_HIDE);
	UISetCheck(ID_VIEW_STATUS_BAR, bVisible);
	UpdateLayout();
	return 0;
}

LRESULT CMainFrame::OnAppAbout(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	CAboutDlg dlg;
	dlg.DoModal();
	return 0;
}

LRESULT CMainFrame::OnWindowClose(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	int nActivePage = m_Tabs.GetActivePage();
	if (nActivePage != -1)
		m_Tabs.RemovePage(nActivePage);
	else
		::MessageBeep((UINT)-1);

	return 0;
}

LRESULT CMainFrame::OnWindowCloseAll(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	m_Tabs.RemoveAllPages();

	return 0;
}

LRESULT CMainFrame::OnWindowActivate(WORD /*wNotifyCode*/, WORD wID, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	int nPage = wID - ID_WINDOW_TABFIRST;
	m_Tabs.SetActivePage(nPage);

	return 0;
}

LRESULT CMainFrame::OnPageActivated(int, LPNMHDR, BOOL&) {
	int page = m_Tabs.GetActivePage();
	bool handled = false;
	// the map options show (and change) the defaults of new maps; a map view shows its own on its activation below
	UpdateMapOptions();
	if (page >= 0) {
		handled = ::SendMessage(m_Tabs.GetPageHWND(page), WM_ACTIVATE, 1, 0);
	}
	if (!handled) {
		UpdateUI();
	}
	ApplyFont();
	return 0;
}

void CMainFrame::UpdateMapOptions() {
	auto& settings = AppSettings::Get();
	UIEnable(ID_MAP_HIDEFIREWALL, true);
	UIEnable(ID_MAP_COLORBYPROVIDER, true);
	UISetCheck(ID_MAP_HIDEFIREWALL, settings.MapHideFirewall());
	UISetCheck(ID_MAP_COLORBYPROVIDER, settings.MapColorByProvider());
}

//
// an active map handles these itself (the command goes to the active tab first); otherwise they change the defaults of new maps
//
LRESULT CMainFrame::OnMapOption(WORD, WORD id, HWND, BOOL&) {
	auto& settings = AppSettings::Get();
	if (id == ID_MAP_HIDEFIREWALL)
		settings.MapHideFirewall(!settings.MapHideFirewall());
	else
		settings.MapColorByProvider(!settings.MapColorByProvider());
	UpdateMapOptions();
	return 0;
}

LRESULT CMainFrame::OnAlwaysOnTop(WORD, WORD, HWND, BOOL&) {
	auto& settings = AppSettings::Get();
	settings.AlwaysOnTop(!settings.AlwaysOnTop());
	SetAlwaysOnTop(settings.AlwaysOnTop());
	return 0;
}

LRESULT CMainFrame::OnEditFind(WORD, WORD, HWND, BOOL&) {
	ATLASSERT(m_Tabs.GetPageCount() > 0);

	if (m_pFindDlg == nullptr) {
		m_pFindDlg = new CFindReplaceDialog;
		m_pFindDlg->Create(TRUE, m_SearchText, nullptr, FR_DOWN | FR_HIDEWHOLEWORD, m_hWnd);
		m_pFindDlg->ShowWindow(SW_SHOW);
	}

	return 0;
}

LRESULT CMainFrame::OnFind(UINT msg, WPARAM wp, LPARAM lp, BOOL&) {
	if (m_pFindDlg->IsTerminating()) {
		m_pFindDlg = nullptr;
		return 0;
	}
	m_pFindDlg->SetFocus();

	if (auto page = m_Tabs.GetActivePage(); page >= 0) {
		m_SearchText = m_pFindDlg->GetFindString();
		::SendMessage(m_Tabs.GetPageHWND(page), msg, wp, lp);
	}
	return 0;
}

LRESULT CMainFrame::OnToggleDarkMode(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	auto& settings = AppSettings::Get();
	settings.DarkMode(!settings.DarkMode());

	::EnumThreadWindows(::GetCurrentThreadId(), [](auto hWnd, auto) {
		::PostMessage(hWnd, WM_UPDATE_DARKMODE, 0, 0);
		return TRUE;
		}, 0);

	return 0;
}

LRESULT CMainFrame::OnUpdateDarkMode(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	auto& settings = AppSettings::Get();

	WTLHelper::SwitchToMode(settings.DarkMode() ? DarkModeKind::Dark : DarkModeKind::Light, m_hWnd);
	UISetCheck(ID_OPTIONS_DARKMODE, settings.DarkMode());
	InitMenu(GetMenu());
	DrawMenuBar();

	return 0;
}

LRESULT CMainFrame::OnOptionsFont(WORD, WORD, HWND, BOOL&) {
	auto& settings = AppSettings::Get();
	// the font dialog's sizes are for the screen DC's DPI (the system DPI), the saved font's for FontDpi,
	// the default font's for the window's DPI
	int dialogDpi = FontDialogDpi();
	auto lf = settings.Font();
	if (lf.lfFaceName[0] == 0) {
		((CFontHandle)(HFONT)m_DefaultFont).GetLogFont(lf);
		lf.lfHeight = DpiHelper::Scale(lf.lfHeight, dialogDpi, DpiHelper::GetDpi(m_hWnd));
	}
	else {
		lf.lfHeight = DpiHelper::Scale(lf.lfHeight, dialogDpi, settings.FontDpi());
	}
	lf.lfWidth = 0;

	CFontDialog dlg(&lf, CF_EFFECTS | CF_SCREENFONTS, nullptr, m_hWnd);
	auto ok = WTLHelper::InvokeFontDialog(dlg);
	if (ok) {
		settings.Font(dlg.m_lf);
		settings.FontDpi(dialogDpi);
		ApplyFont();
	}

	return 0;
}

int CMainFrame::FontDialogDpi() {
	CClientDC dc(nullptr);
	return dc.GetDeviceCaps(LOGPIXELSY);
}

void CMainFrame::ApplyFont() {
	auto& settings = AppSettings::Get();
	auto lf = settings.Font();
	HFONT hFont;
	if (lf.lfFaceName[0] == 0) {
		// no custom font chosen (or explicitly reset): fall back to the natural
		// default control font
		hFont = m_DefaultFont;
	}
	else {
		// the user's font in the size for the window's DPI
		UINT dpi = DpiHelper::GetDpi(m_hWnd);
		lf.lfHeight = DpiHelper::Scale(lf.lfHeight, dpi, settings.FontDpi());
		lf.lfWidth = DpiHelper::Scale(lf.lfWidth, dpi, settings.FontDpi());
		if (m_Font.m_hFont)
			m_Font.DeleteObject();
		m_Font.CreateFontIndirect(&lf);
		hFont = m_Font;
	}

	// Apply to each open tab's content only, never to m_Tabs itself: the tab
	// control manages its own strip font internally (CNativeCustomTabView owns
	// and later deletes it), so feeding it a foreign HFONT via WM_SETFONT would
	// leave it holding a handle it doesn't own and later tries to delete.
	for (int i = 0; i < m_Tabs.GetPageCount(); i++) {
		auto hWndPage = m_Tabs.GetPageHWND(i);
		::SendMessage(hWndPage, WM_SETFONT, (WPARAM)hFont, TRUE);
		::EnumChildWindows(hWndPage, [](HWND hWnd, LPARAM font) -> BOOL {
			::SendMessage(hWnd, WM_SETFONT, (WPARAM)font, TRUE);
			return TRUE;
			}, (LPARAM)hFont);
	}
}

LRESULT CMainFrame::OnResetFont(WORD, WORD, HWND, BOOL&) {
	AppSettings::Get().Font(LOGFONT{});
	ApplyFont();
	return 0;
}

LRESULT CMainFrame::OnNewProvider(WORD, WORD, HWND, BOOL&) {
	FWPM_PROVIDER provider{};
	CProviderDlg dlg(&provider);
	if (dlg.DoModal() == IDOK) {
		//
		// attempt to add a new provider
		//
		WFPEngine engine;
		bool ok = false;
		if (engine.Open()) {
			ok = engine.AddProvider(&provider);
		}
		AtlMessageBox(m_hWnd, ok ? L"Provider added successfully." : L"Failed to add provider.",
			IDS_TITLE, ok ? MB_ICONINFORMATION : MB_ICONERROR);
	}

	return 0;
}

LRESULT CMainFrame::OnNewFilter(WORD, WORD, HWND, BOOL&) {
	FWPM_FILTER filter{};
	CNewFilterDlg dlg(&filter);
	if (dlg.DoModal() == IDOK) {
		WFPEngine engine;
		auto ok = engine.Open();
		UINT64 id = 0;
		if (ok) {
			id = engine.AddFilter(&filter);
		}
		AtlMessageBox(m_hWnd, ok && id ? std::format(L"Filter with ID {} added successfully.", id).c_str() : L"Failed to add filter.",
			IDS_TITLE, ok ? MB_ICONINFORMATION : MB_ICONERROR);

	}
	return 0;
}

LRESULT CMainFrame::OnNewSubLayer(WORD, WORD, HWND, BOOL&) {
	FWPM_SUBLAYER sl{};
	CNewSubLayerDlg dlg(&sl);
	if (IDOK == dlg.DoModal()) {
		WFPEngine engine;
		auto ok = engine.Open();
		if (ok) {
			ok = engine.AddSubLayer(&sl);
		}
		AtlMessageBox(m_hWnd, ok ? L"Sublayer added successfully." : L"Failed to add sublayer.",
			IDS_TITLE, ok ? MB_ICONINFORMATION : MB_ICONERROR);
	}
	return 0;
}
