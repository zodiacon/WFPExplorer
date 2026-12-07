#pragma once

#include <DialogHelper.h>
#include "resource.h"
#include "DynamicLayoutDpi.h"
#include <VirtualListView.h>

class WFPEngine;
struct WFPFieldInfo;

class CLayerFieldsPage :
	public CPropertyPageImpl<CLayerFieldsPage>,
	public CDynamicDialogLayout<CLayerFieldsPage>,
	public CDynamicLayoutDpi<CLayerFieldsPage>,
	public CVirtualListView<CLayerFieldsPage>,
	public CDialogHelper<CLayerFieldsPage> {
public:
	enum { IDD = IDD_LAYERFIELDS };

	CLayerFieldsPage(WFPEngine& engine, FWPM_LAYER* layer);

	CString GetColumnText(HWND, int row, int col) const;
	void DoSort(SortInfo const* si);
	int GetRowImage(HWND, int row, int) const;

	BEGIN_MSG_MAP(CLayerFieldsPage)
		MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
		MESSAGE_HANDLER(WM_DPICHANGED_AFTERPARENT, [this](UINT, WPARAM, LPARAM, BOOL& handled) { SetListIcons(); handled = FALSE; return 0; })
		CHAIN_MSG_MAP(CVirtualListView<CLayerFieldsPage>)
		CHAIN_MSG_MAP(CDynamicLayoutDpi<CLayerFieldsPage>)
		CHAIN_MSG_MAP(CDynamicDialogLayout<CLayerFieldsPage>)
	END_MSG_MAP()

private:
	// Handler prototypes (uncomment arguments if needed):
	//	LRESULT MessageHandler(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
	//	LRESULT CommandHandler(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
	//	LRESULT NotifyHandler(int /*idCtrl*/, LPNMHDR /*pnmh*/, BOOL& /*bHandled*/)

	LRESULT OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/);
	void SetListIcons();

private:
	struct FieldInfo : FWPM_FIELD {
		int Index;
	};
	WFPEngine& m_Engine;
	FWPM_LAYER* m_Layer;
	std::vector<FieldInfo> m_Fields;
	CListViewCtrl m_List;
};
