#pragma once

#include <DpiHelper.h>

//
// A dialog laid out by WTL's CDynamicDialogLayout, scaled by the DPI ratio when its DPI changes.
//
// CDynamicDialogLayout keeps the dialog's size and its controls' rectangles from InitDynamicLayout, in pixels of the DPI the
// dialog had then, and lays the controls out from them on every WM_SIZE, so the controls that stretch kept their old sizes.
// And the dialog manager lays a dialog out again from its template for the new DPI, in dialog units, which follow the font's
// average character width: not in step with the DPI (from 120 DPI to 96 they shrank by 0.86, not 0.8), while a resizable
// property sheet (CResizablePropertySheetImpl) scales itself and its pages by the DPI ratio: a page moved to a lower DPI
// cut its edit boxes and buttons off at the right, and one moved to a higher DPI had controls on top of others.
//
// Here, as the sheet does, the dialog manager only scales the fonts (SetDialogDpiChangeBehavior); the controls' rectangles
// are scaled by the DPI ratio, and so are CDynamicDialogLayout's sizes, which then size and move the controls that follow
// the dialog's size. A top-level dialog takes the rectangle Windows suggests (WM_DPICHANGED); a child dialog (a property page)
// has been resized by its parent (WM_DPICHANGED_AFTERPARENT).
//
// Call InitDynamicLayoutDpi instead of InitDynamicLayout, and chain this message map before CDynamicDialogLayout's
//
template<typename T>
class CDynamicLayoutDpi {
public:
	BEGIN_MSG_MAP(CDynamicLayoutDpi)
		MESSAGE_HANDLER(WM_DPICHANGED, OnDpiChanged)
		MESSAGE_HANDLER(WM_DPICHANGED_AFTERPARENT, OnDpiChangedAfterParent)
		MESSAGE_HANDLER(WM_FIT_LABELS, OnFitLabels)
	END_MSG_MAP()

	void InitDynamicLayoutDpi(bool addGripper = true, bool minTrackSize = true) {
		auto pT = static_cast<T*>(this);
		pT->InitDynamicLayout(addGripper, minTrackSize);
		m_LayoutDpi = DpiHelper::GetDpi(pT->m_hWnd);
		::SetDialogDpiChangeBehavior(pT->m_hWnd, DDC_DISABLE_RESIZE | DDC_DISABLE_CONTROL_RELAYOUT,
			DDC_DISABLE_RESIZE | DDC_DISABLE_CONTROL_RELAYOUT);
	}

private:
	static constexpr UINT WM_FIT_LABELS = WM_APP + 70;

	LRESULT OnDpiChanged(UINT, WPARAM wp, LPARAM lp, BOOL& bHandled) {
		ScaleLayout(LOWORD(wp), reinterpret_cast<RECT const*>(lp));
		bHandled = FALSE;	// the dialog manager scales the fonts
		return 0;
	}

	LRESULT OnDpiChangedAfterParent(UINT, WPARAM, LPARAM, BOOL& bHandled) {
		ScaleLayout(DpiHelper::GetDpi(static_cast<T*>(this)->m_hWnd), nullptr);
		bHandled = FALSE;
		return 0;
	}

	void ScaleLayout(UINT dpi, RECT const* suggested) {
		auto pT = static_cast<T*>(this);
		if (m_LayoutDpi == 0 || dpi == m_LayoutDpi)
			return;

		auto scale = [&](LONG& value) { value = DpiHelper::Scale((int)value, dpi, m_LayoutDpi); };
		auto scaleRect = [&](RECT& rc) { scale(rc.left); scale(rc.top); scale(rc.right); scale(rc.bottom); };

		// every control where it is, scaled: CDynamicDialogLayout only moves a control that has a move ratio (and only while
		// the dialog is larger than it was at first), and keeps the place of one that only stretches
		auto hdwp = ::BeginDeferWindowPos(16);
		for (CWindow child = pT->GetWindow(GW_CHILD); child; child = child.GetWindow(GW_HWNDNEXT)) {
			CRect rc;
			child.GetWindowRect(&rc);
			pT->ScreenToClient(&rc);
			scaleRect(rc);
			hdwp = ::DeferWindowPos(hdwp, child, nullptr, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
		}
		::EndDeferWindowPos(hdwp);

		// and the sizes of those that follow the dialog's size from CDynamicDialogLayout's sizes, scaled
		scale(pT->m_szParentInit.cx);
		scale(pT->m_szParentInit.cy);
		for (int i = 0; i < pT->m_arrLayoutData.GetSize(); i++)
			scaleRect(pT->m_arrLayoutData[i].m_rcInit);
		if (pT->m_ptMinTrackSize.x > 0) {
			scale(pT->m_ptMinTrackSize.x);
			scale(pT->m_ptMinTrackSize.y);
		}
		m_LayoutDpi = dpi;

		if (suggested)
			pT->SetWindowPos(nullptr, suggested, SWP_NOZORDER | SWP_NOACTIVATE);	// its WM_SIZE lays them out
		else
			pT->UpdateDynamicLayout();

		// once the dialog manager has given the controls the fonts for the new DPI
		pT->PostMessage(WM_FIT_LABELS);
	}

	//
	// a font's characters don't shrink with the DPI (from 120 DPI to 96 they shrink by 0.86, not 0.8), so a label sized to
	// fit its text could cut it off ("Description:" lost its colon): a single line label whose text is wider than it
	// is widened to fit (labels are followed by some room)
	//
	LRESULT OnFitLabels(UINT, WPARAM, LPARAM, BOOL&) {
		auto pT = static_cast<T*>(this);
		for (CWindow child = pT->GetWindow(GW_CHILD); child; child = child.GetWindow(GW_HWNDNEXT)) {
			WCHAR cls[16];
			if (!::GetClassName(child, cls, _countof(cls)) || _wcsicmp(cls, L"Static") != 0)
				continue;
			auto type = child.GetStyle() & SS_TYPEMASK;
			if (type != SS_LEFT && type != SS_LEFTNOWORDWRAP && type != SS_SIMPLE)
				continue;
			CString text;
			child.GetWindowText(text);
			if (text.IsEmpty())
				continue;

			CClientDC dc(child);
			auto oldFont = dc.SelectFont(child.GetFont());
			CRect needed;
			dc.DrawText(text, -1, &needed, DT_CALCRECT | DT_SINGLELINE | ((child.GetStyle() & SS_NOPREFIX) ? DT_NOPREFIX : 0));
			dc.SelectFont(oldFont);

			CRect rc;
			child.GetWindowRect(&rc);
			if (needed.Width() <= rc.Width() || rc.Height() >= 2 * needed.Height())
				continue;
			child.SetWindowPos(nullptr, 0, 0, needed.Width(), rc.Height(), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
		}
		return 0;
	}

	UINT m_LayoutDpi{ 0 };	// the DPI of the controls' layout and of CDynamicDialogLayout's sizes
};
