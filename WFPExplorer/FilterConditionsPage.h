#pragma once

#include <DialogHelper.h>
#include "resource.h"
#include "DynamicLayoutDpi.h"
#include "StringHelper.h"
#include <VirtualListView.h>

class WFPEngine;
struct WFPFilterInfo;
struct WFPFilterCondition;

class CFilterConditionsPage :
	public CPropertyPageImpl<CFilterConditionsPage>,
	public CDynamicDialogLayout<CFilterConditionsPage>,
	public CDynamicLayoutDpi<CFilterConditionsPage>,
	public CVirtualListView<CFilterConditionsPage>,
	public CDialogHelper<CFilterConditionsPage> {
public:
	enum { IDD = IDD_FILTERCONDITIONS };

	CFilterConditionsPage(WFPEngine& engine, FWPM_FILTER* filter);

	CString GetColumnText(HWND, int row, int col) const;
	void OnStateChanged(HWND, int from, int to, UINT oldState, UINT newState);
	int GetRowImage(HWND, int row, int) const;

	BEGIN_MSG_MAP(CFilterConditionsPage)
		MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
		MESSAGE_HANDLER(WM_DPICHANGED_AFTERPARENT, OnDpiChangedAfterParent)
		CHAIN_MSG_MAP(CVirtualListView<CFilterConditionsPage>)
		CHAIN_MSG_MAP(CDynamicLayoutDpi<CFilterConditionsPage>)
		CHAIN_MSG_MAP(CDynamicDialogLayout<CFilterConditionsPage>)
	END_MSG_MAP()

private:
	// Handler prototypes (uncomment arguments if needed):
	//	LRESULT MessageHandler(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
	//	LRESULT CommandHandler(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
	//	LRESULT NotifyHandler(int /*idCtrl*/, LPNMHDR /*pnmh*/, BOOL& /*bHandled*/)

	LRESULT OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/);
	LRESULT OnDpiChangedAfterParent(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/);
	void SetListIcons();

private:
	WFPEngine& m_Engine;
	FWPM_FILTER* m_Filter;
	std::vector<FWPM_FILTER_CONDITION> m_Conditions;
	std::vector<StringHelper::ConditionValueKind> m_ValueKinds;
	CFont m_ValueFont;
	UINT m_Dpi{ USER_DEFAULT_SCREEN_DPI };	// the DPI m_ValueFont is for
	CListViewCtrl m_List;
};
