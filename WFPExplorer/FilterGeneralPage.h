#pragma once

#include <DialogHelper.h>
#include "resource.h"
#include "DynamicLayoutDpi.h"

class WFPEngine;
struct WFPFilterInfo;

class CFilterGeneralPage :
	public CPropertyPageImpl<CFilterGeneralPage>,
	public CDynamicDialogLayout<CFilterGeneralPage>,
	public CDynamicLayoutDpi<CFilterGeneralPage>,
	public CDialogHelper<CFilterGeneralPage> {
public:
	enum { IDD = IDD_FILTERINFO };

	CFilterGeneralPage(WFPEngine& engine, FWPM_FILTER* filter);

	BEGIN_MSG_MAP(CFilterGeneralPage)
		COMMAND_ID_HANDLER(IDC_LAYER_PROP, OnShowLayer)
		COMMAND_ID_HANDLER(IDC_PROVIDER_PROP, OnShowProvider)
		COMMAND_ID_HANDLER(IDC_CALLOUT_PROP, OnShowCallout)
		COMMAND_ID_HANDLER(IDC_SUBLAYER_PROP, OnShowSublayer)
		MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
		// a page is a child of the sheet: the button icons in the size for the sheet's new DPI
		MESSAGE_HANDLER(WM_DPICHANGED_AFTERPARENT, [this](UINT, WPARAM, LPARAM, BOOL& handled) { UpdateIconsForDpi(); handled = FALSE; return 0; })
		CHAIN_MSG_MAP(CDynamicLayoutDpi<CFilterGeneralPage>)
		CHAIN_MSG_MAP(CDynamicDialogLayout<CFilterGeneralPage>)
	END_MSG_MAP()

private:
	// Handler prototypes (uncomment arguments if needed):
	//	LRESULT MessageHandler(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
	//	LRESULT CommandHandler(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
	//	LRESULT NotifyHandler(int /*idCtrl*/, LPNMHDR /*pnmh*/, BOOL& /*bHandled*/)

	LRESULT OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/);
	LRESULT OnShowLayer(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/);
	LRESULT OnShowProvider(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/);
	LRESULT OnShowSublayer(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/);
	LRESULT OnShowCallout(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/);

private:
	WFPEngine& m_Engine;
	FWPM_FILTER* m_Filter;
};
