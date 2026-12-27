/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    Copyright (C) 1997-2000  Thingamahoochie Software
//    Author: Dean Grimm
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/** 
 * @file  OpenView.cpp
 *
 * @brief Implementation of the COpenView class
 */

#include "stdafx.h"
#include "OpenView.h"
#include "OpenFrm.h"
#include <vector>
#include "UnicodeString.h"
#include "Logger.h"
#include "Merge.h"
#include "MergeCmdLineInfo.h"
#include "OpenDoc.h"
#include "ProjectFile.h"
#include "paths.h"
#include "SelectPluginDlg.h"
#include "OptionsDef.h"
#include "MainFrm.h"
#include "OptionsMgr.h"
#include "FileOrFolderSelect.h"
#include "7zCommon.h"
#include "Constants.h"
#include "Bitmap.h"
#include "DropHandler.h"
#include "FileFilterHelper.h"
#include "FileFilterHelperMenu.h"
#include "FilterErrorMessages.h"
#include "Plugins.h"
#include "MergeAppCOMClass.h"
#include "BCMenu.h"
#include "LanguageSelect.h"
#include "Win_VersionHelper.h"
#include "OptionsProject.h"
#include "Merge7zFormatMergePluginImpl.h"
#include "DarkModeLib.h"
#include "ClipboardHistory.h"
#include "ClipboardHistoryMenu.h"
#include "PluginMenu.h"
#include "RoundedRectWithShadow.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#ifndef BCN_DROPDOWN
#define BCN_DROPDOWN            (BCN_FIRST + 0x0002)
#endif

// Timer ID and timeout for delaying path validity check
const UINT IDT_CHECKFILES = 1;
const UINT IDT_RETRY = 2;
const UINT CHECKFILES_TIMEOUT = 1000; // milliseconds
const int RETRY_MAX = 3;

// COpenView

IMPLEMENT_DYNCREATE(COpenView, CFormView)

BEGIN_MESSAGE_MAP(COpenView, CFormView)
	//{{AFX_MSG_MAP(COpenView)
	ON_CONTROL_RANGE(BN_CLICKED, IDC_PATH0_BUTTON, IDC_PATH2_BUTTON, OnPathButton)
	ON_NOTIFY(BCN_DROPDOWN, IDC_PATH0_BUTTON, (OnDropDown<IDC_PATH0_BUTTON, IDR_POPUP_BROWSE>))
	ON_NOTIFY(BCN_DROPDOWN, IDC_PATH1_BUTTON, (OnDropDown<IDC_PATH1_BUTTON, IDR_POPUP_BROWSE>))
	ON_NOTIFY(BCN_DROPDOWN, IDC_PATH2_BUTTON, (OnDropDown<IDC_PATH2_BUTTON, IDR_POPUP_BROWSE>))
	ON_COMMAND_RANGE(ID_EDITOR_CLIPBOARD_FIRST, ID_EDITOR_CLIPBOARD_LAST, OnSelectClipboardItem)
	ON_BN_CLICKED(IDC_SWAP01_BUTTON, (OnSwapButton<IDC_PATH0_COMBO, IDC_PATH1_COMBO>))
	ON_BN_CLICKED(IDC_SWAP12_BUTTON, (OnSwapButton<IDC_PATH1_COMBO, IDC_PATH2_COMBO>))
	ON_BN_CLICKED(IDC_SWAP02_BUTTON, (OnSwapButton<IDC_PATH0_COMBO, IDC_PATH2_COMBO>))
	ON_CONTROL_RANGE(CBN_SELCHANGE, IDC_PATH0_COMBO, IDC_PATH2_COMBO, OnSelchangePathCombo)
	ON_CONTROL_RANGE(CBN_EDITCHANGE, IDC_PATH0_COMBO, IDC_PATH2_COMBO, OnEditEvent)
	ON_NOTIFY(TCN_SELCHANGE, IDC_FILE_PLUGINS_TAB, OnTabSelchange)
	ON_NOTIFY(TCN_SELCHANGE, IDC_COMPARE_TYPE_TAB, OnCompareTypeTabSelchange)
	ON_CONTROL_RANGE(BN_CLICKED, IDC_SELECT_UNPACKER, IDC_SELECT_ALIGNER, OnSelectPlugin)
	ON_CONTROL_RANGE(CBN_SELCHANGE, IDC_UNPACKER_COMBO, IDC_ALIGNER_COMBO, OnSelchangePlugin)
	ON_CONTROL_RANGE(CBN_EDITCHANGE, IDC_UNPACKER_COMBO, IDC_ALIGNER_COMBO, OnSelchangePlugin)
	ON_CBN_SELENDCANCEL(IDC_PATH0_COMBO, UpdateButtonStates)
	ON_CBN_SELENDCANCEL(IDC_PATH1_COMBO, UpdateButtonStates)
	ON_CBN_SELENDCANCEL(IDC_PATH2_COMBO, UpdateButtonStates)
	ON_NOTIFY_RANGE(CBEN_BEGINEDIT, IDC_PATH0_COMBO, IDC_PATH2_COMBO, OnSetfocusPathCombo)
	ON_NOTIFY_RANGE(CBEN_DRAGBEGIN, IDC_PATH0_COMBO, IDC_PATH2_COMBO, OnDragBeginPathCombo)
	ON_WM_TIMER()
	ON_CBN_EDITCHANGE(IDC_EXT_COMBO, OnExtEditChange)
	ON_CBN_SELCHANGE(IDC_EXT_COMBO, OnExtEditChange)
	ON_BN_CLICKED(IDC_SELECT_FILTER, OnSelectFilter)
	ON_NOTIFY(BCN_DROPDOWN, IDC_SELECT_FILTER, OnSelectFilterDropDown)
	ON_BN_CLICKED(IDC_OPTIONS, OnOptions)
	ON_NOTIFY(BCN_DROPDOWN, IDC_OPTIONS, (OnDropDown<IDC_OPTIONS, IDR_POPUP_PROJECT_DIFF_OPTIONS>))
	ON_COMMAND_RANGE(ID_PROJECT_DIFF_OPTIONS_WHITESPACE_COMPARE, ID_PROJECT_DIFF_OPTIONS_WHITESPACE_IGNOREALL, OnDiffWhitespace)
	ON_UPDATE_COMMAND_UI_RANGE(ID_PROJECT_DIFF_OPTIONS_WHITESPACE_COMPARE, ID_PROJECT_DIFF_OPTIONS_WHITESPACE_IGNOREALL, OnUpdateDiffWhitespace)
	ON_COMMAND(ID_PROJECT_DIFF_OPTIONS_IGNORE_BLANKLINES, OnDiffIgnoreBlankLines)
	ON_UPDATE_COMMAND_UI(ID_PROJECT_DIFF_OPTIONS_IGNORE_BLANKLINES, OnUpdateDiffIgnoreBlankLines)
	ON_COMMAND(ID_PROJECT_DIFF_OPTIONS_IGNORE_CASE, OnDiffIgnoreCase)
	ON_UPDATE_COMMAND_UI(ID_PROJECT_DIFF_OPTIONS_IGNORE_CASE, OnUpdateDiffIgnoreCase)
	ON_COMMAND(ID_PROJECT_DIFF_OPTIONS_IGNORE_EOL, OnDiffIgnoreEOL)
	ON_UPDATE_COMMAND_UI(ID_PROJECT_DIFF_OPTIONS_IGNORE_EOL, OnUpdateDiffIgnoreEOL)
	ON_COMMAND(ID_PROJECT_DIFF_OPTIONS_IGNORE_NUMBERS, OnDiffIgnoreNumbers)
	ON_UPDATE_COMMAND_UI(ID_PROJECT_DIFF_OPTIONS_IGNORE_NUMBERS, OnUpdateDiffIgnoreNumbers)
	ON_COMMAND(ID_PROJECT_DIFF_OPTIONS_IGNORE_CODEPAGE, OnDiffIgnoreCP)
	ON_UPDATE_COMMAND_UI(ID_PROJECT_DIFF_OPTIONS_IGNORE_CODEPAGE, OnUpdateDiffIgnoreCP)
	ON_COMMAND(ID_PROJECT_DIFF_OPTIONS_IGNORE_COMMENTS, OnDiffIgnoreComments)
	ON_UPDATE_COMMAND_UI(ID_PROJECT_DIFF_OPTIONS_IGNORE_COMMENTS, OnUpdateDiffIgnoreComments)
	ON_COMMAND(ID_PROJECT_DIFF_OPTIONS_IGNORE_MISSING_TRAILING_EOL, OnDiffIgnoreMissingTrailingEol)
	ON_UPDATE_COMMAND_UI(ID_PROJECT_DIFF_OPTIONS_IGNORE_MISSING_TRAILING_EOL, OnUpdateDiffIgnoreMissingTrailingEol)
	ON_COMMAND(ID_PROJECT_DIFF_OPTIONS_IGNORE_LINE_BREAKS, OnDiffIgnoreLineBreaks)
	ON_UPDATE_COMMAND_UI(ID_PROJECT_DIFF_OPTIONS_IGNORE_LINE_BREAKS, OnUpdateDiffIgnoreLineBreaks)
	ON_COMMAND_RANGE(ID_PROJECT_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS, ID_PROJECT_DIFF_OPTIONS_COMPMETHOD_EXISTENCE, OnCompareMethod)
	ON_UPDATE_COMMAND_UI_RANGE(ID_PROJECT_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS, ID_PROJECT_DIFF_OPTIONS_COMPMETHOD_EXISTENCE, OnUpdateCompareMethod)
	ON_WM_ACTIVATE()
	ON_COMMAND(ID_LOAD_PROJECT, OnLoadProject)
	ON_COMMAND(ID_SAVE_PROJECT, OnSaveProject)
	ON_COMMAND(ID_FILE_SAVE, OnSaveProject)
	ON_NOTIFY(BCN_DROPDOWN, ID_SAVE_PROJECT, (OnDropDown<ID_SAVE_PROJECT, IDR_POPUP_PROJECT>))
	ON_COMMAND(IDOK, OnOK)
	ON_NOTIFY(BCN_DROPDOWN, IDOK, (OnDropDown<IDOK, IDR_POPUP_COMPARE>))
	ON_COMMAND(IDCANCEL, OnCancel)
	ON_COMMAND(ID_HELP, OnHelp)
	ON_COMMAND(ID_EDIT_COPY, OnEditAction<WM_COPY>)
	ON_COMMAND(ID_EDIT_PASTE, OnEditAction<WM_PASTE>)
	ON_COMMAND(ID_EDIT_CUT, OnEditAction<WM_CUT>)
	ON_COMMAND(ID_EDIT_UNDO, OnEditAction<WM_UNDO>)
	ON_COMMAND(ID_EDIT_SELECT_ALL, (OnEditAction<EM_SETSEL, 0, -1>))
	ON_COMMAND_RANGE(ID_MERGE_COMPARE_TEXT, ID_MERGE_COMPARE_FOLDER, OnCompare)
	ON_UPDATE_COMMAND_UI_RANGE(ID_MERGE_COMPARE_TEXT, ID_MERGE_COMPARE_FOLDER, OnUpdateCompare)
	ON_COMMAND_RANGE(ID_UNPACKERS_FIRST, ID_UNPACKERS_LAST, OnCompare)
	ON_COMMAND_RANGE(ID_OPEN_WITH_UNPACKER, ID_OPEN_WITH_UNPACKER, OnCompare)
	ON_MESSAGE(WM_USER + 1, OnUpdateStatus)
	ON_WM_PAINT()
	ON_WM_SETTINGCHANGE()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_WINDOWPOSCHANGING()
	ON_WM_WINDOWPOSCHANGED()
	ON_WM_DESTROY()
	ON_WM_SIZE()
	ON_BN_CLICKED(IDC_RECENT_COMPARES_SHOW, OnRecentComparesShow)
	ON_NOTIFY(NM_CLICK, IDC_RECENT_COMPARES_LIST, OnClickRecentCompares)
	ON_NOTIFY(NM_DBLCLK, IDC_RECENT_COMPARES_LIST, OnDblclkRecentCompares)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

// COpenView construction/destruction

COpenView::COpenView()
	: CFormView(COpenView::IDD)
	, m_pUpdateButtonStatusThread(nullptr)
	, m_bRecurse(false)
	, m_pDropHandler(nullptr)
	, m_dwFlags()
	, m_bAutoCompleteReady()
	, m_bReadOnly {false, false, false}
	, m_hIconRotate(theApp.LoadIcon(IDI_ROTATE2))
	, m_hCursorNo(LoadCursor(nullptr, IDC_NO))
	, m_retryCount(0)
	, m_nIgnoreWhite(0)
	, m_bIgnoreBlankLines(false)
	, m_bIgnoreCase(false)
	, m_bIgnoreEol(false)
	, m_bIgnoreNumbers(false)
	, m_bIgnoreCodepage(false)
	, m_bFilterCommentsLines(false)
	, m_bIgnoreMissingTrailingEol(false)
	, m_bIgnoreLineBreaks(false)
	, m_nCompareMethod(0)
	, m_nLastDropDownButton(0)
	, m_bRecentComparesShown(false)
	, m_nRecentComparesHeight(0)
{
	// CWnd::EnableScrollBarCtrl() called inside CScrollView::UpdateBars() is quite slow.
	// Therefore, set m_bInsideUpdate = TRUE so that CScrollView::UpdateBars() does almost nothing.
	m_bInsideUpdate = TRUE;
}

COpenView::~COpenView()
{
	TerminateThreadIfRunning();
}

void COpenView::DoDataExchange(CDataExchange* pDX)
{
	__super::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(COpenView)
	DDX_Control(pDX, IDC_EXT_COMBO, m_ctlExt);
	DDX_Control(pDX, IDC_PATH0_COMBO, m_ctlPath[0]);
	DDX_Control(pDX, IDC_PATH1_COMBO, m_ctlPath[1]);
	DDX_Control(pDX, IDC_PATH2_COMBO, m_ctlPath[2]);
	DDX_Control(pDX, IDC_UNPACKER_COMBO, m_ctlUnpackerPipeline);
	DDX_Control(pDX, IDC_PREDIFFER_COMBO, m_ctlPredifferPipeline);
	DDX_Control(pDX, IDC_ALIGNER_COMBO, m_ctlAlignerPipeline);
	DDX_Control(pDX, IDC_COMPARE_TYPE_TAB, m_ctlCompareTypeTab);
	DDX_Control(pDX, IDC_RECENT_COMPARES_LIST, m_ctlRecentCompares);
	DDX_CBStringExact(pDX, IDC_PATH0_COMBO, m_strPath[0]);
	DDX_CBStringExact(pDX, IDC_PATH1_COMBO, m_strPath[1]);
	DDX_CBStringExact(pDX, IDC_PATH2_COMBO, m_strPath[2]);
	DDX_Check(pDX, IDC_PATH0_READONLY, m_bReadOnly[0]);
	DDX_Check(pDX, IDC_PATH1_READONLY, m_bReadOnly[1]);
	DDX_Check(pDX, IDC_PATH2_READONLY, m_bReadOnly[2]);
	DDX_Check(pDX, IDC_RECURS_CHECK, m_bRecurse);
	DDX_CBStringExact(pDX, IDC_EXT_COMBO, m_strExt);
	DDX_CBStringExact(pDX, IDC_UNPACKER_COMBO, m_strUnpackerPipeline);
	DDX_CBStringExact(pDX, IDC_PREDIFFER_COMBO, m_strPredifferPipeline);
	DDX_CBStringExact(pDX, IDC_ALIGNER_COMBO, m_strAlignerPipeline);
	DDX_Control(pDX, IDC_FILES_DIRS_GROUP4, m_ctlTransLabel[0]);
	DDX_Control(pDX, IDC_FILES_DIRS_GROUP5, m_ctlTransLabel[1]);
	DDX_Control(pDX, IDC_FILES_DIRS_GROUP6, m_ctlTransLabel[2]);
	//}}AFX_DATA_MAP
}

BOOL COpenView::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: Modify the Window class or styles here by modifying
	//  the CREATESTRUCT cs
	cs.style &= ~WS_BORDER;
	cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
	return __super::PreCreateWindow(cs);
}

void COpenView::OnInitialUpdate()
{
	if (!IsVista_OrGreater())
	{
		// fallback for XP 
		for (int id : { IDC_OPTIONS, ID_SAVE_PROJECT, IDOK, IDC_SELECT_FILTER, IDC_PATH0_BUTTON, IDC_PATH1_BUTTON, IDC_PATH2_BUTTON })
			SendDlgItemMessage(id, BM_SETSTYLE, BS_PUSHBUTTON, TRUE);
	}

	m_sizeOrig = GetTotalSize();

	I18n::TranslateDialog(m_hWnd);

	if (!LoadImageFromResource(m_image, MAKEINTRESOURCE(IDR_LOGO), _T("IMAGE")))
	{
		// FIXME: LoadImageFromResource() seems to fail when running on Wine 5.0.
		m_image.Create(1, 1, 24, 0);
	}
	if (HWND hSelf = GetSafeHwnd())
	{
		DarkMode::setWindowCtlColorSubclass(hSelf);
		DarkMode::setChildCtrlsSubclassAndThemeEx(hSelf, true, true);
	}

	if (DarkMode::isExperimentalActive())
		WinMergeDarkMode::InvertLightness(m_image);

	__super::OnInitialUpdate();

	// set caption to "swap paths" button
	LOGFONT lf;
	GetDlgItem(IDC_SWAP01_BUTTON)->GetFont()->GetObject(sizeof(lf), &lf);
	lf.lfCharSet = SYMBOL_CHARSET;
	lstrcpy(lf.lfFaceName, _T("Wingdings"));
	m_fontSwapButton.CreateFontIndirect(&lf);
	const int ids[] = { IDC_SWAP01_BUTTON, IDC_SWAP12_BUTTON, IDC_SWAP02_BUTTON };
	for (int i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
	{
		GetDlgItem(ids[i])->SetFont(&m_fontSwapButton);
		SetDlgItemText(ids[i], _T("\xf4"));
	}

	// Recent comparison list, collapsed by default (the view then has its original size). Expanded, it lies
	// between the buttons and the status line, which moves down by the added height.
	m_nRecentComparesHeight = 0;
	m_ctlRecentCompares.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP);
	m_ctlRecentCompares.InsertColumn(0, _("Comparison").c_str());
	m_ctlRecentCompares.InsertColumn(1, _("Command line").c_str());
	const bool bShowRecentCompares = GetOptionsMgr()->GetBool(OPT_SHOW_RECENT_COMPARES);
	CheckDlgButton(IDC_RECENT_COMPARES_SHOW, bShowRecentCompares ? BST_CHECKED : BST_UNCHECKED);

	ShowRecentCompares(bShowRecentCompares);

	COpenDoc* pDoc = GetDocument();
	pDoc->SetTitle(_("Select Files or Folders").c_str());

	m_files = pDoc->m_files;
	m_bRecurse = pDoc->m_bRecurse;
	m_strExt = pDoc->m_strExt;
	m_strUnpackerPipeline = pDoc->m_strUnpackerPipeline;
	m_strPredifferPipeline = pDoc->m_strPredifferPipeline;
	m_strAlignerPipeline = pDoc->m_strAlignerPipeline;
	m_dwFlags[0] = pDoc->m_dwFlags[0];
	m_dwFlags[1] = pDoc->m_dwFlags[1];
	m_dwFlags[2] = pDoc->m_dwFlags[2];

	m_ctlPath[0].SetFileControlStates();
	m_ctlPath[1].SetFileControlStates(true);
	m_ctlPath[2].SetFileControlStates(true);
	m_ctlUnpackerPipeline.SetFileControlStates(true);
	m_ctlPredifferPipeline.SetFileControlStates(true);
	m_ctlAlignerPipeline.SetFileControlStates(true);

	for (int file = 0; file < m_files.GetSize(); file++)
	{
		m_strPath[file] = m_files[file];
		m_ctlPath[file].SetWindowText(m_files[file].c_str());
		m_bReadOnly[file] = (m_dwFlags[file] & FFILEOPEN_READONLY) != 0;
	}

	m_ctlPath[0].AttachSystemImageList();
	m_ctlPath[1].AttachSystemImageList();
	m_ctlPath[2].AttachSystemImageList();
	LoadComboboxStates();

	m_ctlUnpackerPipeline.SetWindowText(m_strUnpackerPipeline.c_str());
	m_ctlPredifferPipeline.SetWindowText(m_strPredifferPipeline.c_str());
	m_ctlAlignerPipeline.SetWindowText(m_strAlignerPipeline.c_str());

	bool bDoUpdateData = true;
	for (auto& strPath : m_strPath)
	{
		if (!strPath.empty())
			bDoUpdateData = false;
	}
	UpdateData(bDoUpdateData);

	CTabCtrl* pCompareTab = static_cast<CTabCtrl*>(GetDlgItem(IDC_COMPARE_TYPE_TAB));
	if (pCompareTab && pCompareTab->GetItemCount() == 0)
	{
		for (const auto& str : { _("Auto"), _("&Text"), _("T&able"), _("&Binary"), _("&Image"), _("&Webpage"), _("&Folder"), _("A&rchive") })
			pCompareTab->InsertItem(pCompareTab->GetItemCount(),
				strutils::strip_hot_key(str).c_str());
	}
	SetCompareTypeTabFromWindowType(GetDocument()->m_nWindowType);

	CTabCtrl* pTab = static_cast<CTabCtrl*>(GetDlgItem(IDC_FILE_PLUGINS_TAB));
	if (pTab && pTab->GetItemCount() == 0)
	{
		pTab->InsertItem(0, _("Unpacker").c_str());
		pTab->InsertItem(1, _("Prediffer").c_str());
		pTab->InsertItem(2, _("Aligner").c_str());
		pTab->SetCurSel(0);
	}

	auto* pGlobalFileFilter = theApp.GetGlobalFileFilter();
	String filterNameOrMask = pGlobalFileFilter->GetMaskOrExpression();
	int ind = m_ctlExt.FindStringExact(0, filterNameOrMask.c_str());
	if (ind != CB_ERR)
		m_ctlExt.SetCurSel(ind);
	else
	{
		ind = m_ctlExt.InsertString(0, filterNameOrMask.c_str());
		if (ind != CB_ERR)
			m_ctlExt.SetCurSel(ind);
		else
			RootLogger::Error(_T("Failed to add string to filters combo list!"));
	}

	COMBOBOXINFO cbi{sizeof(COMBOBOXINFO)};
	GetComboBoxInfo(m_ctlExt.m_hWnd, &cbi);
	m_ctlExtEdit.SubclassWindow(cbi.hwndItem);
	m_ctlExtEdit.m_validator = [this](const CString& text, CString& error) -> bool
		{
			FileFilterHelper fileFilterHelper;
			fileFilterHelper.CloneFrom(theApp.GetGlobalFileFilter());
			fileFilterHelper.SetMaskOrExpression((const tchar_t *)text);
			const bool bError = !fileFilterHelper.GetErrorList().empty();
			if (bError)
			{
				for (const auto* errorItem : fileFilterHelper.GetErrorList())
					error += (FormatFilterErrorSummary(*errorItem) + _T("\r\n")).c_str();
			}
			return !bError;
		};
	m_ctlExtEdit.Validate();
	m_ctlExtEdit.SetCueBanner(strutils::format_string1(_("e.g. %1"), _T("*.txt|fe:Size > 100KB")).c_str());

	if (m_ctlUnpackerPipeline.GetEditCtrl()->GetSafeHwnd())
	{
		m_ctlUnpackerPipelineEdit.SubclassWindow(m_ctlUnpackerPipeline.GetEditCtrl()->m_hWnd);
		m_ctlUnpackerPipelineEdit.m_validator = [this](const CString& text, CString& error) -> bool
			{
				if (text.IsEmpty())
					return true;
				String pipeline = text;
				auto pPluginPipeline = std::make_unique<PackingInfo>(pipeline);
				String errorMessage;
				bool result = pPluginPipeline->Validate(errorMessage);
				error = errorMessage.c_str();
				return result;
			};
		m_ctlUnpackerPipelineEdit.Validate();
		m_ctlUnpackerPipelineEdit.SetCueBanner(strutils::format_string1(_("e.g. %1"), _T("le:toUpper(Line)|SortAscending")).c_str());
	}

	if (m_ctlPredifferPipeline.GetEditCtrl()->GetSafeHwnd())
	{
		m_ctlPredifferPipelineEdit.SubclassWindow(m_ctlPredifferPipeline.GetEditCtrl()->m_hWnd);
		m_ctlPredifferPipelineEdit.m_validator = [this](const CString& text, CString& error) -> bool
			{
				if (text.IsEmpty())
					return true;
				String pipeline = text;
				auto pPluginPipeline = std::make_unique<PrediffingInfo>(pipeline);
				String errorMessage;
				bool result = pPluginPipeline->Validate(errorMessage);
				error = errorMessage.c_str();
				return result;
			};
		m_ctlPredifferPipelineEdit.Validate();
		m_ctlPredifferPipelineEdit.SetCueBanner(strutils::format_string1(_("e.g. %1"), _T("le:toUpper(Line)|IgnoreLeadingLineNumbers")).c_str());
	}

	if (m_ctlAlignerPipeline.GetEditCtrl()->GetSafeHwnd())
	{
		m_ctlAlignerPipelineEdit.SubclassWindow(m_ctlAlignerPipeline.GetEditCtrl()->m_hWnd);
		m_ctlAlignerPipelineEdit.m_validator = [this](const CString& text, CString& error) -> bool
			{
				if (text.IsEmpty())
					return true;
				String pipeline = text;
				auto pPluginPipeline = std::make_unique<AligningInfo>(pipeline);
				String errorMessage;
				bool result = pPluginPipeline->Validate(errorMessage);
				error = errorMessage.c_str();
				return result;
			};
		m_ctlAlignerPipelineEdit.Validate();
		m_ctlAlignerPipelineEdit.SetCueBanner(strutils::format_string1(_("e.g. %1"), _T("le:toUpper(Line)|IgnoreLeadingLineNumbers")).c_str());
	}

	if (!GetOptionsMgr()->GetBool(OPT_VERIFY_OPEN_PATHS))
	{
		EnableDlgItem(IDOK, true);
		EnableDlgItem(IDC_UNPACKER_COMBO, true);
		EnableDlgItem(IDC_SELECT_UNPACKER, true);
	}

	UpdateButtonStates();

	bool bOverwriteRecursive = false;
	if (m_dwFlags[0] & FFILEOPEN_PROJECT || m_dwFlags[1] & FFILEOPEN_PROJECT)
		bOverwriteRecursive = true;
	if (m_dwFlags[0] & FFILEOPEN_CMDLINE || m_dwFlags[1] & FFILEOPEN_CMDLINE)
		bOverwriteRecursive = true;
	if (!bOverwriteRecursive)
		m_bRecurse = GetOptionsMgr()->GetBool(OPT_CMP_INCLUDE_SUBDIRS);

	m_nIgnoreWhite = GetOptionsMgr()->GetInt(OPT_CMP_IGNORE_WHITESPACE);
	m_bIgnoreBlankLines = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_BLANKLINES);
	m_bIgnoreCase = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_CASE);
	m_bIgnoreEol = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_EOL);
	m_bIgnoreNumbers = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_NUMBERS);
	m_bIgnoreCodepage = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_CODEPAGE);
	m_bFilterCommentsLines = GetOptionsMgr()->GetBool(OPT_CMP_FILTER_COMMENTLINES);
	m_bIgnoreMissingTrailingEol = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_MISSING_TRAILING_EOL);
	m_bIgnoreLineBreaks = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_LINE_BREAKS);
	m_nCompareMethod = GetOptionsMgr()->GetInt(OPT_CMP_METHOD);

	UpdateData(FALSE);
	SetStatus(IDS_OPEN_FILESDIRS);

	m_pDropHandler = new DropHandler(std::bind(&COpenView::OnDropFiles, this, std::placeholders::_1));
	RegisterDragDrop(m_hWnd, m_pDropHandler);
}

void COpenView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
	m_bRecurse = GetDocument()->m_bRecurse;

	m_nIgnoreWhite = GetOptionsMgr()->GetInt(OPT_CMP_IGNORE_WHITESPACE);
	m_bIgnoreBlankLines = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_BLANKLINES);
	m_bIgnoreCase = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_CASE);
	m_bIgnoreEol = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_EOL);
	m_bIgnoreNumbers = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_NUMBERS);
	m_bIgnoreCodepage = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_CODEPAGE);
	m_bFilterCommentsLines = GetOptionsMgr()->GetBool(OPT_CMP_FILTER_COMMENTLINES);
	m_bIgnoreMissingTrailingEol = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_MISSING_TRAILING_EOL);
	m_bIgnoreLineBreaks = GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_LINE_BREAKS);
	m_nCompareMethod = GetOptionsMgr()->GetInt(OPT_CMP_METHOD);

	UpdateData(FALSE);
}

// COpenView diagnostics

#ifdef _DEBUG
COpenDoc* COpenView::GetDocument() const // non-debug version is inline
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(COpenDoc)));
	return (COpenDoc*)m_pDocument;
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// COpenView message handlers

void COpenView::OnPaint()
{
	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);

	// Draw the logo image
	CSize size{ m_image.GetWidth(), m_image.GetHeight() };
	CRect rcImage(0, 0, size.cx * GetSystemMetrics(SM_CXSMICON) / 16, size.cy * GetSystemMetrics(SM_CYSMICON) / 16);
	m_image.Draw(dc.m_hDC, rcImage, Gdiplus::InterpolationModeBicubic);
	// And extend it to the Right boundary
	if (!DarkMode::isExperimentalActive())
		dc.PatBlt(rcImage.Width(), 0, rc.Width() - rcImage.Width(), rcImage.Height(), PATCOPY);

	// Draw a line to separate the Status Line
	CPen newPen(PS_SOLID, 1, RGB(208, 208, 208));	// a very light gray
	CPen* oldpen = (CPen*)dc.SelectObject(&newPen);

	CRect rcStatus;
	GetDlgItem(IDC_OPEN_STATUS)->GetWindowRect(&rcStatus);
	ScreenToClient(&rcStatus);
	dc.MoveTo(0, rcStatus.top - 3);
	dc.LineTo(rc.right, rcStatus.top - 3);
	dc.SelectObject(oldpen);

	__super::OnPaint();
}

void COpenView::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
	if (WinMergeDarkMode::IsImmersiveColorSet(lpszSection))
	{
		m_image.Destroy();
		if (!LoadImageFromResource(m_image, MAKEINTRESOURCE(IDR_LOGO), _T("IMAGE")))
		{
			// FIXME: LoadImageFromResource() seems to fail when running on Wine 5.0.
			m_image.Create(1, 1, 24, 0);
		}

		if (HWND hSelf = GetSafeHwnd())
		{
			DarkMode::setWindowCtlColorSubclass(hSelf);
			DarkMode::setChildCtrlsSubclassAndThemeEx(hSelf, true, true);
		}

		if (DarkMode::isExperimentalActive())
		{
			WinMergeDarkMode::InvertLightness(m_image);
		}

		RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE | RDW_ALLCHILDREN);
	}
	__super::OnSettingChange(uFlags, lpszSection);
}

void COpenView::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (::GetCapture() == m_hWnd)
	{
		if (CWnd *const pwndHit = ChildWindowFromPoint(point,
			CWP_SKIPINVISIBLE | CWP_SKIPDISABLED | CWP_SKIPTRANSPARENT))
		{
			switch (int const id1 = pwndHit->GetDlgCtrlID())
			{
			case IDC_PATH0_COMBO:
			case IDC_PATH1_COMBO:
			case IDC_PATH2_COMBO:
				int id2 = 0;
				CWnd *pwndChild = GetFocus();
				if (pwndChild && IsChild(pwndChild) && !pwndHit->IsChild(pwndChild)) do
				{
					id2 = pwndChild->GetDlgCtrlID();
					pwndChild = pwndChild->GetParent();
				} while (pwndChild != this);
				switch (id2)
				{
				case IDC_PATH0_COMBO:
				case IDC_PATH1_COMBO:
				case IDC_PATH2_COMBO:
					String s1, s2;
					GetDlgItemText(id1, s1);
					GetDlgItemText(id2, s2);
					SetDlgItemText(id1, s2);
					SetDlgItemText(id2, s1);
					pwndHit->SetFocus();
					break;
				}
				break;
			}
		}
		ReleaseCapture();
	}
}

void COpenView::OnMouseMove(UINT nFlags, CPoint point)
{
	if (::GetCapture() == m_hWnd)
	{
		if (CWnd *const pwndHit = ChildWindowFromPoint(point,
			CWP_SKIPINVISIBLE | CWP_SKIPDISABLED | CWP_SKIPTRANSPARENT))
		{
			switch (pwndHit->GetDlgCtrlID())
			{
			case IDC_PATH0_COMBO:
			case IDC_PATH1_COMBO:
			case IDC_PATH2_COMBO:
				if (!pwndHit->IsChild(GetFocus()))
				{
					SetCursor(m_hIconRotate);
					break;
				}
				[[fallthrough]];
			default:
				SetCursor(m_hCursorNo);
				break;
			}
		}
	}
}

void COpenView::OnWindowPosChanging(WINDOWPOS* lpwndpos)
{
	if ((lpwndpos->flags & (SWP_NOMOVE | SWP_NOSIZE)) == 0)
	{
		CFrameWnd *const pFrameWnd = GetParentFrame();
		if (pFrameWnd == GetTopLevelFrame()->GetActiveFrame())
		{
			CRect rc;
			pFrameWnd->GetClientRect(&rc);
			lpwndpos->flags |= SWP_FRAMECHANGED | SWP_SHOWWINDOW;
			lpwndpos->cy = GetFormHeight();
			if (lpwndpos->flags & SWP_NOOWNERZORDER)
			{
				lpwndpos->x = rc.right - (lpwndpos->x + lpwndpos->cx);
				lpwndpos->cx = rc.right - 2 * lpwndpos->x;
				lpwndpos->y = (rc.bottom - lpwndpos->cy) / 2;
				if (lpwndpos->y < 0)
					lpwndpos->y = 0;
			}
			else if (pFrameWnd->IsZoomed())
			{
				lpwndpos->cx = rc.Width() * 2 / 3;
				lpwndpos->y = (rc.bottom - lpwndpos->cy) / 2;
				if (lpwndpos->y < 0)
					lpwndpos->y = 0;
			}
			if (lpwndpos->cx > rc.Width())
				lpwndpos->cx = rc.Width();
			if (lpwndpos->cx < m_sizeOrig.cx)
				lpwndpos->cx = m_sizeOrig.cx;
			lpwndpos->x = (rc.right - lpwndpos->cx) / 2;
			if (lpwndpos->x < 0)
				lpwndpos->x = 0;
		}
	}
}

void COpenView::OnWindowPosChanged(WINDOWPOS* lpwndpos)
{
	if (lpwndpos->flags & SWP_FRAMECHANGED)
	{
		CFrameWnd *const pFrameWnd = GetParentFrame();
		if (pFrameWnd == GetTopLevelFrame()->GetActiveFrame())
		{
			if (!pFrameWnd->IsZoomed())
			{
				WINDOWPLACEMENT wp = { sizeof wp };
				pFrameWnd->GetWindowPlacement(&wp);
				CRect rc;
				GetWindowRect(&rc);
				pFrameWnd->CalcWindowRect(&rc, CWnd::adjustOutside);
				wp.rcNormalPosition.right = wp.rcNormalPosition.left + rc.Width();
				wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + rc.Height();
				pFrameWnd->SetWindowPlacement(&wp);
			}
		}
	}
	__super::OnWindowPosChanged(lpwndpos);
}

void COpenView::OnDestroy()
{
	if (m_pDropHandler != nullptr)
		RevokeDragDrop(m_hWnd);

	__super::OnDestroy();
}

/** 
 * @brief Called when "Browse..." button is selected for N path.
 */
void COpenView::OnPathButton(UINT nId)
{
	const int index = nId - IDC_PATH0_BUTTON;
	String s;
	String sfolder;
	UpdateData(TRUE); 

	paths::PATH_EXISTENCE existence = paths::DoesPathExist(m_strPath[index]);
	switch (existence)
	{
	case paths::IS_EXISTING_DIR:
		sfolder = m_strPath[index];
		break;
	case paths::IS_EXISTING_FILE:
		sfolder = paths::GetPathOnly(m_strPath[index]);
		break;
	case paths::DOES_NOT_EXIST:
		if (!m_strPath[index].empty())
			sfolder = paths::GetParentPath(m_strPath[index]);
		break;
	default:
		_RPTF0(_CRT_ERROR, "Invalid return value from paths::DoesPathExist()");
		break;
	}

	const int sel = m_ctlCompareTypeTab.GetCurSel();
	bool bSelected = false;
	if (sel == 6)
		bSelected = SelectFolder(s, sfolder.c_str(), _T(""), GetSafeHwnd());
	else if (sel > 0)
		bSelected = ::SelectFile(GetSafeHwnd(), s, true, sfolder.c_str());
	else
		bSelected = SelectFileOrFolder(GetSafeHwnd(), s, sfolder.c_str());
	if (bSelected)
	{
		m_strPath[index] = s;
		m_strBrowsePath[index] = std::move(s);
		UpdateData(FALSE);
		UpdateButtonStates();
	}	
}

/**
 * @brief Called when clipboard history item is selected from Browse dropdown.
 */
void COpenView::OnSelectClipboardItem(UINT nId)
{
	const int itemIndex = nId - ID_EDITOR_CLIPBOARD_FIRST;
	const int pathIndex = m_nLastDropDownButton - IDC_PATH0_BUTTON;
	if (itemIndex < 0 || static_cast<size_t>(itemIndex) >= m_cachedClipboardItems.size() || pathIndex < 0 || pathIndex >= std::size(m_strPath))
		return;

	// Set the URL to the path field
	m_strPath[pathIndex] = ClipboardHistoryMenu::BuildClipboardItemUrl(m_cachedClipboardItems, itemIndex);
	UpdateData(FALSE);
	UpdateButtonStates();
}

void COpenView::OnSwapButton(int id1, int id2)
{
	String s1, s2;
	GetDlgItemText(id1, s1);
	GetDlgItemText(id2, s2);
	std::swap(s1, s2);
	SetDlgItemText(id1, s1);
	SetDlgItemText(id2, s2);
}

template<int id1, int id2>
void COpenView::OnSwapButton() 
{
	OnSwapButton(id1, id2);
}

void COpenView::OnCompare(UINT nID)
{
	int pathsType; // enum from paths::PATH_EXISTENCE in paths.h
	const String filterPrefix = _("[F] ");
	auto* pGlobalFileFilter = theApp.GetGlobalFileFilter();

	UpdateData(TRUE);
	TrimPaths();

	int nFiles = 0;
	for (auto& strPath : m_strPath)
	{
		if (nFiles >= 1 && strPath.empty())
			break;
		m_files.SetSize(nFiles + 1);
		m_files[nFiles] = strPath;
		m_dwFlags[nFiles] &= ~FFILEOPEN_READONLY;
		m_dwFlags[nFiles] |= m_bReadOnly[nFiles] ? FFILEOPEN_READONLY : 0;
		nFiles++;
	}
	// If left path is a project-file, load it
	String ext;
	paths::SplitFilename(m_strPath[0], nullptr, nullptr, &ext);
	if (nFiles == 1)
	{
		if (strutils::compare_nocase(ext, ProjectFile::PROJECTFILE_EXT) == 0)
		{
			theApp.LoadAndOpenProjectFile(m_strPath[0]);
		}
		else if (!paths::IsDirectory(m_strPath[0]))
		{
			PackingInfo tmpPackingInfo(m_strUnpackerPipeline);
			if (ID_UNPACKERS_FIRST <= nID && nID <= ID_UNPACKERS_LAST)
			{
				tmpPackingInfo.SetPluginPipeline(PluginMenu::GetPluginPipelineByMenuId(&tmpPackingInfo, nID, FileTransform::UnpackerEventNames, ID_UNPACKERS_FIRST));
				const UINT tabID = GetSelectedCompareTypeId();
				nID = (tabID != IDOK) ? tabID : 0;
			}
			PrediffingInfo tmpPrediffingInfo(m_strPredifferPipeline);
			AligningInfo tmpAligningInfo(m_strAlignerPipeline);
			GetMainFrame()->DoSelfCompare(nID, m_strPath[0], nullptr, &tmpPackingInfo, &tmpPrediffingInfo, &tmpAligningInfo);
		}
		return;
	}

	PackingInfo tmpPackingInfo(m_strUnpackerPipeline);
	PrediffingInfo tmpPrediffingInfo(m_strPredifferPipeline);
	AligningInfo tmpAligningInfo(m_strAlignerPipeline);
	{
		Merge7zFormatMergePluginScope scope(&tmpPackingInfo);

		pathsType = paths::GetPairComparability(m_files, IsArchiveFile);

		if (pathsType == paths::DOES_NOT_EXIST &&
			!std::any_of(m_files.begin(), m_files.end(), 
				[](const auto& path) { return paths::IsURL(path) || paths::IsNullDeviceName(path); }))
		{
			I18n::MessageBox(IDS_ERROR_INCOMPARABLE, MB_ICONSTOP);
			return;
		}
	}

	for (int index = 0; index < nFiles; index++)
	{
		// If user has edited path by hand, expand environment variables
		bool bExpand = false;
		if (strutils::compare_nocase(m_strBrowsePath[index], m_files[index]) != 0)
			bExpand = true;

		if (!paths::IsURLorCLSID(m_files[index]))
		{
			m_files[index] = paths::GetLongPath(m_files[index], bExpand);
	
			// Add trailing '\' for directories if its missing
			if (paths::DoesPathExist(m_files[index]) == paths::IS_EXISTING_DIR && !IsArchiveFile(m_files[index]))
				m_files[index] = paths::AddTrailingSlash(m_files[index]);
			m_strPath[index] = m_files[index];
		}
	}

	UpdateData(FALSE);
	KillTimer(IDT_CHECKFILES);
	KillTimer(IDT_RETRY);

	String filter(strutils::trim_ws(m_strExt));

	// If prefix found from start..
	if (filter.substr(0, filterPrefix.length()) == filterPrefix)
	{
		// Remove prefix + space
		filter.erase(0, filterPrefix.length());
	}
	if (filter.empty())
		filter = _T("*.*");
	pGlobalFileFilter->SetMaskOrExpression(filter);
	GetOptionsMgr()->SaveOption(OPT_FILEFILTER_CURRENT, filter);

	m_strExt = filter;
	SetDlgItemText(IDC_EXT_COMBO, m_strExt.c_str());
	SaveComboboxStates();
	GetOptionsMgr()->SaveOption(OPT_CMP_INCLUDE_SUBDIRS, m_bRecurse);
	LoadComboboxStates();

	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_WHITESPACE, m_nIgnoreWhite);
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_BLANKLINES, m_bIgnoreBlankLines);
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_CASE, m_bIgnoreCase);
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_EOL, m_bIgnoreEol);
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_NUMBERS, m_bIgnoreNumbers);
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_CODEPAGE, m_bIgnoreCodepage);
	GetOptionsMgr()->SaveOption(OPT_CMP_FILTER_COMMENTLINES, m_bFilterCommentsLines);
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_MISSING_TRAILING_EOL, m_bIgnoreMissingTrailingEol);
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_LINE_BREAKS, m_bIgnoreLineBreaks);
	GetOptionsMgr()->SaveOption(OPT_CMP_METHOD, m_nCompareMethod);

	COpenDoc *pDoc = GetDocument();
	pDoc->m_files = m_files;
	pDoc->m_bRecurse = m_bRecurse;
	pDoc->m_strExt = m_strExt;
	pDoc->m_strUnpackerPipeline = m_strUnpackerPipeline;
	pDoc->m_strPredifferPipeline = m_strPredifferPipeline;
	pDoc->m_strAlignerPipeline = m_strAlignerPipeline;
	pDoc->m_dwFlags[0] = m_dwFlags[0];
	pDoc->m_dwFlags[1] = m_dwFlags[1];
	pDoc->m_dwFlags[2] = m_dwFlags[2];

	if (GetOptionsMgr()->GetBool(OPT_CLOSE_WITH_OK))
		GetParentFrame()->PostMessage(WM_CLOSE);

	// Copy the values in pDoc as it will be invalid when COpenFrame is closed. 
	PathContext tmpPathContext(pDoc->m_files);
	std::array<fileopenflags_t, 3> dwFlags = pDoc->m_dwFlags;
	bool recurse = pDoc->m_bRecurse;
	std::unique_ptr<CMainFrame::OpenFolderParams> pOpenFolderParams;
	if (!pDoc->m_hiddenItems.empty())
		pOpenFolderParams = std::make_unique<CMainFrame::OpenFolderParams>(recurse, pDoc->m_hiddenItems);
	else
		pOpenFolderParams = std::make_unique<CMainFrame::OpenFolderParams>(recurse);
	if (nID == IDOK)
	{
		GetMainFrame()->DoFileOrFolderOpen(
			&tmpPathContext, dwFlags.data(),
			nullptr, _T(""), nullptr, &tmpPackingInfo, &tmpPrediffingInfo, &tmpAligningInfo, 0, pOpenFolderParams.get());
	}
	else if (ID_UNPACKERS_FIRST <= nID && nID <= ID_UNPACKERS_LAST)
	{
		tmpPackingInfo.SetPluginPipeline(PluginMenu::GetPluginPipelineByMenuId(&tmpPackingInfo, nID, FileTransform::UnpackerEventNames, ID_UNPACKERS_FIRST));
		const UINT tabID = GetSelectedCompareTypeId();
		if (tabID != IDOK)
		{
			GetMainFrame()->DoFileOpen(tabID, &tmpPathContext, dwFlags.data(), nullptr, _T(""), &tmpPackingInfo, &tmpPrediffingInfo, &tmpAligningInfo, pOpenFolderParams.get());
		}
		else
		{
			GetMainFrame()->DoFileOrFolderOpen(
				&tmpPathContext, dwFlags.data(),
				nullptr, _T(""), nullptr, &tmpPackingInfo, &tmpPrediffingInfo, &tmpAligningInfo, 0, pOpenFolderParams.get());
		}
	}
	else if (nID == ID_OPEN_WITH_UNPACKER)
	{
		CSelectPluginDlg dlg(pDoc->m_strUnpackerPipeline, tmpPathContext[0], 
			CSelectPluginDlg::PluginType::Unpacker, false, this);
		if (dlg.DoModal() == IDOK)
		{
			tmpPackingInfo.SetPluginPipeline(dlg.GetPluginPipeline());
			const UINT tabID = GetSelectedCompareTypeId();
			if (tabID != IDOK)
			{
				GetMainFrame()->DoFileOpen(tabID, &tmpPathContext, dwFlags.data(), nullptr, _T(""), &tmpPackingInfo, &tmpPrediffingInfo, &tmpAligningInfo, pOpenFolderParams.get());
			}
			else
			{
				GetMainFrame()->DoFileOrFolderOpen(
					&tmpPathContext, dwFlags.data(),
					nullptr, _T(""), nullptr, &tmpPackingInfo, &tmpPrediffingInfo, &tmpAligningInfo, 0, pOpenFolderParams.get());
			}
		}
	}
	else
	{
		GetMainFrame()->DoFileOpen(nID, &tmpPathContext, dwFlags.data(), nullptr, _T(""), &tmpPackingInfo, &tmpPrediffingInfo, &tmpAligningInfo, pOpenFolderParams.get());
	}
}

void COpenView::OnUpdateCompare(CCmdUI *pCmdUI)
{
	bool bFile = GetDlgItem(IDC_UNPACKER_COMBO)->IsWindowEnabled();
	if (!bFile)
	{
		UpdateData(true);
		PathContext paths = PathContext(std::vector<String>(&m_strPath[0], &m_strPath[m_strPath[2].empty() ? 2 : 3]));
		bFile = std::all_of(paths.begin(), paths.end(), [](const String& path) {
				return paths::DoesPathExist(path) == paths::IS_EXISTING_FILE;
			});
	}
	pCmdUI->Enable(bFile);
}

/** 
 * @brief Called when dialog is closed with "OK".
 *
 * Checks that paths are valid and sets filters.
 */
void COpenView::SetCompareTypeTabFromWindowType(int windowType)
{
	int tabIndex = 0;
	switch (windowType)
	{
	case MergeCmdLineInfo::TEXT:    tabIndex = 1; break;
	case MergeCmdLineInfo::TABLE:   tabIndex = 2; break;
	case MergeCmdLineInfo::BINARY:  tabIndex = 3; break;
	case MergeCmdLineInfo::IMAGE:   tabIndex = 4; break;
	case MergeCmdLineInfo::WEBPAGE: tabIndex = 5; break;
	case MergeCmdLineInfo::FOLDER:
		tabIndex = paths::IsDirectory(m_strPath[0]) ? 6 : 7;
		break;
	default:
		tabIndex = 0;
		break;
	}
	m_ctlCompareTypeTab.SetCurSel(tabIndex);
}

UINT COpenView::GetSelectedCompareTypeId() const
{
	if (const CTabCtrl* pCompareTab = static_cast<const CTabCtrl*>(GetDlgItem(IDC_COMPARE_TYPE_TAB)))
	{
		static const UINT compareIds[] = {
			IDOK,
			ID_MERGE_COMPARE_TEXT,
			ID_MERGE_COMPARE_TABLE,
			ID_MERGE_COMPARE_HEX,
			ID_MERGE_COMPARE_IMAGE,
			ID_MERGE_COMPARE_WEBPAGE,
			IDOK,
			ID_MERGE_COMPARE_FOLDER,
		};
		const int sel = pCompareTab->GetCurSel();
		if (sel >= 0 && sel < static_cast<int>(std::size(compareIds)))
			return compareIds[sel];
	}
	return IDOK;
}

void COpenView::OnOK()
{
	// Enter in the recent comparison list opens the selected comparison instead of the paths above
	if (::GetFocus() == m_ctlRecentCompares.GetSafeHwnd() && m_ctlRecentCompares.GetSelectedCount() > 0)
	{
		OpenRecentCompare(m_ctlRecentCompares.GetNextItem(-1, LVNI_SELECTED));
		return;
	}
	OnCompare(GetSelectedCompareTypeId());
}

/** 
 * @brief Called when dialog is closed via Cancel.
 *
 * Open-dialog is closed when `Cancel` button is selected or the
 * `Esc` key is pressed.  Save combobox states, since user may have
 * removed items from them (with `shift-del`) and doesn't want them 
 * to re-appear.
 * This is *not* called when the program is terminated, even if the 
 * dialog is visible at the time.
 */
void COpenView::OnCancel()
{
	SaveComboboxStates();
	AfxGetMainWnd()->PostMessage(WM_COMMAND, ID_FILE_CLOSE);
}

/** 
 * @brief Called when Open-button for project file is selected.
 */
void COpenView::OnLoadProject()
{
	UpdateData(TRUE);

	String fileName = AskProjectFileName(true);
	if (fileName.empty())
		return;

	ProjectFile project;
	if (!CMergeApp::LoadProjectFile(fileName, project))
		return;
	if (project.Items().size() == 0)
		return;
	PathContext paths;
	ProjectFileItem& projItem = *project.Items().begin();
	bool bRecurse = m_bRecurse;
	projItem.GetPaths(paths, bRecurse);
	if (Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Load, Options::Project::Item::IncludeSubfolders))
		m_bRecurse = bRecurse;
	if (paths.GetSize() < 3)
	{
		m_strPath[0] = paths[0];
		m_strPath[1] = paths[1];
		m_strPath[2].clear();
		m_bReadOnly[0] = projItem.GetLeftReadOnly();
		m_bReadOnly[1] = projItem.GetRightReadOnly();
		m_bReadOnly[2] = false;
	}
	else
	{
		m_strPath[0] = paths[0];
		m_strPath[1] = paths[1];
		m_strPath[2] = paths[2];
		m_bReadOnly[0] = projItem.GetLeftReadOnly();
		m_bReadOnly[1] = projItem.GetMiddleReadOnly();
		m_bReadOnly[2] = projItem.GetRightReadOnly();
	}
	if (Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Load, Options::Project::Item::FileFilter) && projItem.HasFilter())
		m_strExt = projItem.GetFilter();
	if (Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Load, Options::Project::Item::Plugin))
	{
		if (projItem.HasUnpacker())
			m_strUnpackerPipeline = projItem.GetUnpacker();
		if (projItem.HasPrediffer())
			m_strPredifferPipeline = projItem.GetPrediffer();
		if (projItem.HasAligner())
			m_strAlignerPipeline = projItem.GetAligner();
	}

	if (projItem.HasWindowType())
	{
		GetDocument()->m_nWindowType = projItem.GetWindowType();
		SetCompareTypeTabFromWindowType(GetDocument()->m_nWindowType);
	}
	else
	{
		SetCompareTypeTabFromWindowType(MergeCmdLineInfo::AUTOMATIC);
	}
	if (projItem.HasTableDelimiter())
		GetDocument()->m_cTableDelimiter = projItem.GetTableDelimiter();
	if (projItem.HasTableQuote())
		GetDocument()->m_cTableQuote = projItem.GetTableQuote();
	if (projItem.HasTableAllowNewLinesInQuotes())
		GetDocument()->m_bTableAllowNewLinesInQuotes = projItem.GetTableAllowNewLinesInQuotes();

	if (Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Load, Options::Project::Item::CompareOptions))
	{
		if (projItem.HasIgnoreWhite())
			m_nIgnoreWhite = projItem.GetIgnoreWhite();
		if (projItem.HasIgnoreBlankLines())
			m_bIgnoreBlankLines = projItem.GetIgnoreBlankLines();
		if (projItem.HasIgnoreCase())
			m_bIgnoreCase = projItem.GetIgnoreCase();
		if (projItem.HasIgnoreEol())
			m_bIgnoreEol = projItem.GetIgnoreEol();
		if (projItem.HasIgnoreNumbers())
			m_bIgnoreNumbers = projItem.GetIgnoreNumbers();
		if (projItem.HasIgnoreCodepage())
			m_bIgnoreCodepage = projItem.GetIgnoreCodepage();
		if (projItem.HasIgnoreMissingTrailingEol())
			m_bIgnoreMissingTrailingEol = projItem.GetIgnoreMissingTrailingEol();
		if (projItem.HasIgnoreLineBreaks())
			m_bIgnoreLineBreaks = projItem.GetIgnoreLineBreaks();
		if (projItem.HasFilterCommentsLines())
			m_bFilterCommentsLines = projItem.GetFilterCommentsLines();
		if (projItem.HasCompareMethod())
			m_nCompareMethod = projItem.GetCompareMethod();
	}

	if ((Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Load, Options::Project::Item::HiddenItems)) && projItem.HasHiddenItems())
	{
		GetDocument()->m_hiddenItems = projItem.GetHiddenItems();
	}
	UpdateData(FALSE);
	UpdateButtonStates();
	I18n::MessageBox(IDS_PROJFILE_LOAD_SUCCESS, MB_ICONINFORMATION);
}

/** 
 * @brief Called when Save-button for project file is selected.
 */
void COpenView::OnSaveProject()
{
	UpdateData(TRUE);

	String fileName = AskProjectFileName(false);
	if (fileName.empty())
		return;

	ProjectFile project;
	ProjectFileItem projItem;

	bool bSaveFileFilter = Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Save, Options::Project::Item::FileFilter);
	bool bSaveIncludeSubfolders = Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Save, Options::Project::Item::IncludeSubfolders);
	bool bSavePlugin = Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Save, Options::Project::Item::Plugin);
	bool bSaveCompareOptions = Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Save, Options::Project::Item::CompareOptions);
	bool bSaveHiddenItems = Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Save, Options::Project::Item::HiddenItems);

	projItem.SetSaveFilter(bSaveFileFilter);
	projItem.SetSaveSubfolders(bSaveIncludeSubfolders);
	projItem.SetSaveUnpacker(bSavePlugin);
	projItem.SetSavePrediffer(bSavePlugin);
	projItem.SetSaveAligner(bSavePlugin);
	projItem.SetSaveIgnoreWhite(bSaveCompareOptions);
	projItem.SetSaveIgnoreBlankLines(bSaveCompareOptions);
	projItem.SetSaveIgnoreCase(bSaveCompareOptions);
	projItem.SetSaveIgnoreEol(bSaveCompareOptions);
	projItem.SetSaveIgnoreNumbers(bSaveCompareOptions);
	projItem.SetSaveIgnoreCodepage(bSaveCompareOptions);
	projItem.SetSaveIgnoreMissingTrailingEol(bSaveCompareOptions);
	projItem.SetSaveIgnoreBreakLines(bSaveCompareOptions);
	projItem.SetSaveFilterCommentsLines(bSaveCompareOptions);
	projItem.SetSaveCompareMethod(bSaveCompareOptions);
	projItem.SetSaveHiddenItems(bSaveHiddenItems);

	if (!m_strPath[0].empty())
		projItem.SetLeft(m_strPath[0], &m_bReadOnly[0]);
	if (!GetDocument()->m_strDesc[0].empty())
		projItem.SetLeftDesc(GetDocument()->m_strDesc[0]);
	if (m_strPath[2].empty())
	{
		if (!m_strPath[1].empty())
			projItem.SetRight(m_strPath[1], &m_bReadOnly[1]);
		if (!GetDocument()->m_strDesc[1].empty())
			projItem.SetRightDesc(GetDocument()->m_strDesc[1]);
	}
	else
	{
		if (!m_strPath[1].empty())
			projItem.SetMiddle(m_strPath[1], &m_bReadOnly[1]);
		if (!m_strPath[2].empty())
			projItem.SetRight(m_strPath[2], &m_bReadOnly[2]);
		if (!GetDocument()->m_strDesc[1].empty())
			projItem.SetMiddleDesc(GetDocument()->m_strDesc[1]);
		if (!GetDocument()->m_strDesc[2].empty())
			projItem.SetRightDesc(GetDocument()->m_strDesc[2]);
	}
	if (bSaveFileFilter && !m_strExt.empty())
	{
		// Remove possbile prefix from the filter name
		String prefix = _T("[F] ");
		String strExt = m_strExt;
		size_t ind = strExt.find(prefix, 0);
		if (ind == 0)
		{
			strExt.erase(0, prefix.length());
		}
		strExt = strutils::trim_ws_begin(strExt);
		projItem.SetFilter(strExt);
	}
	if (bSaveIncludeSubfolders)
		projItem.SetSubfolders(m_bRecurse);
	if (bSavePlugin)
	{
		if (!m_strUnpackerPipeline.empty())
			projItem.SetUnpacker(m_strUnpackerPipeline);
		if (!m_strPredifferPipeline.empty())
			projItem.SetPrediffer(m_strPredifferPipeline);
		if (!m_strAlignerPipeline.empty())
			projItem.SetAligner(m_strAlignerPipeline);
	}
	static const int tabToWindowType[] = {
		-1,
		MergeCmdLineInfo::TEXT,
		MergeCmdLineInfo::TABLE,
		MergeCmdLineInfo::BINARY,
		MergeCmdLineInfo::IMAGE,
		MergeCmdLineInfo::WEBPAGE,
		MergeCmdLineInfo::FOLDER,
		MergeCmdLineInfo::FOLDER,
	};
	const int sel = m_ctlCompareTypeTab.GetCurSel();
	const int windowType = (sel > 0 && sel < static_cast<int>(std::size(tabToWindowType)))
		? tabToWindowType[sel]
		: GetDocument()->m_nWindowType;
	if (windowType != -1)
		projItem.SetWindowType(windowType);
	if (GetDocument()->m_nWindowType == 2 /* table */)
	{
		projItem.SetTableDelimiter(GetDocument()->m_cTableDelimiter);
		projItem.SetTableQuote(GetDocument()->m_cTableQuote);
		projItem.SetTableAllowNewLinesInQuotes(GetDocument()->m_bTableAllowNewLinesInQuotes);
	}

	if (bSaveCompareOptions)
	{
		projItem.SetIgnoreWhite(m_nIgnoreWhite);
		projItem.SetIgnoreBlankLines(m_bIgnoreBlankLines);
		projItem.SetIgnoreCase(m_bIgnoreCase);
		projItem.SetIgnoreEol(m_bIgnoreEol);
		projItem.SetIgnoreNumbers(m_bIgnoreNumbers);
		projItem.SetIgnoreCodepage(m_bIgnoreCodepage);
		projItem.SetIgnoreMissingTrailingEol(m_bIgnoreMissingTrailingEol);
		projItem.SetIgnoreLineBreaks(m_bIgnoreLineBreaks);
		projItem.SetFilterCommentsLines(m_bFilterCommentsLines);
		projItem.SetCompareMethod(m_nCompareMethod);
	}

	if (bSaveHiddenItems)
		projItem.SetHiddenItems(GetDocument()->m_hiddenItems);

	project.Items().push_back(projItem);

	if (!CMergeApp::SaveProjectFile(fileName, project))
		return;

	I18n::MessageBox(IDS_PROJFILE_SAVE_SUCCESS, MB_ICONINFORMATION);
}

void COpenView::DropDown(NMHDR* pNMHDR, LRESULT* pResult, UINT nID, UINT nPopupID)
{
	CRect rcButton;
	GetDlgItem(nID)->GetWindowRect(&rcButton);
	BCMenu menu;
	VERIFY(menu.LoadMenu(nPopupID));
	I18n::TranslateMenu(menu.m_hMenu);
	CMenu* pPopup = menu.GetSubMenu(0);
	if (pPopup != nullptr)
	{
		// For Browse buttons, populate with clipboard history
		if (nPopupID == IDR_POPUP_BROWSE)
		{
			// Remember which button was clicked for OnSelectClipboardItem
			m_nLastDropDownButton = nID;

			pPopup->RemoveMenu(0, MF_BYPOSITION); // Remove dummy item from resource

			// Get clipboard history items
			constexpr unsigned MAX_HISTORY_ITEMS = 15;
			m_cachedClipboardItems = ClipboardHistory::GetItems(MAX_HISTORY_ITEMS);
			ClipboardHistoryMenu::PopulateMenu(pPopup, m_cachedClipboardItems, ID_EDITOR_CLIPBOARD_FIRST, ID_EDITOR_CLIPBOARD_LAST);
		}
		else if (nID == IDOK)
		{
			CTabCtrl* pCompareTab = static_cast<CTabCtrl*>(GetDlgItem(IDC_COMPARE_TYPE_TAB));
			if (pCompareTab && pCompareTab->GetCurSel() > 0)
			{
				for (UINT id : { ID_MERGE_COMPARE_TEXT, ID_MERGE_COMPARE_TABLE, ID_MERGE_COMPARE_HEX,
					ID_MERGE_COMPARE_IMAGE, ID_MERGE_COMPARE_WEBPAGE, ID_MERGE_COMPARE_FOLDER })
				{
					pPopup->DeleteMenu(id, MF_BYCOMMAND);
				}
			}
			if (GetDlgItem(IDC_UNPACKER_COMBO)->IsWindowEnabled())
			{
				UpdateData(TRUE);
				String tmpPath[3];
				for (int i = 0; i < 3; i++)
					tmpPath[i] = m_strPath[i].empty() ? _T("|.|") : m_strPath[i];
				String filteredFilenames = strutils::join(std::begin(tmpPath), std::end(tmpPath), _T("|"));
				PluginMenu::AppendPluginMenus(pPopup, nullptr, filteredFilenames, FileTransform::UnpackerEventNames, 
					PluginMenu::AddAllMenu|PluginMenu::AddSelectMenu, ID_UNPACKERS_FIRST);
			}
			if (pPopup->GetMenuItemCount() > 0 && (pPopup->GetMenuState(0, MF_BYPOSITION) & MF_SEPARATOR) != 0)
			{
				pPopup->DeleteMenu(0, MF_BYPOSITION);
			}
		}
		if (pPopup->GetMenuItemCount() > 0)
		{
			pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON,
				rcButton.left, rcButton.bottom, GetMainFrame());
		}
	}
	*pResult = 0;
}

template<UINT id, UINT popupid>
void COpenView::OnDropDown(NMHDR *pNMHDR, LRESULT *pResult)
{
	DropDown(pNMHDR, pResult, id, popupid);
}

void COpenView::OnSelectFilterDropDown(NMHDR *pNMHDR, LRESULT *pResult)
{
	UpdateData(TRUE);
	CRect rc;
	GetDlgItem(IDC_SELECT_FILTER)->GetWindowRect(&rc);
	const std::optional<String> filter = m_menu.ShowMenu(m_strExt, rc.left, rc.bottom, this);
	if (filter.has_value())
	{
		m_strExt = *filter;
		UpdateData(FALSE);
		m_ctlExtEdit.OnEnChange();
	}
}

/** 
 * @brief Allow user to select a file to open/save.
 */
String COpenView::AskProjectFileName(bool bOpen)
{
	// get the default projects path
	String strProjectFileName;
	String strProjectPath = GetOptionsMgr()->GetString(OPT_PROJECTS_PATH);

	if (!::SelectFile(GetSafeHwnd(), strProjectFileName, bOpen, strProjectPath.c_str(),
			_T(""), _("WinMerge Project Files (*.WinMerge)|*.WinMerge||"), _T(".WinMerge")))
		return _T("");

	if (strProjectFileName.empty())
		return _T("");

	// get the path part from the filename
	strProjectPath = paths::GetParentPath(strProjectFileName);
	// store this as the new project path
	GetOptionsMgr()->SaveOption(OPT_PROJECTS_PATH, strProjectPath);
	return strProjectFileName;
}

/** 
 * @brief Load File- and filter-combobox states.
 */
void COpenView::LoadComboboxStates()
{
	m_ctlPath[0].LoadState(_T("Files\\Left"));
	m_ctlPath[1].LoadState(_T("Files\\Right"));
	m_ctlPath[2].LoadState(_T("Files\\Option"));
	m_ctlExt.LoadState(_T("Files\\Ext"));
	m_ctlUnpackerPipeline.LoadState(_T("Files\\Unpacker"));
	m_ctlPredifferPipeline.LoadState(_T("Files\\Prediffer"));
	m_ctlAlignerPipeline.LoadState(_T("Files\\Aligner"));
}

/** 
 * @brief Save File- and filter-combobox states.
 */
void COpenView::SaveComboboxStates()
{
	m_ctlPath[0].SaveState(_T("Files\\Left"));
	m_ctlPath[1].SaveState(_T("Files\\Right"));
	m_ctlPath[2].SaveState(_T("Files\\Option"));
	m_ctlExt.SaveState(_T("Files\\Ext"));
	m_ctlUnpackerPipeline.SaveState(_T("Files\\Unpacker"));
	m_ctlPredifferPipeline.SaveState(_T("Files\\Prediffer"));
	m_ctlAlignerPipeline.SaveState(_T("Files\\Aligner"));
}

struct UpdateButtonStatesThreadParams
{
	HWND m_hWnd = nullptr;
	PathContext m_paths;
	bool m_bFolderOnly = false;
	bool m_bArchiveOnly = false;
};

static UINT UpdateButtonStatesThread(LPVOID lpParam)
{
	if (FAILED(CoInitialize(nullptr)))
		return 0;

	{
	CAssureScriptsForThread scriptsForRescan(new MergeAppCOMClass());
	MSG msg;
	BOOL bRet;
	while( (bRet = GetMessage( &msg, nullptr, 0, 0 )) != 0)
	{
		if (bRet == -1)
			break;
		if (msg.message != WM_USER + 2)
			continue;

		bool bIsaFolderCompare = true;
		bool bIsaFileCompare = true;
		bool bInvalid[3] = {false, false, false};
		bool bIsArchiveFile[3] = {false, false, false};
		paths::PATH_EXISTENCE pathType[3] = {paths::DOES_NOT_EXIST, paths::DOES_NOT_EXIST, paths::DOES_NOT_EXIST};
		int iStatusMsgId = IDS_OPEN_FILESDIRS;

		UpdateButtonStatesThreadParams *pParams = reinterpret_cast<UpdateButtonStatesThreadParams *>(msg.wParam);
		PathContext paths = pParams->m_paths;
		HWND hWnd = pParams->m_hWnd;
		const bool bFolderOnly = pParams->m_bFolderOnly;
		const bool bArchiveOnly = pParams->m_bArchiveOnly;
		delete pParams;

		// Check if we have project file as left side path
		bool bProject = false;
		String ext;
		paths::SplitFilename(paths[0], nullptr, nullptr, &ext);
		if (paths[1].empty() && strutils::compare_nocase(ext, ProjectFile::PROJECTFILE_EXT) == 0)
			bProject = true;

		if (!bProject)
		{
			for (int i = 0; i < paths.GetSize(); ++i)
			{
				pathType[i] = paths::DoesPathExist(paths[i]);
				bIsArchiveFile[i] = IsArchiveFile(paths[i]);
				if (pathType[i] == paths::DOES_NOT_EXIST)
				{
					if (paths::IsURL(paths[i]) || paths::IsNullDeviceName(paths[i]))
						pathType[i] = paths::IS_EXISTING_FILE;
					else
					{
						if (bIsArchiveFile[i])
							pathType[i] = paths::IS_EXISTING_FILE;
						else
							bInvalid[i] = true;
					}
				}
			}
		}

		// Enable buttons as appropriate
		if (GetOptionsMgr()->GetBool(OPT_VERIFY_OPEN_PATHS))
		{
			paths::PATH_EXISTENCE pathsType = pathType[0];

			if (paths.GetSize() <= 2)
			{
				if (bInvalid[0] && bInvalid[1])
					iStatusMsgId = IDS_OPEN_BOTHINVALID;
				else if (bInvalid[0])
					iStatusMsgId = IDS_OPEN_LEFTINVALID;
				else if (bInvalid[1])
				{
					if (pathType[0] == paths::IS_EXISTING_FILE && (paths.GetSize() == 1 || paths[1].empty()))
						iStatusMsgId = IDS_OPEN_FILESDIRS;
					else
						iStatusMsgId = IDS_OPEN_RIGHTINVALID2;
				}
				else if (!bInvalid[0] && !bInvalid[1])
				{
					if (pathType[0] != pathType[1])
					{
						if ((pathType[0] == paths::IS_EXISTING_DIR && bIsArchiveFile[1]) ||
						    (pathType[1] == paths::IS_EXISTING_DIR && bIsArchiveFile[0]))
							iStatusMsgId = IDS_OPEN_FILESDIRS;
						else
							iStatusMsgId = IDS_OPEN_MISMATCH;
					}
					else
						iStatusMsgId = IDS_OPEN_FILESDIRS;
				}
			}
			else
			{
				if (bInvalid[0] && bInvalid[1] && bInvalid[2])
					iStatusMsgId = IDS_OPEN_ALLINVALID;
				else if (!bInvalid[0] && bInvalid[1] && bInvalid[2])
					iStatusMsgId = IDS_OPEN_MIDDLERIGHTINVALID;
				else if (bInvalid[0] && !bInvalid[1] && bInvalid[2])
					iStatusMsgId = IDS_OPEN_LEFTRIGHTINVALID;
				else if (!bInvalid[0] && !bInvalid[1] && bInvalid[2])
					iStatusMsgId = IDS_OPEN_RIGHTINVALID3;
				else if (bInvalid[0] && bInvalid[1] && !bInvalid[2])
					iStatusMsgId = IDS_OPEN_LEFTMIDDLEINVALID;
				else if (!bInvalid[0] && bInvalid[1] && !bInvalid[2])
					iStatusMsgId = IDS_OPEN_MIDDLEINVALID;
				else if (bInvalid[0] && !bInvalid[1] && !bInvalid[2])
					iStatusMsgId = IDS_OPEN_LEFTINVALID;
				else if (!bInvalid[0] && !bInvalid[1] && !bInvalid[2])
				{
					if (pathType[0] != pathType[1] || pathType[0] != pathType[2])
					{
						bool bMatch = [&]() {
							for (int i = 0; i < 3; ++i)
							{
								if (pathType[i] != paths::IS_EXISTING_DIR && !bIsArchiveFile[i])
									return false;
							}
							return true;
						}();
						if (bMatch)
							iStatusMsgId = IDS_OPEN_FILESDIRS;
						else
							iStatusMsgId = IDS_OPEN_MISMATCH;
					}
					else
						iStatusMsgId = IDS_OPEN_FILESDIRS;
				}
			}
			bIsaFileCompare = false;
			bIsaFolderCompare = false;
			for (int i = 0; i < paths.GetSize(); i++)
			{
				if (pathType[i] == paths::IS_EXISTING_FILE)
					bIsaFileCompare = true;
				if (pathType[i] == paths::IS_EXISTING_DIR || bIsArchiveFile[i])
					bIsaFolderCompare = true;
			}
			// Both will be `false` if incompatibilities or something is missing
			// Both will end up `true` if file validity isn't being checked
		}

		if (bFolderOnly)
		{
			bIsaFileCompare = false;
			for (int i = 0; i < paths.GetSize(); i++)
			{
				if (pathType[i] != paths::IS_EXISTING_DIR)
					bIsaFolderCompare = false;
			}
		}
		else if (bArchiveOnly)
		{
			bIsaFileCompare = false;
			for (int i = 0; i < paths.GetSize(); i++)
			{
				if (!bIsArchiveFile[i])
					bIsaFolderCompare = false;
			}
		}

		PostMessage(hWnd, WM_USER + 1, MAKEWPARAM(bIsaFolderCompare, bIsaFileCompare), MAKELPARAM(iStatusMsgId, bProject)); 
	}
	}

	CoUninitialize();

	return 0;
}

/**
 * @brief Update any resources necessary after a GUI language change
 */
void COpenView::UpdateResources()
{
	theApp.m_pLangDlg->RetranslateDialog(m_hWnd, MAKEINTRESOURCE(IDD_OPEN));
}

/** 
 * @brief Enable/disable components based on validity of paths.
 */
void COpenView::UpdateButtonStates()
{
	UpdateData(TRUE); // load member variables from screen
	KillTimer(IDT_CHECKFILES);
	TrimPaths();
	
	if (m_pUpdateButtonStatusThread == nullptr)
	{
		m_pUpdateButtonStatusThread = AfxBeginThread(
			UpdateButtonStatesThread, nullptr, THREAD_PRIORITY_NORMAL, 0, CREATE_SUSPENDED);
		m_pUpdateButtonStatusThread->m_bAutoDelete = FALSE;
		m_pUpdateButtonStatusThread->ResumeThread();
		while (PostThreadMessage(m_pUpdateButtonStatusThread->m_nThreadID, WM_NULL, 0, 0) == FALSE)
			Sleep(1);
	}

	UpdateButtonStatesThreadParams *pParams = new UpdateButtonStatesThreadParams;
	pParams->m_hWnd = this->m_hWnd;
	pParams->m_paths = PathContext(std::vector<String>(&m_strPath[0], &m_strPath[m_strPath[2].empty() ? 2 : 3]));
	const int sel = m_ctlCompareTypeTab.GetCurSel();
	pParams->m_bFolderOnly = (sel == 6);
	pParams->m_bArchiveOnly = (sel == 7);

	PostThreadMessage(m_pUpdateButtonStatusThread->m_nThreadID, WM_USER + 2, (WPARAM)pParams, 0);
}

void COpenView::TerminateThreadIfRunning()
{
	if (m_pUpdateButtonStatusThread == nullptr)
		return;

	PostThreadMessage(m_pUpdateButtonStatusThread->m_nThreadID, WM_QUIT, 0, 0);
	DWORD dwResult = WaitForSingleObject(m_pUpdateButtonStatusThread->m_hThread, 100);
	if (dwResult != WAIT_OBJECT_0)
		theApp.AddZombieThread(m_pUpdateButtonStatusThread);
	else
		delete m_pUpdateButtonStatusThread;
	m_pUpdateButtonStatusThread = nullptr;
}

/**
 * @brief Called when user changes selection in left/middle/right path's combo box.
 */
void COpenView::OnSelchangePathCombo(UINT nId) 
{
	const int index = nId - IDC_PATH0_COMBO;
	int sel = m_ctlPath[index].GetCurSel();
	if (sel != CB_ERR)
	{
		CString cstrPath;
		m_ctlPath[index].GetLBText(sel, cstrPath);
		m_strPath[index] = cstrPath;
		m_ctlPath[index].SetWindowText(cstrPath);
		UpdateData(TRUE);
	}
	UpdateButtonStates();
}

void COpenView::OnSetfocusPathCombo(UINT id, NMHDR *pNMHDR, LRESULT *pResult) 
{
	if (!m_bAutoCompleteReady[id - IDC_PATH0_COMBO])
	{
		// Set before SetAutoComplete: a CBEN_BEGINEDIT for the same combo that arrives while SHAutoComplete is still
		// running must not call SHAutoComplete on the same edit again. The second call cleans up the object of the
		// first call, and the first call then fails with an access violation in shell32 CAutoComplete::Init.
		m_bAutoCompleteReady[id - IDC_PATH0_COMBO] = true;
		int nSource = GetOptionsMgr()->GetInt(OPT_AUTO_COMPLETE_SOURCE);
		if (nSource > 0)
			m_ctlPath[id - IDC_PATH0_COMBO].SetAutoComplete(nSource);
	}
	*pResult = 0;
}

void COpenView::OnDragBeginPathCombo(UINT id, NMHDR *pNMHDR, LRESULT *pResult)
{
	m_ctlPath[id - IDC_PATH0_COMBO].SetFocus();
	SetCapture();
	*pResult = 0;
}

/**
 * @brief Called every time paths are edited.
 */
void COpenView::OnEditEvent(UINT nID)
{
	const int N = nID - IDC_PATH0_COMBO;
	if (CEdit *const edit = m_ctlPath[N].GetEditCtrl())
	{
		int const len = edit->GetWindowTextLength();
		if (edit->GetSel() == MAKEWPARAM(len, len))
		{
			CString text;
			edit->GetWindowText(text);
			// Remove any double quotes
			text.Remove('"');
			if (text.GetLength() != len)
			{
				edit->SetSel(0, len);
				edit->ReplaceSel(text);
			}
		}
	}
	// (Re)start timer to path validity check delay
	// If timer starting fails, update buttonstates immediately
	if (!SetTimer(IDT_CHECKFILES, CHECKFILES_TIMEOUT, nullptr))
		UpdateButtonStates();
}

void COpenView::OnSelchangePlugin(UINT nID)
{
	CValidatingEdit* edit = nullptr;
	switch (nID)
	{
	case IDC_UNPACKER_COMBO: edit = &m_ctlUnpackerPipelineEdit; break;
	case IDC_PREDIFFER_COMBO: edit = &m_ctlPredifferPipelineEdit; break;
	case IDC_ALIGNER_COMBO: edit = &m_ctlAlignerPipelineEdit; break;
	default: return;
	}
	edit->OnEnChange();
}

/**
 * @brief Handle timer events.
 * Checks if paths are valid and sets control states accordingly.
 * @param [in] nIDEvent Timer ID that fired.
 */
void COpenView::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == IDT_CHECKFILES || nIDEvent == IDT_RETRY)
		UpdateButtonStates();

	__super::OnTimer(nIDEvent);
}

/**
 * @brief Called when users selects plugin browse button.
 */
void COpenView::OnSelectPlugin(UINT nID)
{
	paths::PATH_EXISTENCE pathsType;
	UpdateData(TRUE);

	int nFiles = 0;
	for (auto& strPath: m_strPath)
	{
		if (nFiles == 2 && strPath.empty())
			break;
		m_files.SetSize(nFiles + 1);
		m_files[nFiles] = strPath;
		nFiles++;
	}
	PathContext tmpFiles = m_files;
	if (tmpFiles.GetSize() == 2 && tmpFiles[1].empty())
		tmpFiles[1] = tmpFiles[0];
	pathsType = paths::GetPairComparability(tmpFiles, IsArchiveFile);

	if (pathsType == paths::IS_EXISTING_DIR || (pathsType == paths::DOES_NOT_EXIST &&
		!std::any_of(m_files.begin(), m_files.end(), [](const auto& path) { return paths::IsURL(path); })))
		return;

	// let the user select a handler
	CSelectPluginDlg::PluginType pluginType = CSelectPluginDlg::PluginType::Unpacker;
	String pluginPipeline = m_strUnpackerPipeline;
	if (nID == IDC_SELECT_PREDIFFER)
	{
		pluginType = CSelectPluginDlg::PluginType::Prediffer;
		pluginPipeline = m_strPredifferPipeline;
	}
	else if (nID == IDC_SELECT_ALIGNER)
	{
		pluginType = CSelectPluginDlg::PluginType::Aligner;
		pluginPipeline = m_strAlignerPipeline;
	}
	CSelectPluginDlg dlg(pluginPipeline, m_files[0], pluginType, false, this);
	if (dlg.DoModal() == IDOK)
	{
		int nID2 = 0;
		if (nID == IDC_SELECT_UNPACKER)
		{
			m_strUnpackerPipeline = dlg.GetPluginPipeline();
			nID2 = IDC_UNPACKER_COMBO;
		}
		else if (nID == IDC_SELECT_PREDIFFER)
		{
			m_strPredifferPipeline = dlg.GetPluginPipeline();
			nID2 = IDC_PREDIFFER_COMBO;
		}
		else
		{
			m_strAlignerPipeline = dlg.GetPluginPipeline();
			nID2 = IDC_ALIGNER_COMBO;
		}
		UpdateData(FALSE);
		OnSelchangePlugin(nID2);
	}
}

LRESULT COpenView::OnUpdateStatus(WPARAM wParam, LPARAM lParam)
{
	const bool bIsaFolderCompare = LOWORD(wParam) != 0;
	const bool bIsaFileCompare = HIWORD(wParam) != 0;
	const bool bProject = HIWORD(lParam) != 0;
	const int iStatusMsgId = LOWORD(lParam);

	const int sel = m_ctlCompareTypeTab.GetCurSel();
	const bool bFolderTab = (sel == 6);
	const bool bArchiveTab = (sel == 7);
	const bool bFolderOrArchiveTab = (bFolderTab || bArchiveTab);
	const bool bEnablePlugins = bIsaFileCompare && !bFolderTab;

	bool bCanCompare = false;
	if (sel == 0)
		bCanCompare = bIsaFolderCompare || bIsaFileCompare || bProject;
	else if (bFolderOrArchiveTab)
		bCanCompare = bIsaFolderCompare;
	else
		bCanCompare = bIsaFileCompare;

	EnableDlgItem(IDOK, bCanCompare);
	EnableDlgItem(IDC_FILE_PLUGINS_TAB, bEnablePlugins);

	if (GetOptionsMgr()->GetBool(OPT_VERIFY_OPEN_PATHS))
	{
		UpdatePluginTabControls();

		for (auto nID : {
			IDC_FILES_DIRS_GROUP4, IDC_UNPACKER_COMBO, IDC_SELECT_UNPACKER,
			IDC_FILES_DIRS_GROUP5, IDC_PREDIFFER_COMBO, IDC_SELECT_PREDIFFER,
			IDC_FILES_DIRS_GROUP6, IDC_ALIGNER_COMBO, IDC_SELECT_ALIGNER })
		{
			EnableDlgItem(nID, bEnablePlugins);
		}

		for (auto nID : { IDC_FILES_DIRS_GROUP3, IDC_EXT_COMBO, IDC_SELECT_FILTER, IDC_RECURS_CHECK })
		{
			EnableDlgItem(nID, bIsaFolderCompare || bFolderOrArchiveTab);
		}
	}
	
	SetStatus(iStatusMsgId);

	if (iStatusMsgId != IDS_OPEN_FILESDIRS && m_retryCount <= RETRY_MAX)
	{
		if (m_retryCount == 0)
			SetTimer(IDT_RETRY, CHECKFILES_TIMEOUT, nullptr);
		m_retryCount++;
	}
	else
	{
		KillTimer(IDT_RETRY);
		m_retryCount = 0;
	}
	return 0;
}

/**
 * @brief Sets the path status text.
 * The open dialog shows a status text of selected paths. This function
 * is used to set that status text.
 * @param [in] msgID Resource ID of status text to set.
 */
void COpenView::SetStatus(UINT msgID)
{
	String msg = I18n::LoadString(msgID);
	SetDlgItemText(IDC_OPEN_STATUS, msg);
}

void COpenView::OnExtEditChange()
{
	m_ctlExtEdit.OnEnChange();
}

/** 
 * @brief Called when "Select..." button for filters is selected.
 */
void COpenView::OnSelectFilter()
{
	String curFilter;
	auto* pGlobalFileFilter = theApp.GetGlobalFileFilter();

	GetDlgItemText(IDC_EXT_COMBO, curFilter);
	curFilter = strutils::trim_ws(curFilter);


	GetMainFrame()->SelectFilter();
	
	String filterNameOrMask = pGlobalFileFilter->GetMaskOrExpression();
	// If we had filter chosen and now has mask we can overwrite filter
	if (curFilter != filterNameOrMask)
	{
		SetDlgItemText(IDC_EXT_COMBO, filterNameOrMask);
		m_ctlExtEdit.OnEnChange();
	}
}

void COpenView::OnOptions()
{
	GetMainFrame()->PostMessage(WM_COMMAND, ID_OPTIONS);
}

/**
 * @brief Set "Whitespaces" setting.
 * @param [in] nID Menu ID of the selected item
 */
void COpenView::OnDiffWhitespace(UINT nID)
{
	assert(nID >= ID_PROJECT_DIFF_OPTIONS_WHITESPACE_COMPARE && nID <= ID_PROJECT_DIFF_OPTIONS_WHITESPACE_IGNOREALL);

	m_nIgnoreWhite = nID - ID_PROJECT_DIFF_OPTIONS_WHITESPACE_COMPARE;
}

/**
 * @brief Update "Whitespaces" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffWhitespace(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio((pCmdUI->m_nID - ID_PROJECT_DIFF_OPTIONS_WHITESPACE_COMPARE) == static_cast<UINT>(m_nIgnoreWhite));
}

/**
 * @brief Toggle "Ignore blank lines" setting.
 */
void COpenView::OnDiffIgnoreBlankLines()
{
	m_bIgnoreBlankLines = !m_bIgnoreBlankLines;
}

/**
 * @brief Update "Ignore blank lines" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffIgnoreBlankLines(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bIgnoreBlankLines);
}

/**
 * @brief Toggle "Ignore case" setting.
 */
void COpenView::OnDiffIgnoreCase()
{
	m_bIgnoreCase = !m_bIgnoreCase;
}

/**
 * @brief Update "Ignore case" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffIgnoreCase(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bIgnoreCase);
}

/**
 * @brief Toggle "Ignore carriage return differences" setting.
 */
void COpenView::OnDiffIgnoreEOL()
{
	m_bIgnoreEol = !m_bIgnoreEol;
}

/**
 * @brief Update "Ignore carriage return differences" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffIgnoreEOL(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bIgnoreEol);
}

/**
 * @brief Toggle "Ignore numbers" setting.
 */
void COpenView::OnDiffIgnoreNumbers()
{
	m_bIgnoreNumbers = !m_bIgnoreNumbers;
}

/**
 * @brief Update "Ignore numbers" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffIgnoreNumbers(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bIgnoreNumbers);
}

/**
 * @brief Toggle "Ignore codepage differences" setting.
 */
void COpenView::OnDiffIgnoreCP()
{
	m_bIgnoreCodepage = !m_bIgnoreCodepage;
}

/**
 * @brief Update "Ignore codepage differences" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffIgnoreCP(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bIgnoreCodepage);
}

/**
 * @brief Toggle "Ignore comment differences" setting.
 */
void COpenView::OnDiffIgnoreComments()
{
	m_bFilterCommentsLines = !m_bFilterCommentsLines;
}

/**
 * @brief Update "Ignore comment differences" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffIgnoreComments(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bFilterCommentsLines);
}

/**
 * @brief Toggle "Ignore missing trailing EOL" setting.
 */
void COpenView::OnDiffIgnoreMissingTrailingEol()
{
	m_bIgnoreMissingTrailingEol = !m_bIgnoreMissingTrailingEol;
}

/**
 * @brief Update "Ignore missing trailing EOL" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffIgnoreMissingTrailingEol(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bIgnoreMissingTrailingEol);
}

/**
 * @brief Toggle "Ignore line breaks (treat as spaces)" setting.
 */
void COpenView::OnDiffIgnoreLineBreaks()
{
	m_bIgnoreLineBreaks = !m_bIgnoreLineBreaks;
}

/**
 * @brief Update "Ignore line breaks (treat as spaces)" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateDiffIgnoreLineBreaks(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bIgnoreLineBreaks);
}

/**
 * @brief Set "Compare method" setting.
 * @param [in] nID Menu ID of the selected item
 */
void COpenView::OnCompareMethod(UINT nID)
{
	assert(nID >= ID_PROJECT_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS && nID <= ID_PROJECT_DIFF_OPTIONS_COMPMETHOD_EXISTENCE);

	m_nCompareMethod = nID - ID_PROJECT_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS;
}

/**
 * @brief Update "Compare method" state.
 * @param [in] pCmdUI UI component to update.
 */
void COpenView::OnUpdateCompareMethod(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio((pCmdUI->m_nID - ID_PROJECT_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS) == static_cast<UINT>(m_nCompareMethod));
}

/** 
 * @brief Removes whitespaces from left and right paths
 * @note Assumes UpdateData(TRUE) is called before this function.
 */
void COpenView::TrimPaths()
{
	for (auto& strPath: m_strPath)
		strPath = strutils::trim_ws(strPath);
}

/** 
 * @brief Update control states when dialog is activated.
 *
 * Update control states when user re-activates dialog. User might have
 * switched for other program to e.g. update files/folders and then
 * swiches back to WinMerge. Its nice to see WinMerge detects updated
 * files/folders.
 */
void COpenView::OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized)
{
	__super::OnActivate(nState, pWndOther, bMinimized);

	if (nState == WA_ACTIVE || nState == WA_CLICKACTIVE)
		UpdateButtonStates();
}

/**
 * @brief Refresh the recent comparison list when the view becomes active,
 * since comparisons opened in other windows change the list.
 */
void COpenView::OnActivateView(BOOL bActivate, CView* pActivateView, CView* pDeactiveView)
{
	__super::OnActivateView(bActivate, pActivateView, pDeactiveView);
	if (bActivate && m_bRecentComparesShown)
		UpdateRecentCompares();
}

/**
 * @brief Height of the view: the dialog template height, plus the recent comparison list when it is expanded
 */
int COpenView::GetFormHeight() const
{
	return m_sizeOrig.cy + (m_bRecentComparesShown ? m_nRecentComparesHeight : 0);
}

/**
 * @brief Expand or collapse the recent comparison list.
 * Dynamic Layout resizes the list and moves the status line with the view.
 */
void COpenView::ShowRecentCompares(bool bShow)
{
	m_bRecentComparesShown = bShow;
	m_nRecentComparesHeight = 0;
	if (bShow)
	{
		// Prefer a 90-point list, but keep the expanded view within the MDI client.
		const int nPreferredHeight = MulDiv(90, CClientDC(this).GetDeviceCaps(LOGPIXELSY), 72);
		CFrameWnd* pFrame = GetParentFrame();
		CWnd* pMdiClient = pFrame != nullptr ? pFrame->GetParent() : nullptr;
		if (pMdiClient != nullptr)
		{
			CRect rcMdiClient, rcFrame, rcFrameClient;
			pMdiClient->GetClientRect(&rcMdiClient);
			pFrame->GetWindowRect(&rcFrame);
			pMdiClient->ScreenToClient(&rcFrame);
			pFrame->GetClientRect(&rcFrameClient);
			const int nNonClientHeight = rcFrame.Height() - rcFrameClient.Height();
			const int nAvailableHeight = (std::max)(0L, rcMdiClient.bottom - nNonClientHeight - m_sizeOrig.cy);
			m_nRecentComparesHeight = (std::min)(nPreferredHeight, nAvailableHeight);
		}
		else
			m_nRecentComparesHeight = nPreferredHeight;
	}
	if (bShow)
		UpdateRecentCompares();
	m_ctlRecentCompares.ShowWindow(bShow ? SW_SHOW : SW_HIDE);
	// The frame lays out the view again, which takes the height of GetFormHeight() (OnWindowPosChanging)
	static_cast<COpenFrame*>(GetParentFrame())->ResizeToView();
	Invalidate();
}

/**
 * @brief Fill the recent comparison list (newest first)
 */
void COpenView::UpdateRecentCompares()
{
	m_recentCompares = MruHelper::GetRecentCompares(GetOptionsMgr()->GetInt(OPT_MRU_MAX));
	m_ctlRecentCompares.SetRedraw(FALSE);
	m_ctlRecentCompares.DeleteAllItems();
	for (int i = 0; i < static_cast<int>(m_recentCompares.size()); ++i)
	{
		m_ctlRecentCompares.InsertItem(i, m_recentCompares[i].title.c_str());
		m_ctlRecentCompares.SetItemText(i, 1, m_recentCompares[i].params.c_str());
	}
	m_ctlRecentCompares.SetRedraw(TRUE);
}

/**
 * @brief Title column takes 30% of the list width, the command line column the rest
 */
void COpenView::ResizeRecentComparesColumns()
{
	if (m_ctlRecentCompares.GetSafeHwnd() == nullptr)
		return;
	CHeaderCtrl* pHeader = m_ctlRecentCompares.GetHeaderCtrl();
	if (pHeader == nullptr || pHeader->GetItemCount() < 2)
		return;
	CRect rc;
	m_ctlRecentCompares.GetClientRect(&rc);
	const int nTitleWidth = rc.Width() * 3 / 10;
	m_ctlRecentCompares.SetColumnWidth(0, nTitleWidth);
	m_ctlRecentCompares.SetColumnWidth(1, (std::max)(rc.Width() - nTitleWidth, 0));
}

/**
 * @brief Open the comparison of the given list item, with the paths and options it was opened with
 */
void COpenView::OpenRecentCompare(int nItem)
{
	if (nItem < 0 || nItem >= static_cast<int>(m_recentCompares.size()))
		return;
	// Copy: this view can be closed before the comparison opens
	const String params = m_recentCompares[nItem].params;
	if (GetOptionsMgr()->GetBool(OPT_CLOSE_WITH_OK))
		GetParentFrame()->PostMessage(WM_CLOSE);
	GetMainFrame()->OpenRecentCompare(params);
}

void COpenView::OnSize(UINT nType, int cx, int cy)
{
	__super::OnSize(nType, cx, cy);
	ResizeRecentComparesColumns();
}

void COpenView::OnRecentComparesShow()
{
	const bool bShow = IsDlgButtonChecked(IDC_RECENT_COMPARES_SHOW) == BST_CHECKED;
	GetOptionsMgr()->SaveOption(OPT_SHOW_RECENT_COMPARES, bShow);
	ShowRecentCompares(bShow);
}

void COpenView::OnDblclkRecentCompares(NMHDR *pNMHDR, LRESULT *pResult)
{
	OpenRecentCompare(reinterpret_cast<NMITEMACTIVATE*>(pNMHDR)->iItem);
	*pResult = 0;
}

/**
 * @brief Show the paths and options of the clicked recent comparison in the form.
 */
void COpenView::OnClickRecentCompares(NMHDR *pNMHDR, LRESULT *pResult)
{
	const int nItem = reinterpret_cast<NMITEMACTIVATE*>(pNMHDR)->iItem;
	if (nItem >= 0 && nItem < static_cast<int>(m_recentCompares.size()))
	{
		// Recent entries store the command-line arguments without the executable name.
		const String commandLine = _T("WinMergeU.exe ") + m_recentCompares[nItem].params;
		MergeCmdLineInfo cmdInfo(commandLine.c_str());
		if (cmdInfo.m_Files.GetSize() >= 2 && cmdInfo.m_Files.GetSize() <= 3)
		{
			const fileopenflags_t flags[] = {
				cmdInfo.m_dwLeftFlags,
				cmdInfo.m_Files.GetSize() == 2 ? cmdInfo.m_dwRightFlags : cmdInfo.m_dwMiddleFlags,
				cmdInfo.m_dwRightFlags
			};
			for (int i = 0; i < 3; ++i)
			{
				m_strPath[i] = i < cmdInfo.m_Files.GetSize() ? cmdInfo.m_Files[i] : _T("");
				m_bReadOnly[i] = (flags[i] & FFILEOPEN_READONLY) != 0;
			}
			m_strExt = cmdInfo.m_sFileFilter;
			m_strUnpackerPipeline = cmdInfo.m_sUnpacker;
			m_strPredifferPipeline = cmdInfo.m_sPrediffer;
			m_strAlignerPipeline = cmdInfo.m_sAligner;
			if (cmdInfo.m_bRecurse.has_value())
				m_bRecurse = *cmdInfo.m_bRecurse;
			SetCompareTypeTabFromWindowType(cmdInfo.m_nWindowType);
			UpdateData(FALSE);
			UpdateButtonStates();

			for (int i = 0; i < 3; ++i)
				GetDlgItem(IDC_PATH0_COMBO + i)->Invalidate();
		}
	}
	*pResult = 0;
}

void COpenView::OnEditAction(int msg, WPARAM wParam, LPARAM lParam)
{
	CWnd *pCtl = GetFocus();
	if (pCtl != nullptr)
		pCtl->PostMessage(msg, wParam, lParam);
}

/**
 * @brief Open help from mainframe when user presses F1.
 */
void COpenView::OnHelp()
{
	CMergeApp::ShowHelp(OpenDlgHelpLocation);
}

/////////////////////////////////////////////////////////////////////////////
//
//	OnDropFiles code from CDropEdit
//	Copyright 1997 Chris Losinger
//
//	shortcut expansion code modified from :
//	CShortcut, 1996 Rob Warner
//

/**
 * @brief Drop paths(s) to the dialog.
 * One or two paths can be dropped to the dialog. The behaviour is:
 *   If 1 file:
 *     - drop to empty path edit box (check left first)
 *     - if both boxes have a path, drop to left path
 *   If two files:
 *    - overwrite both paths, empty or not
 * @param [in] dropInfo Dropped data, including paths.
 */
void COpenView::OnDropFiles(const std::vector<String>& files)
{
	const size_t fileCount = files.size();

	// Add dropped paths to the dialog
	UpdateData(TRUE);
	if (fileCount == 3)
	{
		m_strPath[0] = files[0];
		m_strPath[1] = files[1];
		m_strPath[2] = files[2];
		UpdateData(FALSE);
		UpdateButtonStates();
	}
	else if (fileCount == 2)
	{
		m_strPath[0] = files[0];
		m_strPath[1] = files[1];
		UpdateData(FALSE);
		UpdateButtonStates();
	}
	else if (fileCount == 1)
	{
		CPoint point;
		GetCursorPos(&point);
		ScreenToClient(&point);
		if (CWnd *const pwndHit = ChildWindowFromPoint(point,
			CWP_SKIPINVISIBLE | CWP_SKIPDISABLED | CWP_SKIPTRANSPARENT))
		{
			switch (int const id = pwndHit->GetDlgCtrlID())
			{
			case IDC_PATH0_COMBO:
			case IDC_PATH1_COMBO:
			case IDC_PATH2_COMBO:
				m_strPath[id - IDC_PATH0_COMBO] = files[0];
				break;
			default:
				if (m_strPath[0].empty())
					m_strPath[0] = files[0];
				else if (m_strPath[1].empty())
					m_strPath[1] = files[0];
				else if (m_strPath[2].empty())
					m_strPath[2] = files[0];
				else
					m_strPath[0] = files[0];
				break;
			}
		}
		UpdateData(FALSE);
		UpdateButtonStates();
	}
}

void COpenView::OnCompareTypeTabSelchange(NMHDR* pNMHDR, LRESULT* pResult)
{
	UpdateButtonStates();
	*pResult = 0;
}

void COpenView::OnTabSelchange(NMHDR* pNMHDR, LRESULT* pResult)
{
	UpdatePluginTabControls();
	if (pResult)
		*pResult = 0;
}

void COpenView::UpdatePluginTabControls()
{
	CTabCtrl* pTab = static_cast<CTabCtrl*>(GetDlgItem(IDC_FILE_PLUGINS_TAB));
	if (!pTab)
		return;

	int curSel = pTab->GetCurSel();

	ShowDlgItem(IDC_FILES_DIRS_GROUP4, curSel == 0);
	ShowDlgItem(IDC_UNPACKER_COMBO, curSel == 0);
	ShowDlgItem(IDC_SELECT_UNPACKER, curSel == 0);

	ShowDlgItem(IDC_FILES_DIRS_GROUP5, curSel == 1);
	ShowDlgItem(IDC_PREDIFFER_COMBO, curSel == 1);
	ShowDlgItem(IDC_SELECT_PREDIFFER, curSel == 1);

	ShowDlgItem(IDC_FILES_DIRS_GROUP6, curSel == 2);
	ShowDlgItem(IDC_ALIGNER_COMBO, curSel == 2);
	ShowDlgItem(IDC_SELECT_ALIGNER, curSel == 2);
}

BEGIN_MESSAGE_MAP(CCompareTypeTabCtrl, CTabCtrl)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CCompareTypeTabCtrl::OnEraseBkgnd(CDC* pDC)
{
	return TRUE;
}

void CCompareTypeTabCtrl::OnPaint()
{
	CPaintDC dc(this);
	CRect rcClient;
	GetClientRect(&rcClient);
	dc.FillSolidRect(&rcClient, DarkMode::isExperimentalActive() ?
			DarkMode::getDlgBackgroundColor() : GetSysColor(COLOR_3DFACE));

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
			radius, GetSysColor(COLOR_WINDOW), GetSysColor(COLOR_3DFACE));
	}

	for (int i = 0; i < count; ++i)
	{
		DRAWITEMSTRUCT dis{};
		dis.CtlType = ODT_TAB;
		dis.CtlID = GetDlgCtrlID();
		dis.itemID = static_cast<UINT>(i);
		dis.itemAction = ODA_DRAWENTIRE;
		dis.itemState = (i == curSel) ? ODS_SELECTED : 0;
		dis.hwndItem = m_hWnd;
		dis.hDC = dc.GetSafeHdc();
		GetItemRect(i, &dis.rcItem);
		DrawItem(&dis);
	}

	if (pOldFont)
		dc.SelectObject(pOldFont);
}

void CCompareTypeTabCtrl::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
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

	const bool bDark = DarkMode::isEnabled();
	const COLORREF clrGroupBg = bDark ? DarkMode::getBackgroundColor() : GetSysColor(COLOR_WINDOW);
	const COLORREF clrText = bDark ? DarkMode::getDarkerTextColor() : GetSysColor(COLOR_WINDOWTEXT);

	if (bSelected)
	{
		CRect rcBtn = rc;
		rcBtn.DeflateRect(2, 2);
		const int lpx = pDC->GetDeviceCaps(LOGPIXELSX);
		const int radius = MulDiv(4, lpx, 72);
		DrawRoundedRect(lpDrawItemStruct->hDC, rcBtn.left, rcBtn.top, rcBtn.Width(), rcBtn.Height(),
			radius, GetSysColor(COLOR_HIGHLIGHT), clrGroupBg);
		pDC->SetTextColor(GetSysColor(COLOR_HIGHLIGHTTEXT));
	}
	else
	{
		pDC->SetTextColor(clrText);
	}

	pDC->SetBkMode(TRANSPARENT);
	pDC->DrawText(szBuf, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

