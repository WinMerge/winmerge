/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    Copyright (C) 1997-2000  Thingamahoochie Software
//    Author: Dean Grimm
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  SegmentedControl.cpp
 *
 * @brief Implementation of the CSegmentedControl class
 */

#include "stdafx.h"
#include "SegmentedControl.h"
#include "DarkModeLib.h"
#include "RoundedRectWithShadow.h"

BEGIN_MESSAGE_MAP(CSegmentedControl, CTabCtrl)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_ENABLE()
END_MESSAGE_MAP()

BOOL CSegmentedControl::OnEraseBkgnd(CDC* pDC)
{
	return TRUE;
}

void CSegmentedControl::OnPaint()
{
	CPaintDC dc(this);
	CRect rcClient;
	GetClientRect(&rcClient);
	const bool bDark = DarkMode::isEnabled();
	const bool bEnabled = IsWindowEnabled() != FALSE;
	const COLORREF clrDlgBg = bDark ? DarkMode::getDlgBackgroundColor() : GetSysColor(COLOR_3DFACE);
	const COLORREF clrGroupBg = bEnabled
		? (bDark ? DarkMode::getCtrlBackgroundColor() : GetSysColor(COLOR_WINDOW))
		: clrDlgBg;

	dc.FillSolidRect(&rcClient, clrDlgBg);

	CFont* pFont = m_font.GetSafeHandle() ? &m_font : GetFont();
	CFont* pOldFont = pFont ? dc.SelectObject(pFont) : nullptr;

	const int count = GetItemCount();
	const int curSel = GetCurSel();
	if (count > 0)
	{
		CRect rcFirst, rcLast;
		GetItemRect(0, &rcFirst);
		GetItemRect(count - 1, &rcLast);
		CRect rcGroup(rcFirst.left, rcFirst.top, rcLast.right, rcLast.bottom);
		const int lpx = dc.GetDeviceCaps(LOGPIXELSX);
		const int radius = MulDiv(6, lpx, 72);
		DrawRoundedRect(dc.GetSafeHdc(), rcGroup.left, rcGroup.top, rcGroup.Width(), rcGroup.Height(),
			radius, clrGroupBg, clrDlgBg);
	}

	const bool bFocused = (GetFocus() == this);
	for (int i = 0; i < count; ++i)
	{
		DRAWITEMSTRUCT dis{};
		dis.CtlType = ODT_TAB;
		dis.CtlID = GetDlgCtrlID();
		dis.itemID = static_cast<UINT>(i);
		dis.itemAction = ODA_DRAWENTIRE;
		dis.itemState = (i == curSel) ? (ODS_SELECTED | (bFocused ? ODS_FOCUS : 0)) : 0;
		dis.hwndItem = m_hWnd;
		dis.hDC = dc.GetSafeHdc();
		GetItemRect(i, &dis.rcItem);
		DrawItem(&dis);
	}

	if (pOldFont)
		dc.SelectObject(pOldFont);
}

void CSegmentedControl::OnEnable(BOOL bEnable)
{
	CTabCtrl::OnEnable(bEnable);
	Invalidate();
}

void CSegmentedControl::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	TCHAR szBuf[128]{};
	TCITEM item{};
	item.mask = TCIF_TEXT;
	item.pszText = szBuf;
	item.cchTextMax = static_cast<int>(std::size(szBuf));
	GetItem(lpDrawItemStruct->itemID, &item);

	CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
	CRect rc = lpDrawItemStruct->rcItem;
	const bool bSelected = (lpDrawItemStruct->itemState & ODS_SELECTED) != 0;
	const bool bFocused = (lpDrawItemStruct->itemState & ODS_FOCUS) != 0;
	const bool bEnabled = IsWindowEnabled() != FALSE;

	const bool bDark = DarkMode::isEnabled();
	const COLORREF clrGroupBg = bEnabled
		? (bDark ? DarkMode::getCtrlBackgroundColor() : GetSysColor(COLOR_WINDOW))
		: (bDark ? DarkMode::getDlgBackgroundColor() : GetSysColor(COLOR_3DFACE));
	const COLORREF clrText = bEnabled
		? (bDark ? DarkMode::getDarkerTextColor() : GetSysColor(COLOR_WINDOWTEXT))
		: GetSysColor(COLOR_GRAYTEXT);

	if (bSelected)
	{
		CRect rcBtn = rc;
		rcBtn.DeflateRect(2, 2);
		const int lpx = pDC->GetDeviceCaps(LOGPIXELSX);
		const int radius = MulDiv(4, lpx, 72);
		const COLORREF clrSelBg = bEnabled
			? (bDark ? DarkMode::getHighlightColor() : GetSysColor(COLOR_HIGHLIGHT))
			: GetSysColor(COLOR_BTNSHADOW);
		DrawRoundedRect(lpDrawItemStruct->hDC, rcBtn.left, rcBtn.top, rcBtn.Width(), rcBtn.Height(),
			radius, clrSelBg, clrGroupBg);
		pDC->SetTextColor(bEnabled ? (bDark ? DarkMode::getBackgroundColor() : GetSysColor(COLOR_HIGHLIGHTTEXT)) : GetSysColor(COLOR_GRAYTEXT));
	}
	else
	{
		pDC->SetTextColor(clrText);
	}

	pDC->SetBkMode(TRANSPARENT);
	pDC->DrawText(szBuf, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	if (bSelected && bFocused)
	{
		CRect rcFocus = rc;
		rcFocus.DeflateRect(4, 4);
		pDC->DrawFocusRect(&rcFocus);
	}
}
