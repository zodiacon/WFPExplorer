#include "pch.h"
#include <IconHelper.h>
#include "FilterConditionsPage.h"
#include "StringHelper.h"
#include "WFPHelper.h"
#include <DpiHelper.h>
#include <WFPEngine.h>

CFilterConditionsPage::CFilterConditionsPage(WFPEngine& engine, FWPM_FILTER* filter) : m_Engine(engine), m_Filter(filter) {
}

CString CFilterConditionsPage::GetColumnText(HWND, int row, int col) const {
    auto& cond = m_Conditions[row];
    switch (col) {
        case 0: return StringHelper::WFPConditionFieldKeyToString(cond.fieldKey);
        case 1: return StringHelper::WFPConditionMatchToString(cond.matchType);
        case 2: return StringHelper::WFPDataTypeToString(cond.conditionValue.type);
        case 3: return StringHelper::WFPConditionValueToString(cond.conditionValue, true, true, m_ValueKinds[row]);
    }
    return CString();
}

void CFilterConditionsPage::OnStateChanged(HWND, int from, int to, UINT oldState, UINT newState) {
    if (newState & LVIS_SELECTED)
        SetDlgItemText(IDC_VALUE, StringHelper::WFPConditionValueToString(m_Conditions[from].conditionValue, true, true, m_ValueKinds[from]));
}

int CFilterConditionsPage::GetRowImage(HWND, int row, int) const {
    return 0;
}

LRESULT CFilterConditionsPage::OnInitDialog(UINT, WPARAM, LPARAM, BOOL&) {
    InitDynamicLayoutDpi(false);
    m_List.Attach(GetDlgItem(IDC_LIST));
    m_List.SetExtendedListViewStyle(LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT);

    auto cm = GetColumnManager(m_List);
    cm->AddColumn(L"Field", 0, 200);
    cm->AddColumn(L"Match", 0, 90);
    cm->AddColumn(L"Type", 0, 80);
    cm->AddColumn(L"Value", 0, 170);
    cm->UpdateColumns();

    m_Conditions.resize(m_Filter->numFilterConditions);
    memcpy(m_Conditions.data(), m_Filter->filterCondition, sizeof(FWPM_FILTER_CONDITION) * m_Filter->numFilterConditions);

    // how each value is shown: the layer's fields tell which conditions are IP addresses, the field keys which are GUIDs
    auto layer = m_Engine.GetLayerByKey(m_Filter->layerKey);
    m_ValueKinds.resize(m_Conditions.size());
    for (size_t i = 0; i < m_Conditions.size(); i++) {
        auto type = FWPM_FIELD_RAW_DATA;
        for (UINT32 f = 0; layer && f < layer->numFields; f++) {
            auto& field = layer->field[f];
            if (field.fieldKey && *field.fieldKey == m_Conditions[i].fieldKey) {
                type = field.type;
                break;
            }
        }
        m_ValueKinds[i] = StringHelper::GetConditionValueKind(m_Conditions[i].fieldKey, type);
    }
    m_List.SetItemCount(m_Filter->numFilterConditions);

    SetListIcons();

    // the value in a monospaced font, a bit larger than the dialog's (which is for the page's DPI)
    CWindow edit(GetDlgItem(IDC_VALUE));
    CFontHandle hfont(edit.GetFont());
    LOGFONT lf;
    hfont.GetLogFont(lf);
    wcscpy_s(lf.lfFaceName, L"Consolas");
    lf.lfHeight = lf.lfHeight * 120 / 100;
    m_ValueFont.CreateFontIndirect(&lf);
    m_Dpi = DpiHelper::GetDpi(m_hWnd);
    edit.SetFont(m_ValueFont);

    return 0;
}

void CFilterConditionsPage::SetListIcons() {
    static UINT const icons[] = { IDI_FIELD };
    WFPHelper::SetListViewIcons(m_List, icons);
}

//
// the sheet moved to a monitor with another DPI: the icons and the value's font in the sizes for it
//
LRESULT CFilterConditionsPage::OnDpiChangedAfterParent(UINT, WPARAM, LPARAM, BOOL& bHandled) {
    SetListIcons();
    UINT dpi = DpiHelper::GetDpi(m_hWnd);
    if (dpi != m_Dpi && m_ValueFont) {
        CFont font(DpiHelper::ScaleFont(m_ValueFont, dpi, m_Dpi));
        GetDlgItem(IDC_VALUE).SetFont(font);
        m_ValueFont.Attach(font.Detach());	// deletes the old one, which the edit no longer uses
        m_Dpi = dpi;
    }
    bHandled = FALSE;
    return 0;
}
