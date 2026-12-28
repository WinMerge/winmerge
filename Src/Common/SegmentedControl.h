/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    Copyright (C) 1997  Dean P. Grimm
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  SegmentedControl.h
 *
 * @brief Declaration file for CSegmentedControl window
 *
 */

#pragma once

class CSegmentedControl : public CTabCtrl
{
public:
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnEnable(BOOL bEnable);
	void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct) override;
	DECLARE_MESSAGE_MAP()
private:
	CFont m_font;
};

inline void AFXAPI DDX_TabIndex(CDataExchange* pDX, int nIDC, int& value)
{
	HWND hWndCtrl = pDX->PrepareCtrl(nIDC);
	if (pDX->m_bSaveAndValidate)
		value = static_cast<int>(::SendMessage(hWndCtrl, TCM_GETCURSEL, 0, 0));
	else
		::SendMessage(hWndCtrl, TCM_SETCURSEL, static_cast<WPARAM>(value), 0);
}
