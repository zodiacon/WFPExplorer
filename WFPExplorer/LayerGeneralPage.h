#pragma once

#include <DialogHelper.h>
#include "resource.h"
#include "DynamicLayoutDpi.h"

class WFPEngine;
struct WFPLayerInfo;

class CLayerGeneralPage :
	public CPropertyPageImpl<CLayerGeneralPage>,
	public CDynamicDialogLayout<CLayerGeneralPage>,
	public CDynamicLayoutDpi<CLayerGeneralPage>,
	public CDialogHelper<CLayerGeneralPage> {
public:
	enum { IDD = IDD_LAYERINFO };

	CLayerGeneralPage(WFPEngine& engine, FWPM_LAYER* layer);

	BEGIN_MSG_MAP(CLayerGeneralPage)
		MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
		// a page is a child of the sheet: the button icons in the size for the sheet's new DPI
		MESSAGE_HANDLER(WM_DPICHANGED_AFTERPARENT, [this](UINT, WPARAM, LPARAM, BOOL& handled) { UpdateIconsForDpi(); handled = FALSE; return 0; })
		CHAIN_MSG_MAP(CDynamicLayoutDpi<CLayerGeneralPage>)
		CHAIN_MSG_MAP(CDynamicDialogLayout<CLayerGeneralPage>)
	END_MSG_MAP()

private:
	// Handler prototypes (uncomment arguments if needed):
	//	LRESULT MessageHandler(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
	//	LRESULT CommandHandler(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
	//	LRESULT NotifyHandler(int /*idCtrl*/, LPNMHDR /*pnmh*/, BOOL& /*bHandled*/)

	LRESULT OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/);

private:
	WFPEngine& m_Engine;
	FWPM_LAYER* m_Layer;
};
