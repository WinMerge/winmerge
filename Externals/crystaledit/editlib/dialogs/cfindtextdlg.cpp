////////////////////////////////////////////////////////////////////////////
//  File:       cfindtextdlg.cpp
//  Version:    1.0.0.0
//  Created:    29-Dec-1998
//
//  Author:     Stcherbatchenko Andrei
//  E-mail:     windfall@gmx.de
//
//  Implementation of the CFindTextDlg dialog, a part of Crystal Edit -
//  syntax coloring text editor.
//
//  You are free to use or modify this code to the following restrictions:
//  - Acknowledge me somewhere in your about box, simple "Parts of code by.."
//  will be enough. If you can't (or don't want to), contact me personally.
//  - LEAVE THIS HEADER INTACT
////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////
//  19-Jul-99
//      Ferdinand Prantl:
//  +   FEATURE: regular expressions, go to line and things ...
//  +   FEATURE: some other things I've forgotten ...
//
//  ... it's being edited very rapidly so sorry for non-commented
//        and maybe "ugly" code ...
////////////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include "cfindtextdlg.h"
#include "DDXHelper.h"
#include "../ccrystaltextview.h"
#include "../ccrystaltextmarkers.h"
#include "darkmodelib.h"

#ifndef BCN_DROPDOWN
#define BCN_DROPDOWN (BCN_FIRST + 0x0002)
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// CFindTextDlg dialog

CFindTextDlg::CFindTextDlg (CCrystalTextView * pBuddy)
: CDialog (CFindTextDlg::IDD, nullptr)
, m_pBuddy(pBuddy)
, m_nDirection(1)
, m_bMatchCase(false)
, m_bWholeWord(false)
, m_bRegExp(false)
, m_bNoWrap(false)
, m_bNoClose(true)
, lastSearch({0})
{
  ASSERT (pBuddy != nullptr);
  Create(CFindTextDlg::IDD,pBuddy);
}

void CFindTextDlg::
DoDataExchange (CDataExchange * pDX)
{
  CDialog::DoDataExchange (pDX);
  //{{AFX_DATA_MAP(CFindTextDlg)
  DDX_Control (pDX, IDC_EDIT_FINDTEXT, m_ctlFindText);
  DDX_Control (pDX, IDC_EDIT_WHOLE_WORD, m_ctlWholeWord);
  DDX_Check (pDX, IDC_EDIT_MATCH_CASE, m_bMatchCase);
  DDX_CBStringExact (pDX, IDC_EDIT_FINDTEXT, m_sText);
  DDX_Check (pDX, IDC_EDIT_WHOLE_WORD, m_bWholeWord);
  DDX_Check (pDX, IDC_EDIT_REGEXP, m_bRegExp);
  DDX_Check (pDX, IDC_FINDDLG_DONTWRAP, m_bNoWrap);
  DDX_Check (pDX, IDC_FINDDLG_DONTCLOSE, m_bNoClose);
  if (!pDX->m_bSaveAndValidate)
    {
      m_ctlFindText.m_sGroup = _T ("FindText");
      m_ctlFindText.SetFocus ();
      UpdateControls();
    }
  //}}AFX_DATA_MAP
}

void CFindTextDlg::
UpdateRegExp ()
{
  if (m_bRegExp)
    {
      m_ctlWholeWord.EnableWindow (false);
      m_bWholeWord = false;
    }
  else
    {
      m_ctlWholeWord.EnableWindow (true);
    }
}

void CFindTextDlg::
FindText (int nDirection)
{
  if (UpdateData ())
    {
      m_ctlFindText.FillCurrent();
      m_nDirection = nDirection;
      UpdateLastSearch ();

      ASSERT (m_pBuddy != nullptr);

      if (!m_pBuddy->FindText(GetLastSearchInfos()))
        {
          CString prompt, text(m_sText);
          prompt.Format (LoadResString(IDS_EDIT_TEXT_NOT_FOUND).c_str(), (const tchar_t*)text);
          AfxMessageBox (prompt, MB_ICONINFORMATION);
        }
      else
        {
          CMemComboBox::SaveSettings();
          if (!m_bNoClose)
            {
              CDialog::OnOK ();
              m_pBuddy->SetFocus ();
            }
        }
    }
}


BEGIN_MESSAGE_MAP (CFindTextDlg, CDialog)
//{{AFX_MSG_MAP(CFindTextDlg)
ON_CBN_EDITCHANGE (IDC_EDIT_FINDTEXT, OnChangeEditText)
ON_CBN_SELCHANGE (IDC_EDIT_FINDTEXT, OnChangeSelected)
ON_BN_CLICKED (IDC_EDIT_REGEXP, OnRegExp)
ON_BN_CLICKED (IDC_EDIT_FINDPREV, OnFindPrev)
ON_NOTIFY(BCN_DROPDOWN, IDC_EDIT_MARK_ALL, OnMarkDropdown)
ON_BN_CLICKED(IDC_EDIT_MARK_ALL, OnMarkAll)
//}}AFX_MSG_MAP
END_MESSAGE_MAP ()

/////////////////////////////////////////////////////////////////////////////
// CFindTextDlg message handlers

void CFindTextDlg::OnOK ()
{
  FindText (1);
}

void CFindTextDlg::OnFindPrev ()
{
  FindText (0);
}

void CFindTextDlg::
OnChangeEditText ()
{
  TRACE0( "Changed find text\n" );
  UpdateData();
  UpdateControls();
}

void CFindTextDlg::
OnChangeSelected ()
{
  TRACE0( "Changed find selection\n" );
  int sel = m_ctlFindText.GetCurSel();
  if (sel != CB_ERR)
  {
    m_ctlFindText.GetLBText(sel, m_sText);
    m_ctlFindText.SetWindowText(m_sText);
  }
  UpdateControls();
}

static bool
IsVista_OrGreater()
{
  OSVERSIONINFO osvi = {};
  osvi.dwOSVersionInfoSize = sizeof(osvi);
#pragma warning(push)
#pragma warning(disable: 4996)
  return GetVersionEx(&osvi) && osvi.dwMajorVersion >= 6;
#pragma warning(pop)
}

BOOL CFindTextDlg::
OnInitDialog ()
{
  LangTranslateDialog(m_hWnd);
  CDialog::OnInitDialog ();

  if (!IsVista_OrGreater())
    {
      // fallback for XP 
      SendDlgItemMessage(IDC_EDIT_MARK_ALL, BM_SETSTYLE, BS_PUSHBUTTON, TRUE);
    }

  CMemComboBox::LoadSettings();

  LOGFONT lf{}, lfOld{};
  CFont *pOldFont = m_ctlFindText.GetFont ();
  if (pOldFont)
    {
      pOldFont->GetLogFont (&lfOld);
      m_pBuddy->GetFont (lf);
      lf.lfHeight = lfOld.lfHeight;
      m_font.CreateFontIndirect (&lf);
      m_ctlFindText.SetFont (&m_font);
    }

#if defined(USE_DARKMODELIB)
  DarkMode::setDarkWndSafe(GetSafeHwnd(), true);
#endif
  return true;
}

LastSearchInfos * CFindTextDlg::
GetLastSearchInfos() 
{
  return &lastSearch;
}

void CFindTextDlg::
OnCancel ()
{
  VERIFY (UpdateData ());
  CDialog::OnCancel ();
  m_pBuddy->SetFocus ();
}

void CFindTextDlg::
OnRegExp ()
{
  UpdateData (true);
  UpdateRegExp ();
  UpdateData (false);
}

void CFindTextDlg::OnMarkDropdown(NMHDR*, LRESULT* pResult)
{
  CMenu menu;
  menu.CreatePopupMenu();
  menu.AppendMenu(MF_STRING, IDS_MARK_ALL2, LoadResString(IDS_MARK_ALL2).c_str());
  menu.AppendMenu(MF_STRING, IDS_MARK_ALL3, LoadResString(IDS_MARK_ALL3).c_str());
  menu.AppendMenu(MF_STRING, IDS_CLEAR_HIGHLIGHTS, LoadResString(IDS_CLEAR_HIGHLIGHTS).c_str());
  CRect buttonRect;
  GetDlgItem(IDC_EDIT_MARK_ALL)->GetWindowRect(&buttonRect);
  const int command = menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD,
    buttonRect.left, buttonRect.bottom, this);
  if (command == IDS_MARK_ALL2)
    MarkAllWithColor(COLORINDEX_MARKERBKGND2);
  else if (command == IDS_MARK_ALL3)
    MarkAllWithColor(COLORINDEX_MARKERBKGND3);
  else if (command == IDS_CLEAR_HIGHLIGHTS)
    OnClearHighlights();
  *pResult = 0;
}

void CFindTextDlg::OnMarkAll()
{
    MarkAllWithColor(COLORINDEX_MARKERBKGND1);
}

void CFindTextDlg::MarkAllWithColor(COLORINDEX nColorIndex)
{
  if (!UpdateData() || m_sText.IsEmpty())
    return;
  m_ctlFindText.FillCurrent();
  const findtext_flags_t flags = (m_bMatchCase ? FIND_MATCH_CASE : 0) |
    (m_bWholeWord ? FIND_WHOLE_WORD : 0) | (m_bRegExp ? FIND_REGEXP : 0);
  m_pBuddy->MarkAll(nColorIndex, m_sText, flags);
  CMemComboBox::SaveSettings();
}

void CFindTextDlg::OnClearHighlights()
{
  m_pBuddy->ClearAllHighlights();
}


//
// Update controls, enabling/disabling according to what's appropriate
//
void CFindTextDlg::
UpdateControls()
{
  GetDlgItem(IDOK)->EnableWindow( !m_sText.IsEmpty() );
  GetDlgItem(IDC_EDIT_FINDPREV)->EnableWindow( !m_sText.IsEmpty() );
  // Keep the drop-down available to clear marks even when the search text is empty.
  
  UpdateRegExp();
}

//
// Last search functions
//
void CFindTextDlg::
SetLastSearch (const tchar_t* sText, bool bMatchCase, bool bWholeWord, bool bRegExp, int nDirection)
{
  lastSearch.m_bMatchCase = bMatchCase;
  lastSearch.m_bWholeWord = bWholeWord;
  lastSearch.m_bRegExp = bRegExp;
  lastSearch.m_nDirection = nDirection;
  lastSearch.m_sText = sText;
  lastSearch.m_bNoWrap = m_bNoWrap;
  lastSearch.m_bNoClose = m_bNoClose;
}


void CFindTextDlg::
UpdateLastSearch ()
{
  SetLastSearch (m_sText, m_bMatchCase, m_bWholeWord, m_bRegExp, m_nDirection);
}

void CFindTextDlg::
UseLastSearch () 
{
  m_bMatchCase = lastSearch.m_bMatchCase;
  m_bWholeWord = lastSearch.m_bWholeWord;
  m_bRegExp = lastSearch.m_bRegExp;
  m_nDirection = lastSearch.m_nDirection;
  m_sText = lastSearch.m_sText;
  m_bNoWrap = lastSearch.m_bNoWrap;
  m_bNoClose = lastSearch.m_bNoClose;
}

void CFindTextDlg::
ShowDialog()
{
  const BOOL bMarkerEnabled = m_pBuddy->GetMarkers () != nullptr && m_pBuddy->GetMarkers ()->GetEnabled ();
  GetDlgItem (IDC_EDIT_MARK_ALL)->EnableWindow (bMarkerEnabled);

  UpdateData(FALSE);
  ShowWindow(SW_SHOW);
}
