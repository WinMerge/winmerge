/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    Copyright (C) 1997-2000  Thingamahoochie Software
//    Author: Dean Grimm
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/** 
 * @file  MainFrm.cpp
 *
 * @brief Implementation of the CMainFrame class
 */

#include "StdAfx.h"
#include "MainFrm.h"
#include "EditorFilepathBar.h"
#include <vector>
#include <unordered_set>
#include <afxinet.h>
#if !defined(__cppcheck__)
#include <boost/range/mfc.hpp>
#endif
#include "ScopeExit.h"
#include "Constants.h"
#include "Merge.h"
#include "FileFilterHelper.h"
#include "UnicodeString.h"
#include "BCMenu.h"
#include "OpenFrm.h"
#include "DirFrame.h"		// Include type information
#include "MergeEditFrm.h"
#include "HexMergeFrm.h"
#include "DirView.h"
#include "DirDoc.h"
#include "OpenDoc.h"
#include "MergeDoc.h"
#include "MergeEditView.h"
#include "HexMergeDoc.h"
#include "HexMergeView.h"
#include "ImgMergeFrm.h"
#include "WebPageDiffFrm.h"
#include "FileCmpReport.h"
#include "OutputDoc.h"
#include "OutputBar.h"
#include "OutputView.h"
#include "Logger.h"
#include "LineFiltersList.h"
#include "SubstitutionFiltersList.h"
#include "ConflictFileParser.h"
#include "LineFiltersDlg.h"
#include "SubstitutionFiltersDlg.h"
#include "MyFontDialog.h"
#include "paths.h"
#include "Environment.h"
#include "PatchTool.h"
#include "DirActions.h"
#include "Plugins.h"
#include "ConfigLog.h"
#include "7zCommon.h"
#include "Merge7zFormatMergePluginImpl.h"
#include "FiltersPropertySheet.h"
#include "FileFiltersDlg.h"
#include "OptionsMgr.h"
#include "OptionsDef.h"
#include "codepage_detect.h"
#include "unicoder.h"
#include "PreferencesDlg.h"
#include "FileOrFolderSelect.h"
#include "PluginsListDlg.h"
#include "SelectPluginDlg.h"
#include "stringdiffs.h"
#include "MergeCmdLineInfo.h"
#include "OptionsFont.h"
#include "DropHandler.h"
#include "LanguageSelect.h"
#include "Bitmap.h"
#include "utils/hqbitmap.h"
#include "UniFile.h"
#include "TFile.h"
#include "Shell.h"
#include "ClipboardHistory.h"
#include "MruHelper.h"
#include "locality.h"
#include "DirWatcher.h"
#include "Win_VersionHelper.h"
#include "FrameWndHelper.h"
#include "ColorSchemes.h"
#include "OptionsSyntaxColors.h"
#include "SysColorHook.h"
#include "FileCmpReportDlg.h"
#include "MergeTextFormatter.h"
#include "ArchiveTool.h"
#include "DiffImageListUtils.h"
#include "PluginMenu.h"
#include "TableProps.h"
#include "ToolbarButtons.h"
#include <Poco/Logger.h>
#include <Poco/AsyncChannel.h>
#include <Poco/SimpleFileChannel.h>

#if !defined(SM_CXPADDEDBORDER)
#define SM_CXPADDEDBORDER       92
#endif

using std::vector;
using boost::begin;
using boost::end;

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static CPtrList &GetDocList(CMultiDocTemplate *pTemplate);
template<class DocClass>
DocClass * GetMergeDocForDiff(CMultiDocTemplate *pTemplate, IDirDoc *pDirDoc, int nFiles, IMergeDoc::DocumentType documentType, bool bMakeVisible = true);

/**
 * @brief A table associating menuitem id, icon and menus to apply.
 */
const CMainFrame::MENUITEM_ICON CMainFrame::m_MenuIcons[] = {
	{ ID_FILE_OPENCONFLICT,			IDB_FILE_OPENCONFLICT,			CMainFrame::MENU_ALL },
	{ ID_FILE_NEW,					IDB_FILE_NEW,					CMainFrame::MENU_ALL },
	{ ID_FILE_NEW_TABLE,			IDB_FILE_NEW_TABLE,				CMainFrame::MENU_ALL },
	{ ID_FILE_NEW_HEX,				IDB_FILE_NEW_HEX,				CMainFrame::MENU_ALL },
	{ ID_FILE_NEW_IMAGE,			IDB_FILE_NEW_IMAGE,				CMainFrame::MENU_ALL },
	{ ID_FILE_NEW_WEBPAGE,			IDB_FILE_NEW_WEBPAGE,			CMainFrame::MENU_ALL },
	{ ID_FILE_NEW_FOLDER,			IDB_FILE_NEW_FOLDER,			CMainFrame::MENU_ALL },
	{ ID_FILE_NEW3,					IDB_FILE_NEW3,					CMainFrame::MENU_ALL },
	{ ID_FILE_NEW3_TABLE,			IDB_FILE_NEW3_TABLE,			CMainFrame::MENU_ALL },
	{ ID_FILE_NEW3_HEX,				IDB_FILE_NEW3_HEX,				CMainFrame::MENU_ALL },
	{ ID_FILE_NEW3_IMAGE,			IDB_FILE_NEW3_IMAGE,			CMainFrame::MENU_ALL },
	{ ID_FILE_NEW3_WEBPAGE,			IDB_FILE_NEW3_WEBPAGE,			CMainFrame::MENU_ALL },
	{ ID_FILE_NEW3_FOLDER,			IDB_FILE_NEW_FOLDER,			CMainFrame::MENU_ALL },
	{ ID_FILE_OPEN,					IDB_FILE_OPEN,					CMainFrame::MENU_ALL },
	{ ID_FILE_SAVE,					IDB_FILE_SAVE,					CMainFrame::MENU_ALL },
	{ ID_EDIT_COPY,					IDB_EDIT_COPY,					CMainFrame::MENU_ALL },
	{ ID_EDIT_CUT,					IDB_EDIT_CUT,					CMainFrame::MENU_ALL },
	{ ID_EDIT_PASTE,				IDB_EDIT_PASTE,					CMainFrame::MENU_ALL },
	{ ID_EDIT_UNDO,					IDB_EDIT_UNDO,					CMainFrame::MENU_ALL },
	{ ID_EDIT_REDO,					IDB_EDIT_REDO,					CMainFrame::MENU_ALL },
	{ ID_EDIT_FIND,					IDB_EDIT_SEARCH,				CMainFrame::MENU_ALL },
	{ ID_WINDOW_CASCADE,			IDB_WINDOW_CASCADE,				CMainFrame::MENU_ALL },
	{ ID_WINDOW_TILE_HORZ,			IDB_WINDOW_HORIZONTAL,			CMainFrame::MENU_ALL },
	{ ID_WINDOW_TILE_VERT,			IDB_WINDOW_VERTICAL,			CMainFrame::MENU_ALL },
	{ ID_FILE_CLOSE,				IDB_WINDOW_CLOSE,				CMainFrame::MENU_ALL },
	{ ID_NEXT_PANE,					IDB_WINDOW_CHANGEPANE,			CMainFrame::MENU_ALL },
	{ ID_EDIT_WMGOTO,				IDB_EDIT_GOTO,					CMainFrame::MENU_ALL },
	{ ID_EDIT_REPLACE,				IDB_EDIT_REPLACE,				CMainFrame::MENU_ALL },
	{ ID_VIEW_SELECTFONT,			IDB_VIEW_SELECTFONT,			CMainFrame::MENU_ALL },
	{ ID_APP_EXIT,					IDB_FILE_EXIT,					CMainFrame::MENU_ALL },
	{ ID_HELP_CONTENTS,				IDB_HELP_CONTENTS,				CMainFrame::MENU_ALL },
	{ ID_EDIT_SELECT_ALL,			IDB_EDIT_SELECTALL,				CMainFrame::MENU_ALL },
	{ ID_TOOLS_FILTERS,				IDB_TOOLS_FILTERS,				CMainFrame::MENU_ALL },
	{ ID_TOOLS_CUSTOMIZECOLUMNS,	IDB_TOOLS_COLUMNS,				CMainFrame::MENU_ALL },
	{ ID_TOOLS_GENERATEPATCH,		IDB_TOOLS_GENERATEPATCH,		CMainFrame::MENU_ALL },
	{ ID_PLUGINS_LIST,				IDB_PLUGINS_LIST,				CMainFrame::MENU_ALL },
	{ ID_SELECTLINEDIFF,			IDB_SELECTLINEDIFF,				CMainFrame::MENU_ALL },
	{ ID_CURDIFF,					IDB_CURDIFF,					CMainFrame::MENU_ALL },
	{ ID_FIRSTDIFF,					IDB_FIRSTDIFF,					CMainFrame::MENU_ALL },
	{ ID_LASTDIFF,					IDB_LASTTDIFF,					CMainFrame::MENU_ALL },
	{ ID_NEXTDIFF,					IDB_NEXTDIFF,					CMainFrame::MENU_ALL },
	{ ID_PREVDIFF,					IDB_PREVDIFF,					CMainFrame::MENU_ALL },
	{ ID_NEXTCONFLICT,				IDB_NEXTCONFLICT,				CMainFrame::MENU_ALL },
	{ ID_PREVCONFLICT,				IDB_PREVCONFLICT,				CMainFrame::MENU_ALL },
	{ ID_L2R,						IDB_L2R,						CMainFrame::MENU_ALL },
	{ ID_R2L,						IDB_R2L,						CMainFrame::MENU_ALL },
	{ ID_L2RNEXT,					IDB_L2RNEXT,					CMainFrame::MENU_ALL },
	{ ID_R2LNEXT,					IDB_R2LNEXT,					CMainFrame::MENU_ALL },
	{ ID_ALL_LEFT,					IDB_ALL_LEFT,					CMainFrame::MENU_ALL },
	{ ID_ALL_RIGHT,					IDB_ALL_RIGHT,					CMainFrame::MENU_ALL },
	{ ID_AUTO_MERGE,				IDB_AUTO_MERGE,					CMainFrame::MENU_ALL },
	{ ID_OPTIONS,					IDB_OPTIONS,					CMainFrame::MENU_ALL },
	{ ID_REFRESH,					IDB_REFRESH,					CMainFrame::MENU_ALL },
	{ ID_FILE_PRINT,				IDB_FILE_PRINT,					CMainFrame::MENU_FILECMP },
	{ ID_TOOLS_GENERATEREPORT,		IDB_TOOLS_GENERATEREPORT,		CMainFrame::MENU_FILECMP },
	{ ID_TOOLS_GENERATEARCHIVE,		IDB_TOOLS_GENERATEARCHIVE,		CMainFrame::MENU_FILECMP },
	{ ID_EDIT_TOGGLE_BOOKMARK,		IDB_EDIT_TOGGLE_BOOKMARK,		CMainFrame::MENU_FILECMP },
	{ ID_EDIT_GOTO_NEXT_BOOKMARK,	IDB_EDIT_GOTO_NEXT_BOOKMARK,	CMainFrame::MENU_FILECMP },
	{ ID_EDIT_GOTO_PREV_BOOKMARK,	IDB_EDIT_GOTO_PREV_BOOKMARK,	CMainFrame::MENU_FILECMP },
	{ ID_EDIT_CLEAR_ALL_BOOKMARKS,	IDB_EDIT_CLEAR_ALL_BOOKMARKS,	CMainFrame::MENU_FILECMP },
	{ ID_VIEW_ZOOMIN,				IDB_VIEW_ZOOMIN,				CMainFrame::MENU_FILECMP },
	{ ID_VIEW_ZOOMOUT,				IDB_VIEW_ZOOMOUT,				CMainFrame::MENU_FILECMP },
	{ ID_COPY_TO_LEFT_M,			IDB_COPY_MIDDLE_TO_LEFT,		CMainFrame::MENU_FILECMP },
	{ ID_COPY_TO_LEFT_R,			IDB_COPY_RIGHT_TO_LEFT,			CMainFrame::MENU_FILECMP },
	{ ID_COPY_TO_MIDDLE_L,			IDB_COPY_LEFT_TO_MIDDLE,		CMainFrame::MENU_FILECMP },
	{ ID_COPY_TO_MIDDLE_R,			IDB_COPY_RIGHT_TO_MIDDLE,		CMainFrame::MENU_FILECMP },
	{ ID_COPY_TO_RIGHT_L,			IDB_COPY_LEFT_TO_RIGHT,			CMainFrame::MENU_FILECMP },
	{ ID_COPY_TO_RIGHT_M,			IDB_COPY_MIDDLE_TO_RIGHT,		CMainFrame::MENU_FILECMP },
	{ ID_COPY_FROM_LEFT_R,			IDB_COPY_LEFT_TO_RIGHT,			CMainFrame::MENU_FILECMP },
	{ ID_COPY_FROM_LEFT_M,			IDB_COPY_LEFT_TO_MIDDLE,		CMainFrame::MENU_FILECMP },
	{ ID_COPY_FROM_MIDDLE_L,		IDB_COPY_MIDDLE_TO_LEFT,		CMainFrame::MENU_FILECMP },
	{ ID_COPY_FROM_MIDDLE_R,		IDB_COPY_MIDDLE_TO_RIGHT,		CMainFrame::MENU_FILECMP },
	{ ID_COPY_FROM_RIGHT_L,			IDB_COPY_RIGHT_TO_LEFT,			CMainFrame::MENU_FILECMP },
	{ ID_COPY_FROM_RIGHT_M,			IDB_COPY_RIGHT_TO_MIDDLE,		CMainFrame::MENU_FILECMP },
	{ ID_COPY_FROM_LEFT,			IDB_COPY_FROM_LEFT,				CMainFrame::MENU_FILECMP },
	{ ID_COPY_FROM_RIGHT,			IDB_COPY_FROM_RIGHT,			CMainFrame::MENU_FILECMP },
	{ ID_LINES_R2L,					IDB_COPY_SELECTED_LINES_RIGHT_TO_LEFT,	CMainFrame::MENU_FILECMP },
	{ ID_LINES_L2R,					IDB_COPY_SELECTED_LINES_LEFT_TO_RIGHT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_FROM_LEFT,		IDB_COPY_SELECTED_LINES_FROM_LEFT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_FROM_RIGHT,		IDB_COPY_SELECTED_LINES_FROM_RIGHT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_TO_LEFT_M,		IDB_COPY_SELECTED_LINES_MIDDLE_TO_LEFT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_TO_LEFT_R,		IDB_COPY_SELECTED_LINES_RIGHT_TO_LEFT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_TO_MIDDLE_L,	IDB_COPY_SELECTED_LINES_LEFT_TO_MIDDLE,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_TO_MIDDLE_R,	IDB_COPY_SELECTED_LINES_RIGHT_TO_MIDDLE,CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_TO_RIGHT_L,		IDB_COPY_SELECTED_LINES_LEFT_TO_RIGHT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_TO_RIGHT_M,		IDB_COPY_SELECTED_LINES_MIDDLE_TO_RIGHT,CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_FROM_LEFT_R,	IDB_COPY_SELECTED_LINES_LEFT_TO_RIGHT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_FROM_LEFT_M,	IDB_COPY_SELECTED_LINES_LEFT_TO_MIDDLE,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_FROM_MIDDLE_L,	IDB_COPY_SELECTED_LINES_MIDDLE_TO_LEFT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_FROM_MIDDLE_R,	IDB_COPY_SELECTED_LINES_MIDDLE_TO_RIGHT,CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_FROM_RIGHT_L,	IDB_COPY_SELECTED_LINES_RIGHT_TO_LEFT,	CMainFrame::MENU_FILECMP },
	{ ID_COPY_LINES_FROM_RIGHT_M,	IDB_COPY_SELECTED_LINES_RIGHT_TO_MIDDLE,CMainFrame::MENU_FILECMP },
	{ ID_MERGE_COMPARE,				IDB_MERGE_COMPARE,				CMainFrame::MENU_FOLDERCMP },
	{ ID_MERGE_COMPARE_LEFT1_LEFT2,		IDB_MERGE_COMPARE_LEFT1_LEFT2,	CMainFrame::MENU_FOLDERCMP },
	{ ID_MERGE_COMPARE_RIGHT1_RIGHT2,	IDB_MERGE_COMPARE_RIGHT1_RIGHT2,CMainFrame::MENU_FOLDERCMP },
	{ ID_MERGE_COMPARE_LEFT1_RIGHT2,	IDB_MERGE_COMPARE_LEFT1_RIGHT2,	CMainFrame::MENU_FOLDERCMP },
	{ ID_MERGE_COMPARE_LEFT2_RIGHT1,	IDB_MERGE_COMPARE_LEFT2_RIGHT1,	CMainFrame::MENU_FOLDERCMP },
	{ ID_MERGE_DELETE,				IDB_MERGE_DELETE,				CMainFrame::MENU_FOLDERCMP },
	{ ID_TOOLS_GENERATEREPORT,		IDB_TOOLS_GENERATEREPORT,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_LEFT_TO_RIGHT,	IDB_COPY_LEFT_TO_RIGHT,			CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_LEFT_TO_MIDDLE,	IDB_COPY_LEFT_TO_MIDDLE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_RIGHT_TO_LEFT,	IDB_COPY_RIGHT_TO_LEFT,			CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_RIGHT_TO_MIDDLE,	IDB_COPY_RIGHT_TO_MIDDLE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_MIDDLE_TO_LEFT,	IDB_COPY_MIDDLE_TO_LEFT,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_MIDDLE_TO_RIGHT,	IDB_COPY_MIDDLE_TO_RIGHT,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_LEFT_TO_BROWSE,	IDB_COPY_LEFT_TO_BROWSE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_MIDDLE_TO_BROWSE,	IDB_COPY_MIDDLE_TO_BROWSE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_RIGHT_TO_BROWSE,	IDB_COPY_RIGHT_TO_BROWSE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_LEFT_TO_RIGHT,	IDB_MOVE_LEFT_TO_RIGHT,			CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_LEFT_TO_MIDDLE,	IDB_MOVE_LEFT_TO_MIDDLE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_RIGHT_TO_LEFT,	IDB_MOVE_RIGHT_TO_LEFT,			CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_RIGHT_TO_MIDDLE,	IDB_MOVE_RIGHT_TO_MIDDLE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_MIDDLE_TO_LEFT,	IDB_MOVE_MIDDLE_TO_LEFT,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_MIDDLE_TO_RIGHT,	IDB_MOVE_MIDDLE_TO_RIGHT,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_LEFT_TO_BROWSE,	IDB_MOVE_LEFT_TO_BROWSE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_MIDDLE_TO_BROWSE,	IDB_MOVE_MIDDLE_TO_BROWSE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_MOVE_RIGHT_TO_BROWSE,	IDB_MOVE_RIGHT_TO_BROWSE,		CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_DEL_LEFT,				IDB_LEFT,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_DEL_MIDDLE,			IDB_MIDDLE,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_DEL_RIGHT,				IDB_RIGHT,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_DEL_BOTH,				IDB_BOTH,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_DEL_ALL,				IDB_ALL,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_PATHNAMES_LEFT,	IDB_LEFT,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_PATHNAMES_MIDDLE,	IDB_MIDDLE,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_PATHNAMES_RIGHT,	IDB_RIGHT,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_PATHNAMES_BOTH,	IDB_BOTH,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_PATHNAMES_ALL,	IDB_ALL,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_LEFT_TO_CLIPBOARD, IDB_LEFT,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_MIDDLE_TO_CLIPBOARD, IDB_MIDDLE,					CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_RIGHT_TO_CLIPBOARD, IDB_RIGHT,					CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_BOTH_TO_CLIPBOARD, IDB_BOTH,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_COPY_ALL_TO_CLIPBOARD, IDB_ALL,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_ZIP_LEFT,				IDB_LEFT,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_ZIP_MIDDLE,			IDB_MIDDLE,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_ZIP_RIGHT,				IDB_RIGHT,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_ZIP_BOTH,				IDB_BOTH,						CMainFrame::MENU_FOLDERCMP },
	{ ID_DIR_ZIP_ALL,				IDB_ALL,						CMainFrame::MENU_FOLDERCMP }
};


/////////////////////////////////////////////////////////////////////////////
// CMainFrame

IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CMDIFrameWnd)
	//{{AFX_MSG_MAP(CMainFrame)
	ON_WM_MENUCHAR()
	ON_WM_MEASUREITEM()
	ON_WM_INITMENUPOPUP()
	ON_WM_INITMENU()
	ON_WM_CLOSE()
	ON_WM_CREATE()
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_MESSAGE(WM_COPYDATA, OnCopyData)
	ON_MESSAGE(WM_USER+1, OnUser1)
	ON_WM_ACTIVATEAPP()
	ON_WM_NCCALCSIZE()
	ON_WM_SIZE()
	ON_WM_SYSCOMMAND()
	ON_WM_SETTINGCHANGE()
	ON_UPDATE_COMMAND_UI_RANGE(CMenuBar::FIRST_MENUID, CMenuBar::FIRST_MENUID + 10, OnUpdateMenuBarMenuItem)
	// [File] menu
	ON_COMMAND(ID_FILE_NEW, (OnFileNew<2, ID_MERGE_COMPARE_TEXT>))
	ON_COMMAND(ID_FILE_NEW_TABLE, (OnFileNew<2, ID_MERGE_COMPARE_TABLE>))
	ON_COMMAND(ID_FILE_NEW_HEX, (OnFileNew<2, ID_MERGE_COMPARE_HEX>))
	ON_COMMAND(ID_FILE_NEW_IMAGE, (OnFileNew<2, ID_MERGE_COMPARE_IMAGE>))
	ON_COMMAND(ID_FILE_NEW_WEBPAGE, (OnFileNew<2, ID_MERGE_COMPARE_WEBPAGE>))
	ON_COMMAND(ID_FILE_NEW_FOLDER, (OnFileNew<2, ID_MERGE_COMPARE_FOLDER>))
	ON_COMMAND(ID_FILE_NEW3, (OnFileNew<3, ID_MERGE_COMPARE_TEXT>))
	ON_COMMAND(ID_FILE_NEW3_TABLE, (OnFileNew<3, ID_MERGE_COMPARE_TABLE>))
	ON_COMMAND(ID_FILE_NEW3_HEX, (OnFileNew<3, ID_MERGE_COMPARE_HEX>))
	ON_COMMAND(ID_FILE_NEW3_IMAGE, (OnFileNew<3, ID_MERGE_COMPARE_IMAGE>))
	ON_COMMAND(ID_FILE_NEW3_WEBPAGE, (OnFileNew<3, ID_MERGE_COMPARE_WEBPAGE>))
	ON_COMMAND(ID_FILE_NEW3_FOLDER,  (OnFileNew<3, ID_MERGE_COMPARE_FOLDER>))
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ON_COMMAND(ID_FILE_OPENPROJECT, OnFileOpenProject)
	ON_COMMAND(ID_FILE_SAVEPROJECT, OnSaveProject)
	ON_COMMAND(ID_FILE_OPENCONFLICT, OnFileOpenConflict)
	ON_COMMAND(ID_FILE_OPENCLIPBOARD, OnFileOpenClipboard)
	ON_COMMAND(ID_EDIT_PASTE, OnFileOpenClipboard)
	ON_COMMAND_RANGE(ID_MRU_FIRST, ID_MRU_LAST, OnMRUs)
	ON_UPDATE_COMMAND_UI(ID_MRU_FIRST, OnUpdateNoMRUs)
	ON_UPDATE_COMMAND_UI(ID_NO_MRU, OnUpdateNoMRUs)
	ON_COMMAND(ID_ACCEL_QUIT, &CMainFrame::OnAccelQuit)
	// [Edit] menu
	ON_COMMAND(ID_OPTIONS, OnOptions)
	// [View] menu
	ON_COMMAND(ID_VIEW_SELECTFONT, OnViewSelectfont)
	ON_COMMAND(ID_VIEW_USEDEFAULTFONT, OnViewUsedefaultfont)
	ON_COMMAND(ID_VIEW_MENU_BAR, OnViewMenuBar)
	ON_UPDATE_COMMAND_UI(ID_VIEW_MENU_BAR, OnUpdateViewMenuBar)
	ON_COMMAND(ID_VIEW_STATUS_BAR, OnViewStatusBar)
	ON_COMMAND(ID_VIEW_TAB_BAR, OnViewTabBar)
	ON_UPDATE_COMMAND_UI(ID_VIEW_TAB_BAR, OnUpdateViewTabBar)
	ON_COMMAND(ID_VIEW_TAB_BAR_ON_TITLE_BAR, OnViewTabBarOnTitleBar)
	ON_UPDATE_COMMAND_UI(ID_VIEW_TAB_BAR_ON_TITLE_BAR, OnUpdateViewTabBarOnTitleBar)
	ON_COMMAND(ID_VIEW_RESIZE_PANES, OnResizePanes)
	ON_UPDATE_COMMAND_UI(ID_VIEW_RESIZE_PANES, OnUpdateResizePanes)
	ON_COMMAND_RANGE(ID_TOOLBAR_NONE, ID_TOOLBAR_HUGE, OnToolbarSize)
	ON_UPDATE_COMMAND_UI_RANGE(ID_TOOLBAR_NONE, ID_TOOLBAR_HUGE, OnUpdateToolbarSize)
	ON_COMMAND(ID_VIEW_OUTPUT_BAR, OnViewOutputBar)
	ON_UPDATE_COMMAND_UI(ID_VIEW_OUTPUT_BAR, OnUpdateViewOutputBar)
	// [Plugins] menu
	ON_COMMAND(ID_PLUGINS_LIST, OnPluginsList)
	ON_COMMAND_RANGE(ID_UNPACK_MANUAL, ID_UNPACK_AUTO, OnPluginUnpackMode)
	ON_UPDATE_COMMAND_UI_RANGE(ID_UNPACK_MANUAL, ID_UNPACK_AUTO, OnUpdatePluginUnpackMode)
	ON_COMMAND_RANGE(ID_PREDIFFER_MANUAL, ID_PREDIFFER_AUTO, OnPluginPrediffMode)
	ON_UPDATE_COMMAND_UI_RANGE(ID_PREDIFFER_MANUAL, ID_PREDIFFER_AUTO, OnUpdatePluginPrediffMode)
	ON_COMMAND_RANGE(ID_ALIGNER_MANUAL, ID_ALIGNER_AUTO, OnPluginAlignMode)
	ON_UPDATE_COMMAND_UI_RANGE(ID_ALIGNER_MANUAL, ID_ALIGNER_AUTO, OnUpdatePluginAlignMode)
	ON_UPDATE_COMMAND_UI(ID_OPEN_WITH_UNPACKER, OnUpdatePluginRelatedMenu)
	ON_UPDATE_COMMAND_UI(ID_APPLY_PREDIFFER, OnUpdatePluginRelatedMenu)
	ON_UPDATE_COMMAND_UI(ID_APPLY_ALIGNER, OnUpdatePluginRelatedMenu)
	ON_UPDATE_COMMAND_UI(ID_TRANSFORM_WITH_SCRIPT, OnUpdatePluginRelatedMenu)
	ON_UPDATE_COMMAND_UI(ID_RELOAD_PLUGINS, OnUpdatePluginRelatedMenu)
	ON_COMMAND(ID_RELOAD_PLUGINS, OnReloadPlugins)
	// [Tools] menu
	ON_COMMAND(ID_TOOLS_FILTERS, OnToolsFilters)
	ON_COMMAND(ID_TOOLS_GENERATEREPORT, OnToolsGenerateReport)
	ON_COMMAND(ID_TOOLS_GENERATEPATCH, OnToolsGeneratePatch)
	ON_COMMAND(ID_TOOLS_GENERATEARCHIVE, OnToolsGenerateArchive)
	// [Window] menu
	ON_COMMAND(ID_WINDOW_CLOSEALL, OnWindowCloseAll)
	ON_UPDATE_COMMAND_UI(ID_WINDOW_CLOSEALL, OnUpdateWindowCloseAll)
	ON_COMMAND(ID_WINDOW_NEXT, MDINext)
	ON_COMMAND(ID_WINDOW_PREV, MDIPrev)
	// [Help] menu
	ON_COMMAND(ID_HELP_CONTENTS, OnHelpContents)
	ON_COMMAND(ID_HELP_GNULICENSE, OnHelpGnulicense)
	ON_COMMAND(ID_HELP_GETCONFIG, OnSaveConfigData)
	ON_COMMAND(ID_HELP_RELEASENOTES, OnHelpReleasenotes)
	ON_COMMAND(ID_HELP_TRANSLATIONS, OnHelpTranslations)
	// Tool bar icon
	ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTW, 0, 0xFFFF, OnToolTipText)
	ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTA, 0, 0xFFFF, OnToolTipText)
	ON_COMMAND(ID_FIRSTFILE, OnFirstFile)
	ON_UPDATE_COMMAND_UI(ID_FIRSTFILE, OnUpdateFirstFile)
	ON_COMMAND(ID_PREVFILE, OnPrevFile)
	ON_UPDATE_COMMAND_UI(ID_PREVFILE, OnUpdatePrevFile)
	ON_COMMAND(ID_NEXTFILE, OnNextFile)
	ON_UPDATE_COMMAND_UI(ID_NEXTFILE, OnUpdateNextFile)
	ON_COMMAND(ID_LASTFILE, OnLastFile)
	ON_UPDATE_COMMAND_UI(ID_LASTFILE, OnUpdateLastFile)
	// Tool bar drop-down menu
	ON_NOTIFY(TBN_DROPDOWN, AFX_IDW_MENUBAR, OnMenubarButtonDropDown)
	ON_NOTIFY(TBN_DROPDOWN, AFX_IDW_TOOLBAR, OnToolbarButtonDropDown)
	ON_COMMAND_RANGE(ID_DIFF_OPTIONS_WHITESPACE_COMPARE, ID_DIFF_OPTIONS_WHITESPACE_IGNOREALL, OnDiffWhitespace)
	ON_UPDATE_COMMAND_UI_RANGE(ID_DIFF_OPTIONS_WHITESPACE_COMPARE, ID_DIFF_OPTIONS_WHITESPACE_IGNOREALL, OnUpdateDiffWhitespace)
	ON_COMMAND(ID_DIFF_OPTIONS_IGNORE_BLANKLINES, OnDiffIgnoreBlankLines)
	ON_UPDATE_COMMAND_UI(ID_DIFF_OPTIONS_IGNORE_BLANKLINES, OnUpdateDiffIgnoreBlankLines)
	ON_COMMAND(IDC_DIFF_IGNORENUMBERS, OnDiffIgnoreNumbers)
	ON_UPDATE_COMMAND_UI(IDC_DIFF_IGNORENUMBERS, OnUpdateDiffIgnoreNumbers)
	ON_COMMAND(ID_DIFF_OPTIONS_IGNORE_CASE, OnDiffIgnoreCase)
	ON_UPDATE_COMMAND_UI(ID_DIFF_OPTIONS_IGNORE_CASE, OnUpdateDiffIgnoreCase)
	ON_COMMAND(ID_DIFF_OPTIONS_IGNORE_EOL, OnDiffIgnoreEOL)
	ON_UPDATE_COMMAND_UI(ID_DIFF_OPTIONS_IGNORE_EOL, OnUpdateDiffIgnoreEOL)
	ON_COMMAND(ID_DIFF_OPTIONS_IGNORE_CODEPAGE, OnDiffIgnoreCP)
	ON_UPDATE_COMMAND_UI(ID_DIFF_OPTIONS_IGNORE_CODEPAGE, OnUpdateDiffIgnoreCP)
	ON_COMMAND(ID_DIFF_OPTIONS_IGNORE_COMMENTS, OnDiffIgnoreComments)
	ON_UPDATE_COMMAND_UI(ID_DIFF_OPTIONS_IGNORE_COMMENTS, OnUpdateDiffIgnoreComments)
	ON_COMMAND(ID_DIFF_OPTIONS_IGNORE_MISSING_TRAILING_EOL, OnDiffIgnoreMissingTrailingEol)
	ON_UPDATE_COMMAND_UI(ID_DIFF_OPTIONS_IGNORE_MISSING_TRAILING_EOL, OnUpdateDiffIgnoreMissingTrailingEol)
	ON_COMMAND(ID_DIFF_OPTIONS_IGNORE_LINE_BREAKS, OnDiffIgnoreLineBreaks)
	ON_UPDATE_COMMAND_UI(ID_DIFF_OPTIONS_IGNORE_LINE_BREAKS, OnUpdateDiffIgnoreLineBreaks)
	ON_COMMAND(ID_DIFF_OPTIONS_INCLUDE_SUBFOLDERS, OnIncludeSubfolders)
	ON_UPDATE_COMMAND_UI(ID_DIFF_OPTIONS_INCLUDE_SUBFOLDERS, OnUpdateIncludeSubfolders)
	ON_COMMAND_RANGE(ID_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS, ID_DIFF_OPTIONS_COMPMETHOD_EXISTENCE, OnCompareMethod)
	ON_UPDATE_COMMAND_UI_RANGE(ID_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS, ID_DIFF_OPTIONS_COMPMETHOD_EXISTENCE, OnUpdateCompareMethod)
	ON_MESSAGE(CMenuBar::UWM_MDI_BUTTON_CONTEXTMENU, OnMDIButtonContextMenu)
	// Status bar
	ON_COMMAND(ID_FILE_MERGINGMODE, OnMergingMode)
	ON_UPDATE_COMMAND_UI(ID_FILE_MERGINGMODE, OnUpdateMergingMode)
	ON_UPDATE_COMMAND_UI(ID_STATUS_MERGINGMODE, OnUpdateMergingStatus)
	ON_NOTIFY(NM_CLICK, AFX_IDW_STATUS_BAR, OnStatusBarClick)
	ON_UPDATE_COMMAND_UI(ID_STATUS_PLUGIN, OnUpdatePluginName)
	ON_UPDATE_COMMAND_UI(ID_STATUS_DIFFNUM, OnUpdateStatusNum)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/**
 * @brief MainFrame statusbar panels/indicators
 */
static UINT StatusbarIndicators[] =
{
	ID_SEPARATOR,           // Plugin name
	ID_SEPARATOR,           // status line indicator
	ID_SEPARATOR,           // Merge mode
	ID_SEPARATOR,           // Diff number
	ID_INDICATOR_CAPS,      // Caps Lock
	ID_INDICATOR_NUM,       // Num Lock
	ID_INDICATOR_OVR,       // Insert
};

/**
  * @brief Return a const reference to a CMultiDocTemplate's list of documents.
  */
static CPtrList &GetDocList(CMultiDocTemplate *pTemplate)
{
	struct Template : public CMultiDocTemplate
	{
	public:
		using CMultiDocTemplate::m_docList;
	};
	return static_cast<struct Template *>(pTemplate)->m_docList;
}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame construction/destruction

/**
 * @brief MainFrame constructor. Loads settings from registry.
 * @todo Preference for logging?
 */
CMainFrame::CMainFrame()
: m_bFirstTime(true)
, m_pDropHandler(nullptr)
, m_bShowErrors(false)
, m_pDirWatcher(new DirWatcher())
, m_pOutputDoc(nullptr)
, m_pLogChannel(nullptr)
, m_logging(GetOptionsMgr()->GetInt(OPT_LOGGING))
, m_hIconPlugin(nullptr)
{
	InitializeCriticalSection(&m_cs);
}

CMainFrame::~CMainFrame()
{
	if (m_hIconPlugin)
		DestroyIcon(m_hIconPlugin);
	GetOptionsMgr()->SaveOption(OPT_TABBAR_AUTO_MAXWIDTH, m_wndTabBar.GetAutoMaxWidth());
	strdiff::Close();
}

/**
 * @brief Change MainFrame window class name
 *        see http://support.microsoft.com/kb/403825/ja
 */
BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	WNDCLASS wndcls;
	BOOL bRes = __super::PreCreateWindow(cs);
	HINSTANCE hInst = AfxGetInstanceHandle();
	const tchar_t* szClassName = theApp.GetWindowClassName();

	// see if the class already exists
	if (!::GetClassInfo(hInst, szClassName, &wndcls))
	{
		// get default stuff
		::GetClassInfo(hInst, cs.lpszClass, &wndcls);
		// register a new class
		wndcls.lpszClassName = szClassName;
		wndcls.hIcon = ::LoadIcon(hInst, MAKEINTRESOURCE(IDR_MAINFRAME));
		if (DarkMode::isEnabled())
			wndcls.hbrBackground = DarkMode::getDlgBackgroundBrush();
		::RegisterClass(&wndcls);
	}
	cs.lpszClass = szClassName;
	return bRes;
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (__super::OnCreate(lpCreateStruct) == -1)
		return -1;

	Logger::Get().SetOutputFunction([this](Logger::LogLevel level, const std::chrono::system_clock::time_point& tp, const String& msg)
		{ OutputLog(level, tp, msg, level == Logger::LogLevel::ERR); } );

	FilterExpression::SetLogger([](int level, const std::string& msg) {
		if (level == 0)
			RootLogger::Error(msg);
		else if (level == 1)
			RootLogger::Warn(msg);
		else
			RootLogger::Info(msg);
		});

	m_wndMDIClient.SubclassWindow(m_hWndMDIClient);

	if (IsWin10_OrGreater())
	{
		m_bTabsOnTitleBar = GetOptionsMgr()->GetBool(OPT_TABBAR_ON_TITLEBAR);
		if (HWND hSelf = GetSafeHwnd())
			DarkMode::setDarkWndNotifySafeEx(hSelf, false, true);
	}

	m_wndTabBar.Update(m_bTabsOnTitleBar.value_or(false), false);

	if (m_bTabsOnTitleBar.value_or(false) && !m_wndTabBar.Create(this))
	{
		TRACE0("Failed to create tab bar\n");
		return -1;      // fail to create
	}

	if (!CreateToolbar())
	{
		TRACE0("Failed to create toolbar\n");
		return -1;      // fail to create
	}

	if (!m_bTabsOnTitleBar.value_or(false) && !m_wndTabBar.Create(this))
	{
		TRACE0("Failed to create tab bar\n");
		return -1;      // fail to create
	}

	m_wndTabBar.SetAutoMaxWidth(GetOptionsMgr()->GetBool(OPT_TABBAR_AUTO_MAXWIDTH));

	if (!GetOptionsMgr()->GetBool(OPT_SHOW_TABBAR))
		__super::ShowControlBar(&m_wndTabBar, false, 0);

	if (!m_wndStatusBar.Create(this))
	{
		TRACE0("Failed to create status bar\n");
		return -1;      // fail to create
	}
	I18n::SetIndicators(m_wndStatusBar, StatusbarIndicators,
			static_cast<int>(std::size(StatusbarIndicators)));

	const int lpx = CClientDC(this).GetDeviceCaps(LOGPIXELSX);
	auto pointToPixel = [lpx](int point) { return MulDiv(point, lpx, 72); };
	m_wndStatusBar.SetPaneInfo(0, 0, SBPS_STRETCH | SBPS_NOBORDERS, 0);
	m_wndStatusBar.SetPaneInfo(1, ID_STATUS_PLUGIN, SBPS_CLICKABLE | SBPS_AUTOWIDTH, pointToPixel(285));
	m_wndStatusBar.SetPaneInfo(2, ID_STATUS_MERGINGMODE, SBPS_CLICKABLE | SBPS_AUTOWIDTH, pointToPixel(15));
	m_wndStatusBar.SetPaneInfo(3, ID_STATUS_DIFFNUM, SBPS_AUTOWIDTH, pointToPixel(50));

	if (!GetOptionsMgr()->GetBool(OPT_SHOW_STATUSBAR))
		__super::ShowControlBar(&m_wndStatusBar, false, 0);

	theApp.RegisterIdleFunc([this]() {
		m_pDropHandler = new DropHandler(std::bind(&CMainFrame::OnDropFiles, this, std::placeholders::_1));
		RegisterDragDrop(m_hWnd, m_pDropHandler);
	});

	m_wndMDIClient.ModifyStyleEx(WS_EX_CLIENTEDGE, 0);

	if (GetOptionsMgr()->GetBool(OPT_SHOW_OUTPUTBAR))
		ShowOutputPane(true);

	UpdateSystemMenu();

	return 0;
}

void CMainFrame::OnUpdateMenuBarMenuItem(CCmdUI* pCmdUI)
{
	m_wndMenuBar.OnUpdateMenuBarMenuItem(pCmdUI);
}

void CMainFrame::OnTimer(UINT_PTR nIDEvent)
{
	__super::OnTimer(nIDEvent);

	if (nIDEvent == IDT_UPDATEMAINMENU)
	{
		KillTimer(nIDEvent);

		BOOL bMaximized;
		MDIGetActive(&bMaximized);

		// When MDI maximized the window icon is drawn on the menu bar, so we
		// need to notify it that our icon has changed.
		if (bMaximized)
			DrawMenuBar();

		OnUpdateFrameTitle(FALSE);
	}
	else if (nIDEvent == IDT_FLUSHLOG)
	{
		KillTimer(nIDEvent);
		ProcessLog();
	}
}

void CMainFrame::OnDestroy(void)
{
	SavePosition();
	if (m_pDropHandler != nullptr)
		RevokeDragDrop(m_hWnd);
}

/**
 * @brief Create a new menu for the view..
 * @param [in] view Menu view either MENU_DEFAULT, MENU_MERGEVIEW or MENU_DIRVIEW.
 * @param [in] ID Menu's resource ID.
 * @return Menu for the view.
 */
HMENU CMainFrame::NewMenu(int view, int ID)
{
	int menu_view;
	auto pMenu = std::make_unique<BCMenu>();
	if (pMenu == nullptr)
		return nullptr;

	switch (view)
	{
	case MENU_MERGEVIEW:
	case MENU_MERGEVIEW_RESULTVIEW_2WAY:
	case MENU_MERGEVIEW_RESULTVIEW_3WAY:
	case MENU_HEXMERGEVIEW:
	case MENU_IMGMERGEVIEW:
	case MENU_WEBPAGEDIFFVIEW:
		menu_view = MENU_FILECMP;
		break;
	case MENU_DIRVIEW:
		menu_view = MENU_FOLDERCMP;
		break;
	case MENU_DEFAULT:
	default:
		menu_view = MENU_MAINFRM;
		break;
	};

	if (!pMenu->LoadMenu(ID))
	{
		ASSERT(false);
		return nullptr;
	}

	if (view == MENU_MERGEVIEW_RESULTVIEW_2WAY)
	{
		if (m_pMergeResult2WayMenu == nullptr)
		{
			m_pMergeResult2WayMenu.reset(new BCMenu);
			m_pMergeResult2WayMenu->LoadMenu(MAKEINTRESOURCE(IDR_POPUP_MERGERESULT_2WAY));
		}
		pMenu->InsertMenu(4, MF_BYPOSITION | MF_POPUP, (UINT_PTR)m_pMergeResult2WayMenu->GetSubMenu(0)->m_hMenu, const_cast<tchar_t *>(I18n::LoadString(IDS_MERGERESULT_MENU).c_str()));
	}

	if (view == MENU_MERGEVIEW_RESULTVIEW_3WAY)
	{
		if (m_pMergeResult3WayMenu == nullptr)
		{
			m_pMergeResult3WayMenu.reset(new BCMenu);
			m_pMergeResult3WayMenu->LoadMenu(MAKEINTRESOURCE(IDR_POPUP_MERGERESULT_3WAY));
		}
		pMenu->InsertMenu(4, MF_BYPOSITION | MF_POPUP, (UINT_PTR)m_pMergeResult3WayMenu->GetSubMenu(0)->m_hMenu, const_cast<tchar_t *>(I18n::LoadString(IDS_MERGERESULT_MENU).c_str()));
	}

	if (view == MENU_IMGMERGEVIEW)
	{
		if (m_pImageMenu == nullptr)
		{
			m_pImageMenu.reset(new BCMenu);
			m_pImageMenu->LoadMenu(MAKEINTRESOURCE(IDR_POPUP_IMGMERGEVIEW));
		}
		pMenu->InsertMenu(4, MF_BYPOSITION | MF_POPUP, (UINT_PTR)m_pImageMenu->GetSubMenu(0)->m_hMenu, const_cast<tchar_t *>(I18n::LoadString(IDS_IMAGE_MENU).c_str()));
	}

	if (view == MENU_WEBPAGEDIFFVIEW)
	{
		if (m_pWebPageMenu == nullptr)
		{
			m_pWebPageMenu.reset(new BCMenu);
			m_pWebPageMenu->LoadMenu(MAKEINTRESOURCE(IDR_POPUP_WEBPAGEDIFFVIEW));
		}
		pMenu->InsertMenu(4, MF_BYPOSITION | MF_POPUP, (UINT_PTR)m_pWebPageMenu->GetSubMenu(0)->m_hMenu, const_cast<tchar_t *>(I18n::LoadString(IDS_WEBPAGE_MENU).c_str()));
	}

	// Load bitmaps to menuitems
	for (auto& menu_icon: m_MenuIcons)
	{
		if (menu_view == (menu_icon.menusToApply & menu_view))
			pMenu->ModifyODMenu(nullptr, menu_icon.menuitemID, menu_icon.iconResID);
	}

	I18n::TranslateMenu(pMenu->m_hMenu);

	const HMENU hMenu = pMenu->GetSafeHmenu();
	m_pMenus[view] = pMenu.get();
	m_ownedMenus.push_back(std::move(pMenu));
	return hMenu;

}
/** 
* @brief Create new default (CMainFrame) menu.
*/
HMENU CMainFrame::NewDefaultMenu(int ID /*=0*/)
{
	if (ID == 0)
		ID = IDR_MAINFRAME;
	return NewMenu( MENU_DEFAULT, ID );
}

/**
 * @brief Create new File compare (CMergeEditView) menu.
 */
HMENU CMainFrame::NewMergeViewMenu()
{
	m_hMenuMergeView = NewMenu(MENU_MERGEVIEW, IDR_MERGEDOCTYPE);
	return m_hMenuMergeView;
}

HMENU CMainFrame::NewMergeViewResultView2WayMenu()
{
	m_hMenuMergeViewResult2Way = NewMenu(MENU_MERGEVIEW_RESULTVIEW_2WAY, IDR_MERGEDOCTYPE);
	return m_hMenuMergeViewResult2Way;
}

HMENU CMainFrame::NewMergeViewResultView3WayMenu()
{
	m_hMenuMergeViewResult3Way = NewMenu(MENU_MERGEVIEW_RESULTVIEW_3WAY, IDR_MERGEDOCTYPE);
	return m_hMenuMergeViewResult3Way;
}

/**
 * @brief Create new Dir compare (CDirView) menu
 */
HMENU CMainFrame::NewDirViewMenu()
{
	return NewMenu(MENU_DIRVIEW, IDR_DIRDOCTYPE );
}

/**
 * @brief Create new File compare (CHexMergeView) menu.
 */
HMENU CMainFrame::NewHexMergeViewMenu()
{
	return NewMenu( MENU_HEXMERGEVIEW, IDR_MERGEDOCTYPE);
}

/**
 * @brief Create new Image compare (CImgMergeView) menu.
 */
HMENU CMainFrame::NewImgMergeViewMenu()
{
	return NewMenu( MENU_IMGMERGEVIEW, IDR_MERGEDOCTYPE);
}

/**
 * @brief Create new Webpage compare (CWebPageMergeView) menu.
 */
HMENU CMainFrame::NewWebPageDiffViewMenu()
{
	return NewMenu( MENU_WEBPAGEDIFFVIEW, IDR_MERGEDOCTYPE);
}

/**
 * @brief Create new File compare (COpenView) menu.
 */
HMENU CMainFrame::NewOpenViewMenu()
{
	return NewMenu( MENU_OPENVIEW, IDR_MAINFRAME);
}

/**
 * @brief This handler ensures that the popup menu items are drawn correctly.
 */
void CMainFrame::OnMeasureItem(int nIDCtl,
	LPMEASUREITEMSTRUCT lpMeasureItemStruct)
{
	bool setflag = false;
	if (lpMeasureItemStruct->CtlType == ODT_MENU)
	{
		if (IsMenu(reinterpret_cast<HMENU>(static_cast<uintptr_t>(lpMeasureItemStruct->itemID))))
		{
			CMenu* cmenu =
				CMenu::FromHandle(reinterpret_cast<HMENU>(static_cast<uintptr_t>(lpMeasureItemStruct->itemID)));

			if (m_pMenus[MENU_DEFAULT]->IsMenu(cmenu))
			{
				m_pMenus[MENU_DEFAULT]->MeasureItem(lpMeasureItemStruct);
				setflag = true;
			}
		}
	}

	if (!setflag)
		__super::OnMeasureItem(nIDCtl, lpMeasureItemStruct);
}

/**
 * @brief This handler ensures that keyboard shortcuts work.
 */
LRESULT CMainFrame::OnMenuChar(UINT nChar, UINT nFlags, 
	CMenu* pMenu) 
{
	LRESULT lresult;
	if(m_pMenus[MENU_DEFAULT]->IsMenu(pMenu))
		lresult=BCMenu::FindKeyboardShortcut(nChar, nFlags, pMenu);
	else
		lresult=__super::OnMenuChar(nChar, nFlags, pMenu);
	return lresult;
}

/**
 * @brief This handler updates the menus from time to time.
 */
void CMainFrame::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu) 
{
	if (!bSysMenu)
	{
		if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		{
			PathContext paths;
			for (int i = 0; i < pMergeDoc->GetFileCount(); ++i)
				paths.SetPath(i, pMergeDoc->GetPath(i));
			String filteredFilenames = strutils::join(paths.begin(), paths.end(), _T("|"));
			unsigned topMenuId = pPopupMenu->GetMenuItemID(0);
			if (topMenuId == ID_MERGE_COMPARE_TEXT)
			{
				CMenu* pMenu = pPopupMenu;
				// empty the menu
				for (int i = pMenu->GetMenuItemCount() - 1; i > (ID_MERGE_COMPARE_FOLDER - ID_MERGE_COMPARE_TEXT); --i)
					pMenu->DeleteMenu(i, MF_BYPOSITION);

				PluginMenu::AppendPluginMenus(pMenu, pMergeDoc->GetUnpacker(), filteredFilenames, FileTransform::UnpackerEventNames,
					PluginMenu::AddAllMenu|PluginMenu::AddSelectMenu, ID_UNPACKERS_FIRST);
			}
			else if (topMenuId == ID_NO_EDIT_SCRIPTS)
			{
				CMenu* pMenu = pPopupMenu;
				ASSERT(pMenu != nullptr);

				// empty the menu
				int i = pMenu->GetMenuItemCount();
				while (i--)
					pMenu->DeleteMenu(0, MF_BYPOSITION);

				PluginMenu::AppendPluginMenus(pMenu, nullptr, filteredFilenames, FileTransform::EditorScriptEventNames, 0, ID_SCRIPT_FIRST);
			}
			else if (topMenuId == ID_PLUGINS_LIST)
			{
				for (int j = 0; j < 5; j++)
				{
					CMenu* pMenu = nullptr;
					if (j == 0)
						pMenu = pPopupMenu->GetSubMenu(11);
					else if (j == 1)
						pMenu = pPopupMenu->GetSubMenu(14);
					else if (j == 2)
						pMenu = pPopupMenu->GetSubMenu(17);
					else if (j == 3)
						pMenu = pPopupMenu->GetSubMenu(pPopupMenu->GetMenuItemCount() - 5);
					else
					{
						pMenu = pPopupMenu->GetSubMenu(pPopupMenu->GetMenuItemCount() - 3);
						if (pMenu)
							pMenu = pMenu->GetSubMenu(0);
					}
					ASSERT(pMenu != nullptr);

					// empty the menu
					int i = pMenu->GetMenuItemCount();
					while (i--)
						pMenu->DeleteMenu(0, MF_BYPOSITION);

					if (j == 0)
						PluginMenu::AppendPluginMenus(pMenu, pMergeDoc->GetUnpacker(), filteredFilenames, FileTransform::UnpackerEventNames, 0, ID_UNPACKERS_FIRST);
					else if (j == 1)
						PluginMenu::AppendPluginMenus(pMenu, pMergeDoc->GetPrediffer(), filteredFilenames, FileTransform::PredifferEventNames,
							PluginMenu::FlattenMenu, ID_PREDIFFERS_FIRST);
					else if (j == 2)
						PluginMenu::AppendPluginMenus(pMenu, pMergeDoc->GetAligner(), filteredFilenames, FileTransform::AlignerEventNames,
							PluginMenu::FlattenMenu, ID_ALIGNERS_FIRST);
					else if (j == 3)
						PluginMenu::AppendPluginMenus(pMenu, nullptr, filteredFilenames, FileTransform::EditorScriptEventNames, 0, ID_SCRIPT_FIRST);
					else
						PluginMenu::AppendPluginMenus(pMenu, pMergeDoc->GetEditorScript(), filteredFilenames, FileTransform::EditorScriptEventNames, 0, ID_SCRIPT_FOR_COPYING_FIRST);
				}
			}
		}

		CMDIFrameWnd::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
		if (BCMenu::IsMenu(pPopupMenu))
		{
			BCMenu::UpdateMenu(pPopupMenu);
		}
	}
	else
	{
		CMDIFrameWnd::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
	}
}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame message handlers

void CMainFrame::OnFileOpen() 
{
	DoFileOrFolderOpen();
}

/**
 * @brief Check for BOM, and also, if bGuessEncoding, try to deduce codepage
 *
 * Unpacks info from FileLocation & delegates all work to codepage_detect module
 */
static void
FileLocationGuessEncodings(FileLocation & fileloc, int iGuessEncoding)
{
	fileloc.encoding = codepage_detect::Guess(fileloc.filepath, iGuessEncoding);
}

static int DetectWindowTypeFromURL(const String& url)
{
	const auto ary = strutils::split(url, _T('#'));
	StringView fragment = ary.empty() ? _T("") : ary[ary.size() - 1];
	if (fragment == _T("type=text"))
		return ID_MERGE_COMPARE_TEXT;
	else if (fragment == _T("type=table"))
		return ID_MERGE_COMPARE_TABLE;
	else if (fragment == _T("type=binary"))
		return ID_MERGE_COMPARE_HEX;
	else if (fragment == _T("type=image"))
		return ID_MERGE_COMPARE_IMAGE;
	else if (fragment == _T("type=webpage"))
		return ID_MERGE_COMPARE_WEBPAGE;
	else if (fragment == _T("type=archive") || fragment == _T("type=folder"))
		return ID_MERGE_COMPARE_FOLDER;
	else
		return -1;
}

bool CMainFrame::ShowAutoMergeDoc(UINT nID, IDirDoc * pDirDoc,
	int nFiles, const FileLocation ifileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenParams* pOpenParams /*= nullptr*/)
{
	if (sReportFile.empty() && CompareFilesIfFilesAreLarge(pDirDoc, nFiles, ifileloc))
		return false;

	String unpackedFileExtension;
	if ((infoUnpacker || FileTransform::AutoUnpacking) && GetOptionsMgr()->GetBool(OPT_PLUGINS_ENABLED))
	{
		std::vector<String> filepaths(nFiles);
		std::transform(ifileloc, ifileloc + nFiles, filepaths.begin(),
			[](auto& file) { return file.filepath; });
		String filteredFilenames = strutils::join(filepaths.begin(), filepaths.end(), _T("|"));
		int preferredWindowType = -1;
		PackingInfo infoUnpacker2;
		unpackedFileExtension = (infoUnpacker ? infoUnpacker : &infoUnpacker2)
			->GetUnpackedFileExtension(-1, filteredFilenames, preferredWindowType);
		if (static_cast<int>(nID) <= 0 && preferredWindowType >= 0)
			nID = ID_MERGE_COMPARE_TEXT + preferredWindowType;
	}
	if (nID <= 0)
	{
		for (int pane = 0; pane < nFiles; ++pane)
		{
			if (paths::IsURL(ifileloc[pane].filepath))
			{
				int nID2 = DetectWindowTypeFromURL(ifileloc[pane].filepath);
				if (nID2 > 0)
					nID = nID2;
			}
		}
	}
	FileFilterHelper filterImg, filterBin;
	const String& imgPatterns = GetOptionsMgr()->GetString(OPT_CMP_IMG_FILEPATTERNS);
	filterImg.SetMaskOrExpression(imgPatterns);
	const String& binPatterns = GetOptionsMgr()->GetString(OPT_CMP_BIN_FILEPATTERNS);
	filterBin.SetMaskOrExpression(binPatterns);
	for (int pane = 0; pane < nFiles; ++pane)
	{
		if (CWebPageDiffFrame::MatchURLPattern(ifileloc[pane].filepath))
			return ShowWebDiffDoc(pDirDoc, nFiles, ifileloc, dwFlags, strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenWebPageParams*>(pOpenParams));
		String filepath = ifileloc[pane].filepath + unpackedFileExtension;
		if (!imgPatterns.empty() && filterImg.includeFile(filepath) && CImgMergeFrame::IsLoadable())
			return ShowImgMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags, strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenImageFileParams *>(pOpenParams));
		else if (!binPatterns.empty() && filterBin.includeFile(filepath) && CHexMergeView::IsLoadable())
			return ShowHexMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags, strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenBinaryFileParams *>(pOpenParams));
	}
	switch (std::abs(static_cast<int>(nID)))
	{
	case ID_MERGE_COMPARE_TEXT:
		return ShowTextMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenTextFileParams*>(pOpenParams));
	case ID_MERGE_COMPARE_TABLE:
		return ShowTableMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenTextFileParams*>(pOpenParams));
	case ID_MERGE_COMPARE_HEX:
		return ShowHexMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenBinaryFileParams*>(pOpenParams));
	case ID_MERGE_COMPARE_IMAGE:
		return ShowImgMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenImageFileParams*>(pOpenParams));
	case ID_MERGE_COMPARE_WEBPAGE:
		return ShowWebDiffDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenWebPageParams*>(pOpenParams));
	case ID_MERGE_COMPARE_FOLDER:
		return ShowDirDoc(nullptr, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenFolderParams*>(pOpenParams));
	default:
		return ShowTextOrTableMergeDoc({}, pDirDoc, nFiles, ifileloc, dwFlags, strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenTextFileParams*>(pOpenParams));
	}
}
bool CMainFrame::CompareFilesIfFilesAreLarge(IDirDoc* pDirDoc, int nFiles, const FileLocation ifileloc[])
{
	IDirDoc* pDirDoc2 = pDirDoc ? pDirDoc : static_cast<CDirDoc*>(theApp.GetDirTemplate()->CreateNewDocument());
	bool result = pDirDoc2->CompareFilesIfFilesAreLarge(nFiles, ifileloc);
	if (pDirDoc2 != pDirDoc)
		delete static_cast<CDirDoc*>(pDirDoc2);
	return result;
}

bool CMainFrame::ShowMergeDoc(UINT nID, IDirDoc* pDirDoc,
	int nFiles, const FileLocation ifileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenParams* pOpenParams /*= nullptr*/)
{
	switch (nID)
	{
	case ID_MERGE_COMPARE_TEXT:
		return ShowTextMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner,
			dynamic_cast<const OpenTextFileParams*>(pOpenParams));
	case ID_MERGE_COMPARE_TABLE:
		return ShowTableMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner,
			dynamic_cast<const OpenTextFileParams*>(pOpenParams));
	case ID_MERGE_COMPARE_HEX:
		return ShowHexMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner,
			dynamic_cast<const OpenBinaryFileParams*>(pOpenParams));
	case ID_MERGE_COMPARE_IMAGE:
		return ShowImgMergeDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner,
			dynamic_cast<const OpenImageFileParams*>(pOpenParams));
	case ID_MERGE_COMPARE_WEBPAGE:
		return ShowWebDiffDoc(pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner,
			dynamic_cast<const OpenWebPageParams*>(pOpenParams));
	case ID_MERGE_COMPARE_FOLDER:
		return ShowDirDoc(nullptr, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner,
			dynamic_cast<const OpenFolderParams*>(pOpenParams));
	default:
		return ShowAutoMergeDoc(nID, pDirDoc, nFiles, ifileloc, dwFlags,
			strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, pOpenParams);
	}
}

std::array<bool, 3> GetROFromFlags(int nFiles, const fileopenflags_t dwFlags[])
{
	std::array<bool, 3> bRO = { false, false, false };
	for (int pane = 0; pane < nFiles; pane++)
	{
		if (dwFlags)
			bRO[pane] = ((dwFlags[pane] & FFILEOPEN_READONLY) > 0);
	}
	return bRO;
}

int GetActivePaneFromFlags(int nFiles, const fileopenflags_t dwFlags[])
{
	int nActivePane = -1;
	for (int pane = 0; pane < nFiles; ++pane)
	{
		if (dwFlags && (dwFlags[pane] & FFILEOPEN_SETFOCUS))
			nActivePane = pane;
	}
	return nActivePane;
}

static void SetReportOptions(CFileCmpReport::Options& options)
{
	options.includeAllImagePages = GetOptionsMgr()->GetBool(OPT_REPORTFILES_INCLUDEALLIMAGEPAGES);
	options.darkMode = DarkMode::isEnabled();
	CDC dc;
	dc.CreateDC(_T("DISPLAY"), nullptr, nullptr, nullptr);
	options.fontSize = -theApp.m_lfDiff.lfHeight * 72.0 / dc.GetDeviceCaps(LOGPIXELSY);
}

 void CMainFrame::GenerateDocumentReport(const std::vector<IMergeDoc*>& docs, const String& sReportFile)
{
	if (sReportFile.empty())
		return;
	String sError;
	CFileCmpReport::Options options;
	SetReportOptions(options);
	if (!CFileCmpReport::GenerateDocumentReport(docs, sReportFile, options, sError))
		RootLogger::Error(sError);
}

/**
 * @brief Creates new MergeDoc instance and shows documents.
 * @param [in] pDirDoc Dir compare document to create a new Merge document for.
 * @param [in] ifilelocLeft Left side file location info.
 * @param [in] ifilelocRight Right side file location info.
 * @param [in] dwLeftFlags Left side flags.
 * @param [in] dwRightFlags Right side flags.
 * @param [in] infoUnpacker Plugin info.
 * @return success/failure
 */
bool CMainFrame::ShowTextOrTableMergeDoc(std::optional<bool> table, IDirDoc * pDirDoc,
	int nFiles, const FileLocation ifileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenTextFileParams* pOpenParams /*= nullptr*/)
{
	CMultiDocTemplate* pDiffTemplate = theApp.GetDiffTemplate();
	if (m_pMenus[MENU_MERGEVIEW] == nullptr)
		pDiffTemplate->m_hMenuShared = NewMergeViewMenu();
	CMergeDoc * pMergeDoc = GetMergeDocForDiff<CMergeDoc>(pDiffTemplate, pDirDoc, nFiles,
		table.value_or(false) ? IMergeDoc::DocumentType::Table : IMergeDoc::DocumentType::Text, false);

	// Make local copies, so we can change encoding if we guess it below
	FileLocation fileloc[3];
	std::copy_n(ifileloc, nFiles, fileloc);

	ASSERT(pMergeDoc != nullptr);		// must ASSERT to get an answer to the question below ;-)
	if (pMergeDoc == nullptr)
		return false; // when does this happen ?

	// if an unpacker is selected, it must be used during LoadFromFile
	// MergeDoc must memorize it for SaveToFile
	// Warning : this unpacker may differ from the pDirDoc one
	// (through menu : "Plugins"->"Open with unpacker")
	pMergeDoc->SetUnpacker(infoUnpacker);
	pMergeDoc->SetPrediffer(infoPrediffer);
	pMergeDoc->SetAligner(infoAligner);

	// detect codepage
	int iGuessEncodingType = GetOptionsMgr()->GetInt(OPT_CP_DETECT);
	for (int pane = 0; pane < nFiles; pane++)
	{
		if (fileloc[pane].encoding.m_unicoding == -1)
			fileloc[pane].encoding.m_unicoding = ucr::NONE;
		if (fileloc[pane].encoding.m_unicoding == ucr::NONE && fileloc[pane].encoding.m_codepage == -1)
		{
			FileLocationGuessEncodings(fileloc[pane], iGuessEncodingType);
		}
	}

	pMergeDoc->SetEnableTableEditing(table);
	if (pOpenParams && !pOpenParams->m_sDisplayFilter.empty())
		pMergeDoc->SetDisplayLineFilter(pOpenParams->m_sDisplayFilter);
	if (pOpenParams && table.value_or(false))
	{
		TableProps props = CMergeDoc::MakeTablePropertiesByFileName(
			pOpenParams->m_fileExt.empty() ? fileloc[0].filepath : pOpenParams->m_fileExt, true, false);
		if (const auto* pOpenTableFileParams = dynamic_cast<const OpenTableFileParams*>(pOpenParams))
		{
			props.delimiter = pOpenTableFileParams->m_tableDelimiter.value_or(props.delimiter);
			props.quote = pOpenTableFileParams->m_tableQuote.value_or(props.quote);
			props.allowNewlinesInQuotes = pOpenTableFileParams->m_tableAllowNewlinesInQuotes.value_or(props.allowNewlinesInQuotes);
		}
		pMergeDoc->SetPreparedTableProperties(props);
	}

	// Note that OpenDocs() takes care of closing compare window when needed.
	bool bResult = pMergeDoc->OpenDocs(nFiles, fileloc, GetROFromFlags(nFiles, dwFlags).data(), strDesc);
	if (bResult)
	{
		if (CMergeEditFrame *pFrame = pMergeDoc->GetParentFrame())
			if (!pFrame->IsActivated())
				pFrame->InitialUpdateFrame(pMergeDoc, true);
	}
	else
	{
		return false;
	}

	if (pOpenParams && !pOpenParams->m_fileExt.empty())
		pMergeDoc->SetTextType(pOpenParams->m_fileExt);

	if (pOpenParams && !pOpenParams->m_sDisplayFilter.empty())
		pMergeDoc->SyncDisplayLineFilterUI();

	bool bShowMergeResultPane = false;
	bool bAutoMerge = false;
	int nMergeBasePane = 1;

	for (int pane = 0; pane < nFiles; pane++)
	{
		if (dwFlags)
		{
			bool bModified = (dwFlags[pane] & FFILEOPEN_MODIFIED) > 0;
			if (bModified)
			{
				pMergeDoc->m_ptBuf[pane]->SetModified(true);
				pMergeDoc->UpdateHeaderPath(pane);
			}
			if (nFiles == 3 && ((dwFlags[pane] & FFILEOPEN_AUTOMERGE) || (dwFlags[pane] & FFILEOPEN_SETFOCUS)))
			{
				nMergeBasePane = 2 - pane;
				bAutoMerge = (dwFlags[pane] & FFILEOPEN_AUTOMERGE) != 0;
				bShowMergeResultPane = GetOptionsMgr()->GetBool(OPT_MERGE_RESULT_PANE_ENABLED);
			}
		}
	}

	if (pOpenParams && !pOpenParams->m_strSaveAsPath.empty())
	{
		const String& strSaveAsPath = pOpenParams->m_strSaveAsPath;
		if (GetOptionsMgr()->GetBool(OPT_MERGE_RESULT_PANE_ENABLED))
			pMergeDoc->SetMergeResultSavePath(strSaveAsPath);
		else
			pMergeDoc->SetSaveAsPath(strSaveAsPath);
		if (!bShowMergeResultPane)
			bShowMergeResultPane = GetOptionsMgr()->GetBool(OPT_MERGE_RESULT_PANE_ENABLED);
	}
	pMergeDoc->MoveOnLoad(
		GetActivePaneFromFlags(nFiles, dwFlags),
		pOpenParams ? pOpenParams->m_line : -1,
		true,
		pOpenParams ? pOpenParams->m_char: -1);

	if (bShowMergeResultPane)
		pMergeDoc->StartMergeSession(nFiles == 2 ? 0 : nMergeBasePane, bAutoMerge, false);
	else if (bAutoMerge)
		pMergeDoc->DoAutoMerge(2 - nMergeBasePane);

	if (!sReportFile.empty())
		GenerateDocumentReport({ pMergeDoc }, sReportFile);

	return true;
}

bool CMainFrame::ShowTextMergeDoc(IDirDoc* pDirDoc,
	int nFiles, const FileLocation ifileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenTextFileParams* pOpenParams /*= nullptr*/)
{
	return ShowTextOrTableMergeDoc(false, pDirDoc, nFiles, ifileloc, dwFlags, strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, pOpenParams); 
}

bool CMainFrame::ShowTableMergeDoc(IDirDoc* pDirDoc,
	int nFiles, const FileLocation ifileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenTextFileParams* pOpenParams /*= nullptr*/)
{
	return ShowTextOrTableMergeDoc(true, pDirDoc, nFiles, ifileloc, dwFlags, strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, pOpenParams);
}

bool CMainFrame::ShowHexMergeDoc(IDirDoc * pDirDoc, int nFiles, const FileLocation fileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenBinaryFileParams* pOpenParams /*= nullptr*/)
{
	CMultiDocTemplate* pHexMergeTemplate = theApp.GetHexMergeTemplate();
	if (m_pMenus[MENU_HEXMERGEVIEW] == nullptr)
		pHexMergeTemplate->m_hMenuShared = NewHexMergeViewMenu();
	CHexMergeDoc *pHexMergeDoc = GetMergeDocForDiff<CHexMergeDoc>(pHexMergeTemplate, pDirDoc, nFiles, IMergeDoc::DocumentType::Binary);
	if (pHexMergeDoc == nullptr)
		return false;

	pHexMergeDoc->SetUnpacker(infoUnpacker);

	if (!pHexMergeDoc->OpenDocs(nFiles, fileloc, GetROFromFlags(nFiles, dwFlags).data(), strDesc))
		return false;

	pHexMergeDoc->MoveOnLoad(GetActivePaneFromFlags(nFiles, dwFlags));
	
	if (pOpenParams && !pOpenParams->m_strSaveAsPath.empty())
		pHexMergeDoc->SetSaveAsPath(pOpenParams->m_strSaveAsPath);

	if (!sReportFile.empty())
		GenerateDocumentReport({ pHexMergeDoc }, sReportFile);

	return true;
}

bool CMainFrame::ShowImgMergeDoc(IDirDoc * pDirDoc, int nFiles, const FileLocation fileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenImageFileParams* pOpenParams /*= nullptr*/)
{
	CImgMergeFrame *pImgMergeFrame = new CImgMergeFrame();
	if (!CImgMergeFrame::menu.m_hMenu)
		CImgMergeFrame::menu.m_hMenu = NewImgMergeViewMenu();
	pImgMergeFrame->SetSharedMenu(CImgMergeFrame::menu.m_hMenu);
	pImgMergeFrame->SetUnpacker(infoUnpacker);
	if (pDirDoc)
	{
		pImgMergeFrame->SetDirDoc(pDirDoc);
		pDirDoc->AddMergeDoc(pImgMergeFrame);
	}
		
	if (!pImgMergeFrame->OpenDocs(nFiles, fileloc, GetROFromFlags(nFiles, dwFlags).data(), strDesc, this))
		return false;

	for (int pane = 0; pane < nFiles; pane++)
	{
		if (dwFlags && (dwFlags[pane] & FFILEOPEN_AUTOMERGE))
			pImgMergeFrame->DoAutoMerge(pane);
	}

	pImgMergeFrame->MoveOnLoad(GetActivePaneFromFlags(nFiles, dwFlags));

	if (pOpenParams && !pOpenParams->m_strSaveAsPath.empty())
		pImgMergeFrame->SetSaveAsPath(pOpenParams->m_strSaveAsPath);

	if (!sReportFile.empty())
		GenerateDocumentReport({ pImgMergeFrame }, sReportFile);

	return true;
}

bool CMainFrame::ShowWebDiffDoc(IDirDoc * pDirDoc, int nFiles, const FileLocation fileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenWebPageParams* pOpenParams /*= nullptr*/)
{
	CWebPageDiffFrame *pWebPageMergeFrame = new CWebPageDiffFrame();
	if (!CWebPageDiffFrame::menu.m_hMenu)
		CWebPageDiffFrame::menu.m_hMenu = NewWebPageDiffViewMenu();
	pWebPageMergeFrame->SetSharedMenu(CWebPageDiffFrame::menu.m_hMenu);
	pWebPageMergeFrame->SetUnpacker(infoUnpacker);
	if (pDirDoc)
	{
		pWebPageMergeFrame->SetDirDoc(pDirDoc);
		pDirDoc->AddMergeDoc(pWebPageMergeFrame);
	}
		
	bool completed = false, result = false;
	if (!pWebPageMergeFrame->OpenDocs(nFiles, fileloc, GetROFromFlags(nFiles, dwFlags).data(), strDesc, this, 
		[&completed]() { completed = true; }))
		return false;

	WaitAndDoMessageLoop(completed, 0);

	pWebPageMergeFrame->MoveOnLoad(GetActivePaneFromFlags(nFiles, dwFlags));

	if (!sReportFile.empty())
		GenerateDocumentReport({ pWebPageMergeFrame }, sReportFile);

	return true;
}

bool CMainFrame::ShowTextMergeDoc(IDirDoc* pDirDoc, int nBuffers, const String text[],
		const String strDesc[], const String& strFileExt, const OpenTextFileParams* pOpenParams /*= nullptr*/)
{
	FileLocation fileloc[3];
	fileopenflags_t dwFlags[3] = {};
	m_tempFiles.reserve(nBuffers);
	for (int nBuffer = 0; nBuffer < nBuffers; ++nBuffer)
	{
		auto wTemp = std::make_shared<TempFile>(TempFile());
		String workFile = wTemp->Create(_T("text_"), strFileExt);
		m_tempFiles.push_back(wTemp);
		wTemp->Create(_T(""), strFileExt);
		UniStdioFile file;
		if (file.OpenCreateUtf8(workFile))
		{
			file.WriteString(text[nBuffer]);
		}
		fileloc[nBuffer].setPath(workFile);
	}
	return ShowTextMergeDoc(pDirDoc, nBuffers, fileloc, dwFlags, strDesc, _T(""), nullptr, nullptr, nullptr, pOpenParams);
}

bool CMainFrame::ShowDirDoc(IDirDoc * pDirDoc, int nFiles, const FileLocation fileloc[],
	const fileopenflags_t dwFlags[], const String strDesc[], const String& sReportFile /*= _T("")*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenFolderParams* pOpenParams /*= nullptr*/, CTempPathContext *pTempPathContext /*= nullptr*/)
{
	const bool bOldArchiveEnable = GetOptionsMgr()->GetBool(OPT_ARCHIVE_ENABLE);
	const bool bOldArchiveProbeType = GetOptionsMgr()->GetBool(OPT_ARCHIVE_PROBETYPE);

	GetOptionsMgr()->SaveOption(OPT_ARCHIVE_ENABLE, true);
	GetOptionsMgr()->SaveOption(OPT_ARCHIVE_PROBETYPE, true);
	Merge7zInitFlags();

	auto guard = make_scope_exit([&bOldArchiveEnable, &bOldArchiveProbeType]() {
			GetOptionsMgr()->SaveOption(OPT_ARCHIVE_ENABLE, bOldArchiveEnable);
			GetOptionsMgr()->SaveOption(OPT_ARCHIVE_PROBETYPE, bOldArchiveProbeType);
			Merge7zInitFlags();
		});

	Merge7zFormatMergePluginScope scope(infoUnpacker);

	// Convert FileLocation array to PathContext
	PathContext paths;
	for (int i = 0; i < nFiles; ++i)
		paths.SetPath(i, fileloc[i].filepath);

	// Get read-only flags
	std::array<bool, 3> bRO = GetROFromFlags(nFiles, dwFlags);

	// Determine recursion setting
	bool bRecurse2 = (pOpenParams && pOpenParams->m_bRecurse.has_value())
		? *pOpenParams->m_bRecurse 
		: GetOptionsMgr()->GetBool(OPT_CMP_INCLUDE_SUBDIRS);

	// Decompress archives if needed and pTempPathContext is not provided
	CTempPathContext *pTempPathContext2 = pTempPathContext;
	if (pTempPathContext2 == nullptr)
	{
		// Add trailing '\' for directories if missing
		for (int i = 0; i < nFiles; ++i)
		{
			if (!paths::EndsWithSlash(paths[i]) && !IsArchiveFile(paths[i]))
				paths.SetPath(i, paths::AddTrailingSlash(paths[i]));
		}

		DecompressResult res = DecompressArchive(m_hWnd, paths);
		if (FAILED(res.hr))
		{
			int ans = AfxMessageBox(I18n::LoadString(IDS_FAILED_EXTRACT_ARCHIVE_FILES).c_str(), MB_YESNO | MB_DONT_ASK_AGAIN | MB_ICONWARNING, IDS_FAILED_EXTRACT_ARCHIVE_FILES);
			if (ans != IDYES)
			{
				delete res.pTempPathContext;
				return false;
			}
		}
		if (res.pTempPathContext)
		{
			paths = res.files;
			pTempPathContext2 = res.pTempPathContext;
		}
	}

	// Create new DirDoc if not provided
	CDirDoc* pDirDoc2 = static_cast<CDirDoc*>(pDirDoc);
	if (pDirDoc2 == nullptr)
	{
		CMultiDocTemplate* pDirTemplate = theApp.GetDirTemplate();
		CDirDoc::m_nDirsTemp = nFiles;
		if (m_pMenus[MENU_DIRVIEW] == nullptr)
			pDirTemplate->m_hMenuShared = NewDirViewMenu();
		pDirDoc2 = static_cast<CDirDoc*>(pDirTemplate->OpenDocumentFile(nullptr));
		if (pDirDoc2 == nullptr)
		{
			if (pTempPathContext == nullptr)
				delete pTempPathContext2;
			return false;
		}
	}

	// Initialize the comparison
	pDirDoc2->InitCompare(paths, bRecurse2, pTempPathContext2);

	// Apply OpenFolderParams if provided
	if (pOpenParams)
		pDirDoc2->SetHiddenItems(pOpenParams->m_hiddenItems);

	// Set report file, descriptions, and title
	pDirDoc2->SetReportFile(sReportFile);
	pDirDoc2->SetDescriptions(strDesc);
	pDirDoc2->SetTitle(nullptr);

	// Set read-only flags for each pane
	for (int i = 0; i < nFiles; ++i)
		pDirDoc2->SetReadOnly(i, bRO[i]);

	if (pOpenParams && !pOpenParams->m_sDisplayFilter.empty())
	{
		if (CDirView* pDirView = pDirDoc2->GetMainView())
			pDirView->SetDisplayFileFilter(pOpenParams->m_sDisplayFilter);
	}

	// Start the comparison
	pDirDoc2->Rescan();

	if (pOpenParams && !pOpenParams->m_sDisplayFilter.empty())
	{
		if (CDirView* pDirView = pDirDoc2->GetMainView())
			pDirView->SyncDisplayFileFilterUI();
	}

	return true;
}

/**
 * @brief Show GNU licence information in notepad (local file) or in Web Browser
 */
void CMainFrame::OnHelpGnulicense() 
{
	const String spath = paths::ConcatPath(env::GetProgPath(), LicenseFile);
	shell::OpenFileOrUrl(spath.c_str(), LicenceUrl);
}

/**
 * @brief Opens Options-dialog and saves changed options
 */
void CMainFrame::OnOptions() 
{
	const DarkMode::DarkModeType dmType =
		WinMergeDarkMode::GetDarkModeType(GetOptionsMgr()->GetInt(OPT_COLOR_MODE));
	const bool sysColorHookEnabled = GetOptionsMgr()->GetBool(OPT_SYSCOLOR_HOOK_ENABLED);
	const String sysColorsSerialized = GetOptionsMgr()->GetString(OPT_SYSCOLOR_HOOK_COLORS);
	// Using singleton shared syntax colors
	CPreferencesDlg dlg(GetOptionsMgr(), theApp.GetMainSyntaxColors());
	INT_PTR rv = dlg.DoModal();

	if (rv == IDOK)
	{
		LANGID lang = static_cast<LANGID>(GetOptionsMgr()->GetInt(OPT_SELECTED_LANGUAGE));
		if (lang != theApp.m_pLangDlg->GetLangId())
		{
			theApp.m_pLangDlg->SetLanguage(lang, true);
	
			// Update status bar inicator texts
			I18n::SetIndicators(m_wndStatusBar, 0, 0);
	
			// Update the current menu
			ReloadMenu();
	
			// update the title text of the document
			UpdateDocTitle();

			UpdateResources();
		}

		CMergeApp::InitSyntaxParserFactories();

		// Set new temporary path
		theApp.SetupTempPath();

		// Set new filterpath
		theApp.GetGlobalFileFilter()->SetUserFilterPath(GetOptionsMgr()->GetString(OPT_FILTER_USERPATH));

		CCrystalTextView::RENDERING_MODE nRenderingMode = static_cast<CCrystalTextView::RENDERING_MODE>(GetOptionsMgr()->GetInt(OPT_RENDERING_MODE));
		CCrystalTextView::SetRenderingModeDefault(nRenderingMode);

		theApp.UpdateCodepageModule();

		strdiff::SetBreakChars(GetOptionsMgr()->GetString(OPT_BREAK_SEPARATORS).c_str());

		// make an attempt at rescanning any open diff sessions
		ApplyDiffOptions();

		// Update all dirdoc settings
		for (auto pDirDoc : GetAllDirDocs())
			pDirDoc->RefreshOptions();
		for (auto pHexMergeDoc : GetAllHexMergeDocs())
			pHexMergeDoc->RefreshOptions();
		for (auto pImgMergeFrame : GetAllImgMergeFrames())
			pImgMergeFrame->RefreshOptions();

		const DarkMode::DarkModeType dmTypeNew =
			WinMergeDarkMode::GetDarkModeType(GetOptionsMgr()->GetInt(OPT_COLOR_MODE));
		const bool colorModeChanged = dmType != dmTypeNew;
		if (sysColorHookEnabled != GetOptionsMgr()->GetBool(OPT_SYSCOLOR_HOOK_ENABLED) ||
		    sysColorsSerialized != GetOptionsMgr()->GetString(OPT_SYSCOLOR_HOOK_COLORS) ||
			colorModeChanged)
		{
			DarkMode::setDarkModeConfigEx(static_cast<UINT>(dmTypeNew));
			DarkMode::setDefaultColors(true);
			DarkMode::setDarkTitleBarEx(m_hWnd, true);
			CMergeApp::ReloadCustomSysColors();
			AfxGetMainWnd()->SendMessage(WM_SYSCOLORCHANGE);
			AfxGetMainWnd()->SendMessage(WM_SETTINGCHANGE, 0, reinterpret_cast<LPARAM>(_T("ImmersiveColorSet")));
			RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE | RDW_ALLCHILDREN);
		}
	}
}

static void AppendComparisonCommandLineParams(
	String& params,
	UINT nID,
	const CMainFrame::OpenParams* pOpenParams,
	const PackingInfo* infoUnpacker,
	const PrediffingInfo* infoPrediffer,
	const AligningInfo* infoAligner)
{
	// Add comparison type parameter
	switch (nID)
	{
	case ID_MERGE_COMPARE_TEXT:    params += _T("/t text "); break;
	case ID_MERGE_COMPARE_TABLE:   params += _T("/t table "); break;
	case ID_MERGE_COMPARE_HEX:     params += _T("/t binary "); break;
	case ID_MERGE_COMPARE_IMAGE:   params += _T("/t image "); break;
	case ID_MERGE_COMPARE_WEBPAGE: params += _T("/t webpage "); break;
	case ID_MERGE_COMPARE_FOLDER:  params += _T("/t folder "); break;
	}

	// Add OpenParams
	if (pOpenParams)
	{
		if (const auto* pOpenTextFileParams = dynamic_cast<const CMainFrame::OpenTextFileParams*>(pOpenParams))
		{
			if (pOpenTextFileParams->m_line >= 0)
				params += strutils::format(_T("/l %d "), pOpenTextFileParams->m_line + 1);
			if (!pOpenTextFileParams->m_fileExt.empty())
				params += _T("/fileext ") + pOpenTextFileParams->m_fileExt + _T(" ");
		}
		if (const auto* pOpenTableFileParams = dynamic_cast<const CMainFrame::OpenTableFileParams*>(pOpenParams))
		{
			if (pOpenTableFileParams->m_tableDelimiter.has_value())
			{
				String delim = strutils::to_charstr(*pOpenTableFileParams->m_tableDelimiter);
				if (*pOpenTableFileParams->m_tableDelimiter == '\'')
					delim = _T("sq");
				else if (*pOpenTableFileParams->m_tableDelimiter == '"')
					delim = _T("dq");
				params += strutils::format(_T("/table-delimiter %s "), delim);
			}
			if (pOpenTableFileParams->m_tableQuote.has_value())
			{
				String quote = strutils::to_charstr(*pOpenTableFileParams->m_tableQuote);
				if (*pOpenTableFileParams->m_tableDelimiter == '\'')
					quote = _T("sq");
				else if (*pOpenTableFileParams->m_tableDelimiter == '"')
					quote = _T("dq");
				params += strutils::format(_T("/table-quote %s "), quote);
			}
			if (pOpenTableFileParams->m_tableAllowNewlinesInQuotes.has_value())
				params += strutils::format(_T("/table-allownewlinesinquotes %d "), *pOpenTableFileParams->m_tableAllowNewlinesInQuotes);
		}
	}

	// Add unpacker
	if (infoUnpacker && !infoUnpacker->GetPluginPipeline().empty())
	{
		String pipeline = infoUnpacker->GetPluginPipeline();
		strutils::replace(pipeline, _T("\""), _T("\"\""));
		params += _T("/unpacker \"") + pipeline + _T("\" ");
	}

	// Add prediffer
	if (infoPrediffer && !infoPrediffer->GetPluginPipeline().empty())
	{
		String pipeline = infoPrediffer->GetPluginPipeline();
		strutils::replace(pipeline, _T("\""), _T("\"\""));
		params += _T("/prediffer \"") + pipeline + _T("\" ");
	}

	// Add aligner
	if (infoAligner && !infoAligner->GetPluginPipeline().empty())
	{
		String pipeline = infoAligner->GetPluginPipeline();
		strutils::replace(pipeline, _T("\""), _T("\"\""));
		params += _T("/aligner \"") + pipeline + _T("\" ");
	}
}

static bool AddToRecentDocs(const PathContext& paths,
	const unsigned flags[], const String desc[],
	const String& filter,
	const PackingInfo *infoUnpacker,
	const PrediffingInfo *infoPrediffer,
	const AligningInfo *infoAligner,
	UINT nID, const CMainFrame::OpenParams *pOpenParams,
	bool isSelfCompare = false)
{
	ASSERT(paths.GetSize() <= 3);

	String params, title;

	// Self-compare mode
	if (isSelfCompare)
	{
		params = _T("/self-compare ");

		const tchar_t* lmr = _T("lr");
		for (int nIndex = 0; nIndex < 2; ++nIndex)
		{
			if (desc && !desc[nIndex].empty())
			{
				String desc2 = desc[nIndex];
				strutils::replace(desc2, _T("\""), _T("\"\""));
				params += strutils::format(_T("/d%c \"%s\" "), lmr[nIndex], desc2);
			}
		}

		// Add file path
		params += _T("\"") + paths[0] + _T("\" ");

		// Add common comparison parameters
		AppendComparisonCommandLineParams(params, nID, pOpenParams, infoUnpacker, infoPrediffer, infoAligner);

		// Create title
		String path = paths[0];
		paths::normalize(path);
		title = paths::FindFileName(path);
	}
	else
	{
		// Normal multi-file comparison mode
		const tchar_t *lmr = (paths.GetSize() == 2) ? _T("lr") : _T("lmr");
		for (int nIndex = 0; nIndex < paths.GetSize(); ++nIndex)
		{
			if (flags)
			{
				if (flags[nIndex] & FFILEOPEN_READONLY)
					params += strutils::format(_T("/w%c "), lmr[nIndex]);
				if (flags[nIndex] & FFILEOPEN_SETFOCUS)
					params += strutils::format(_T("/f%c "), lmr[nIndex]);
				if (flags[nIndex] & FFILEOPEN_AUTOMERGE)
					params += strutils::format(_T("/a%c "), lmr[nIndex]);
			}
			if (desc && !desc[nIndex].empty())
			{
				String desc2 = desc[nIndex];
				strutils::replace(desc2, _T("\""), _T("\"\""));
				params += strutils::format(_T("/d%c \"%s\" "), lmr[nIndex], desc2);
			}
			params += _T("\"") + paths[nIndex] + _T("\" ");

			String path = paths[nIndex];
			paths::normalize(path);
			title += paths::FindFileName(path);
			if (nIndex < paths.GetSize() - 1)
				title += _T(" - ");
		}
		auto pOpenFolderParams = dynamic_cast<const CMainFrame::OpenFolderParams*>(pOpenParams);
		if (pOpenFolderParams && pOpenFolderParams->m_bRecurse.has_value())
			params += *pOpenFolderParams->m_bRecurse ? _T("/r ") : _T("/r- ");
		if (!filter.empty())
		{
			String filter2 = filter;
			strutils::replace(filter2, _T("\""), _T("\"\""));
			params += _T("/f \"") + filter2 + _T("\" ");
		}

		// Add common comparison parameters
		AppendComparisonCommandLineParams(params, nID, pOpenParams, infoUnpacker, infoPrediffer, infoAligner);
	}

	Concurrent::CreateTask([params, title](){
			if (SUCCEEDED(CoInitialize(nullptr)))
			{
				MruHelper::AddRecentCompare({ title, params }, GetOptionsMgr()->GetInt(OPT_MRU_MAX));
				CoUninitialize();
			}
			return 0;
		});
	return true;
}

/**
 * @brief Begin a diff: open dirdoc if it is directories, else open a mergedoc for editing.
 * @param [in] pszLeft Left-side path.
 * @param [in] pszRight Right-side path.
 * @param [in] dwLeftFlags Left-side flags.
 * @param [in] dwRightFlags Right-side flags.
 * @param [in] pDirDoc Dir compare document to use.
 * @param [in] infoUnpacker Unpacker plugin name.
 * @param [in] infoPrediffer Prediffer plugin name.
 * @param [in] infoAligner Aligner plugin name.
 * @param [in] pOpenParams File/folder open parameters (bRecurse is in OpenFolderParams).
 * @return `true` if opening files and compare succeeded, `false` otherwise.
 */
bool CMainFrame::DoFileOrFolderOpen(const PathContext * pFiles /*= nullptr*/,
	const fileopenflags_t dwFlags[] /*= nullptr*/, const String strDesc[] /*= nullptr*/, const String& sReportFile /*= T("")*/,
	IDirDoc* pDirDoc/*= nullptr*/,
	const PackingInfo *infoUnpacker /*= nullptr*/,
	const PrediffingInfo *infoPrediffer /*= nullptr*/,
	const AligningInfo *infoAligner /*= nullptr*/,
	UINT nID /*= 0*/, const OpenParams *pOpenParams /*= nullptr*/)
{
	if (pDirDoc != nullptr && !pDirDoc->CloseMergeDocs())
		return false;

	FileTransform::AutoUnpacking = GetOptionsMgr()->GetBool(OPT_PLUGINS_UNPACKER_MODE);
	FileTransform::AutoPrediffing = GetOptionsMgr()->GetBool(OPT_PLUGINS_PREDIFFER_MODE);
	FileTransform::AutoAligning = GetOptionsMgr()->GetBool(OPT_PLUGINS_ALIGNER_MODE);

	Merge7zFormatMergePluginScope scope(infoUnpacker);

	PathContext tFiles;
	if (pFiles != nullptr)
		tFiles = *pFiles;
	bool bRO[3] = {0};
	if (dwFlags)
	{
		bRO[0] = (dwFlags[0] & FFILEOPEN_READONLY) != 0;
		bRO[1] = (dwFlags[1] & FFILEOPEN_READONLY) != 0;
		bRO[2] = (dwFlags[2] & FFILEOPEN_READONLY) != 0;
	};

	// Get bRecurse from OpenFolderParams if available, otherwise use default
	std::optional<bool> bRecurse;
	const auto* pOpenFolderParams = dynamic_cast<const OpenFolderParams*>(pOpenParams);
	if (pOpenFolderParams)
		bRecurse = pOpenFolderParams->m_bRecurse;

	bool bRecurse2 = bRecurse.has_value() ? *bRecurse : GetOptionsMgr()->GetBool(OPT_CMP_INCLUDE_SUBDIRS);

	// pop up dialog unless arguments exist (and are compatible)
	paths::PATH_EXISTENCE pathsType = paths::GetPairComparability(tFiles, IsArchiveFile);
	bool allowFolderCompare = (static_cast<int>(nID) <= 0);
	if (tFiles.GetSize() < 2 || pathsType == paths::DOES_NOT_EXIST &&
	    !std::any_of(tFiles.begin(), tFiles.end(),
			[](const auto& path) { return path.empty() || paths::IsNullDeviceName(path) || paths::IsURL(path); }))
	{
		CMultiDocTemplate* pOpenTemplate = theApp.GetOpenTemplate();
		if (m_pMenus[MENU_OPENVIEW] == nullptr)
			pOpenTemplate->m_hMenuShared = NewOpenViewMenu();
		COpenDoc *pOpenDoc = static_cast<COpenDoc *>(pOpenTemplate->CreateNewDocument());
		if (dwFlags)
		{
			pOpenDoc->m_dwFlags[0] = dwFlags[0];
			pOpenDoc->m_dwFlags[1] = dwFlags[1];
			pOpenDoc->m_dwFlags[2] = dwFlags[2];
		}
		pOpenDoc->m_files = tFiles;
		pOpenDoc->m_bRecurse = bRecurse2;
		if (infoUnpacker)
			pOpenDoc->m_strUnpackerPipeline = infoUnpacker->GetPluginPipeline();
		if (infoPrediffer)
			pOpenDoc->m_strPredifferPipeline = infoPrediffer->GetPluginPipeline();
		if (infoAligner)
			pOpenDoc->m_strAlignerPipeline = infoAligner->GetPluginPipeline();
		CFrameWnd *pFrame = pOpenTemplate->CreateNewFrame(pOpenDoc, nullptr);
		if (!pFrame)
		{
			delete pOpenDoc;
			return false;
		}
		pOpenTemplate->InitialUpdateFrame(pFrame, pOpenDoc);
		return true;
	}
	
	// Add trailing '\' for directories if its missing
	if (pathsType == paths::IS_EXISTING_DIR)
	{
		if (!paths::EndsWithSlash(tFiles[0]) && !IsArchiveFile(tFiles[0]))
			tFiles[0] = paths::AddTrailingSlash(tFiles[0]);
		if (!paths::EndsWithSlash(tFiles[1]) && !IsArchiveFile(tFiles[1]))
			tFiles[1] = paths::AddTrailingSlash(tFiles[1]);
		if (tFiles.GetSize() == 3 && !paths::EndsWithSlash(tFiles[2]) && !IsArchiveFile(tFiles[1]))
			tFiles[2] = paths::AddTrailingSlash(tFiles[2]);
	}

	//save the MRU left and right files.
	if (dwFlags)
	{
		if (!(dwFlags[0] & FFILEOPEN_NOMRU))
			MruHelper::addToMru(0, tFiles[0]);
		if (!(dwFlags[1] & FFILEOPEN_NOMRU))
			MruHelper::addToMru(1, tFiles[1]);
		if (tFiles.GetSize() == 3)
		{
			if (!(dwFlags[2] & FFILEOPEN_NOMRU))
				MruHelper::addToMru(2, tFiles[2]);
		}
		else
		{
			if (!(dwFlags[0] & FFILEOPEN_NOMRU) || !(dwFlags[1] & FFILEOPEN_NOMRU))
				MruHelper::addToMru(2, _T(""));
		}
	}

	CTempPathContext *pTempPathContext = nullptr;
	if (allowFolderCompare && pathsType == paths::IS_EXISTING_DIR)
	{
		DecompressResult res = DecompressArchive(m_hWnd, tFiles);
		if (FAILED(res.hr))
		{
			int ans = AfxMessageBox(I18n::LoadString(IDS_FAILED_EXTRACT_ARCHIVE_FILES).c_str(), MB_YESNO | MB_DONT_ASK_AGAIN | MB_ICONWARNING, IDS_FAILED_EXTRACT_ARCHIVE_FILES);
			if (ans == IDYES)
			{
				pathsType = paths::IS_EXISTING_FILE;
				delete res.pTempPathContext;
				res.pTempPathContext = nullptr;
			}
		}
		if (res.pTempPathContext)
		{
			pathsType = res.pathsType;
			tFiles = res.files;
			pTempPathContext = res.pTempPathContext;
		}
	}

	// Determine if we want a new dirview open, now that we know if it was
	// an archive. Don't open a new dirview if we are comparing files.
	if (pDirDoc == nullptr)
	{
		CMultiDocTemplate* pDirTemplate = theApp.GetDirTemplate();
		if (allowFolderCompare && pathsType == paths::IS_EXISTING_DIR)
		{
			CDirDoc::m_nDirsTemp = tFiles.GetSize();
			if (m_pMenus[MENU_DIRVIEW] == nullptr)
				pDirTemplate->m_hMenuShared = NewDirViewMenu();
			pDirDoc = static_cast<CDirDoc*>(pDirTemplate->OpenDocumentFile(nullptr));
		}
	}

	// open the diff
	if (allowFolderCompare && pathsType == paths::IS_EXISTING_DIR)
	{
		if (pDirDoc != nullptr)
		{
			FileLocation fileloc[3];
			for (int nPane = 0; nPane < tFiles.GetSize(); nPane++)
				fileloc[nPane].setPath(tFiles[nPane]);

			ShowDirDoc(pDirDoc, tFiles.GetSize(), fileloc, dwFlags, strDesc, sReportFile,
					infoUnpacker, infoPrediffer, infoAligner, dynamic_cast<const OpenFolderParams*>(pOpenParams), pTempPathContext);
		}
	}
	else
	{		
		FileLocation fileloc[3];

		for (int nPane = 0; nPane < tFiles.GetSize(); nPane++)
			fileloc[nPane].setPath(tFiles[nPane]);

		ShowMergeDoc(nID, pDirDoc, tFiles.GetSize(), fileloc, dwFlags, strDesc, sReportFile,
				infoUnpacker, infoPrediffer, infoAligner, pOpenParams);
	}

	if (pFiles != nullptr && (!dwFlags || !(dwFlags[0] & FFILEOPEN_NOMRU)))
	{
		String filter = (allowFolderCompare && pathsType == paths::IS_EXISTING_DIR) ?
			theApp.GetGlobalFileFilter()->GetMaskOrExpression() : _T("");
		AddToRecentDocs(*pFiles, (unsigned *)dwFlags, strDesc, filter, infoUnpacker, infoPrediffer, infoAligner, nID, pOpenParams);
	}

	return true;
}

bool CMainFrame::DoFileOpen(UINT nID, const PathContext* pFiles,
	const fileopenflags_t dwFlags[] /*= nullptr*/, const String strDesc[] /*= nullptr*/,
	const String& sReportFile /*= _T("")*/,
	const PackingInfo *infoUnpacker /*= nullptr*/,
	const PrediffingInfo *infoPrediffer /*= nullptr*/,
	const AligningInfo *infoAligner /*= nullptr*/,
	const OpenParams *pOpenParams /*= nullptr*/)
{
	ASSERT(pFiles != nullptr);
	FileLocation fileloc[3];
	for (int pane = 0; pane < pFiles->GetSize(); pane++)
		fileloc[pane].setPath((*pFiles)[pane]);
	bool result = ShowMergeDoc(nID, nullptr, pFiles->GetSize(), fileloc,
		dwFlags, strDesc, sReportFile, infoUnpacker, infoPrediffer, infoAligner, pOpenParams);
	if (!dwFlags || !(dwFlags[0] & FFILEOPEN_NOMRU))
		AddToRecentDocs(*pFiles, (unsigned *)dwFlags, strDesc, _T(""), infoUnpacker, infoPrediffer, infoAligner, nID, pOpenParams);
	return result;
}

void CMainFrame::UpdateFont(FRAMETYPE frame)
{
	if (frame == FRAME_FOLDER)
	{
		for (auto pDoc : GetAllDirDocs())
		{
			if (pDoc != nullptr)
			{
				CDirView *pView = pDoc->GetMainView();
				if (pView != nullptr)
					pView->SetFont(theApp.m_lfDir);
			}
		}
	}
	else
	{
		for (auto pDoc : GetAllMergeDocs())
		{
			CMergeDoc *pMergeDoc = dynamic_cast<CMergeDoc *>(pDoc);
			if (pMergeDoc != nullptr)
				for (auto& pView: pMergeDoc->GetViewList())
					pView->SetFont(theApp.m_lfDiff);
		}
		if (m_pOutputDoc)
		{
			POSITION pos = m_pOutputDoc->GetFirstViewPosition();
			COutputView* pView = static_cast<COutputView*>(m_pOutputDoc->GetNextView(pos));
			if (pView)
				pView->SetFont(theApp.m_lfDiff);
		}
	}
}

/**
 * @brief Select font for Merge/Dir view
 * 
 * Shows font selection dialog to user, sets current font and saves
 * selected font properties to registry. Selects fon type to active
 * view (Merge/Dir compare). If there is no open views, then font
 * is selected for Merge view (for example user may want to change to
 * unicode font before comparing files).
 */
void CMainFrame::OnViewSelectfont() 
{
	FRAMETYPE frame = GetFrameType(GetActiveFrame());
	LOGFONT* lf = (frame == FRAME_FOLDER) ? &theApp.m_lfDir : &theApp.m_lfDiff;
	const DWORD dwFlags = CF_INITTOLOGFONTSTRUCT | CF_FORCEFONTEXIST | CF_SCREENFONTS |
		((frame == FRAME_FILE) ? CF_FIXEDPITCHONLY : 0);
	CMyFontDialog dlg(lf, dwFlags, nullptr, this);
	if (dlg.DoModal() == IDOK)
	{
		Options::Font::Save(GetOptionsMgr(), frame == FRAME_FOLDER ? OPT_FONT_DIRCMP : OPT_FONT_FILECMP, lf, true);
		UpdateFont(frame);
	}
}

/**
 * @brief Use default font for active view type
 *
 * Disable user-selected font for active view type (Merge/Dir compare).
 * If there is no open views, then Merge view font is changed.
 */
void CMainFrame::OnViewUsedefaultfont() 
{
	FRAMETYPE frame = GetFrameType(GetActiveFrame());

	if (frame == FRAME_FOLDER)
	{
		Options::Font::Reset(GetOptionsMgr(), OPT_FONT_DIRCMP);
		theApp.m_lfDir = Options::Font::Load(GetOptionsMgr(), OPT_FONT_DIRCMP);
		Options::Font::Save(GetOptionsMgr(), OPT_FONT_DIRCMP, &theApp.m_lfDir, false);
	}
	else
	{
		Options::Font::Reset(GetOptionsMgr(), OPT_FONT_FILECMP);
		theApp.m_lfDiff = Options::Font::Load(GetOptionsMgr(), OPT_FONT_FILECMP);
		Options::Font::Save(GetOptionsMgr(), OPT_FONT_FILECMP, &theApp.m_lfDiff, false);
	}

	UpdateFont(frame);
}

void CMainFrame::UpdateTitleBarAndTabBar()
{
	CWnd* pWnd1 = &m_wndReBar, *pWnd2 = &m_wndTabBar;
	if (m_bTabsOnTitleBar.value_or(false))
		std::swap(pWnd1, pWnd2);
	pWnd1->SetWindowPos(pWnd2, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	pWnd2->SetWindowPos(pWnd1, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	SetWindowPos(nullptr, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED);
	RecalcLayout();
}

/**
 * @brief Update any resources necessary after a GUI language change
 */
void CMainFrame::UpdateResources()
{
	m_wndStatusBar.SetPaneText(0, I18n::LoadString(AFX_IDS_IDLEMESSAGE).c_str());

	for (auto pDoc : GetAllDirDocs())
		pDoc->UpdateResources();
	for (auto pDoc : GetAllMergeDocs())
		pDoc->UpdateResources();
	for (auto pDoc : GetAllOpenDocs())
		pDoc->UpdateResources();
	for (auto pFrame: GetAllImgMergeFrames())
		pFrame->UpdateResources();
	for (auto pFrame: GetAllWebPageDiffFrames())
		pFrame->UpdateResources();
}

/**
 * @brief Open WinMerge help.
 *
 * If local HTMLhelp file is found, open it, otherwise open HTML page from web.
 */
void CMainFrame::OnHelpContents()
{
	CMergeApp::ShowHelp();
}

/**
 * @brief Handle translation of default messages on the status bar
 */
void CMainFrame::GetMessageString(UINT nID, CString& rMessage) const
{
	// load appropriate string
	const String s = I18n::LoadString(nID);
	if (s.length() > 0)
		AfxExtractSubString(rMessage, s.c_str(), 0);
}

void CMainFrame::ActivateFrame(int nCmdShow) 
{
	if (!m_bFirstTime)
	{
		__super::ActivateFrame(nCmdShow);
		return;
	}

	m_bFirstTime = false;

	WINDOWPLACEMENT wp = { sizeof(WINDOWPLACEMENT) };
	GetWindowPlacement(&wp);
	wp.rcNormalPosition.left=theApp.GetProfileInt(_T("Settings"), _T("MainLeft"),0);
	wp.rcNormalPosition.top=theApp.GetProfileInt(_T("Settings"), _T("MainTop"),0);
	wp.rcNormalPosition.right=theApp.GetProfileInt(_T("Settings"), _T("MainRight"),0);
	wp.rcNormalPosition.bottom=theApp.GetProfileInt(_T("Settings"), _T("MainBottom"),0);
	if (nCmdShow != SW_MINIMIZE && theApp.GetProfileInt(_T("Settings"), _T("MainMax"), FALSE))
		wp.showCmd = SW_MAXIMIZE;
	else
		wp.showCmd = nCmdShow;

	CRect dsk_rc,rc(wp.rcNormalPosition);

	dsk_rc.left = ::GetSystemMetrics(SM_XVIRTUALSCREEN);
	dsk_rc.top = ::GetSystemMetrics(SM_YVIRTUALSCREEN);
	dsk_rc.right = dsk_rc.left + ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
	dsk_rc.bottom = dsk_rc.top + ::GetSystemMetrics(SM_CYVIRTUALSCREEN);
	if (rc.Width() != 0 && rc.Height() != 0)
	{
		// Ensure top-left corner is on visible area,
		// 20 points margin is added to prevent "lost" window
		CPoint ptTopLeft(rc.TopLeft());
		ptTopLeft += CPoint(20, 20);

		if (dsk_rc.PtInRect(ptTopLeft))
			SetWindowPlacement(&wp);
		else
			__super::ActivateFrame(nCmdShow);
	}
	else
		__super::ActivateFrame(nCmdShow);
}

/**
 * @brief Called when mainframe is about to be closed.
 * This function is called when mainframe is to be closed (not for
 * file/compare windows.
 */
void CMainFrame::OnClose()
{
	if (theApp.GetActiveOperations())
		return;

	// Check if there are multiple windows open and ask for closing them
	bool bAskClosing = GetOptionsMgr()->GetBool(OPT_ASK_MULTIWINDOW_CLOSE);
	if (bAskClosing)
	{
		bool quit = AskCloseConfirmation();
		if (!quit)
			return;
	}

	// save main window position
	WINDOWPLACEMENT wp = { sizeof(WINDOWPLACEMENT) };
	GetWindowPlacement(&wp);
	theApp.WriteProfileInt(_T("Settings"), _T("MainLeft"),wp.rcNormalPosition.left);
	theApp.WriteProfileInt(_T("Settings"), _T("MainTop"),wp.rcNormalPosition.top);
	theApp.WriteProfileInt(_T("Settings"), _T("MainRight"),wp.rcNormalPosition.right);
	theApp.WriteProfileInt(_T("Settings"), _T("MainBottom"),wp.rcNormalPosition.bottom);
	theApp.WriteProfileInt(_T("Settings"), _T("MainMax"), (wp.showCmd == SW_MAXIMIZE));

	GetOptionsMgr()->SaveOption(OPT_REBAR_STATE, m_wndReBar.GenerateStateString());

	for (auto pFrame: GetAllImgMergeFrames())
	{
		if (!pFrame->CloseNow())
			return;
	}
	for (auto pFrame: GetAllWebPageDiffFrames())
	{
		if (!pFrame->CloseNow())
			return;
	}

	__super::OnClose();
}

void CMainFrame::ApplyDiffOptions() 
{
	for (auto pMergeDoc : GetAllMergeDocs())
	{
		// Re-read MergeDoc settings (also updates view settings)
		// and rescan using new options
		pMergeDoc->RefreshOptions();
		pMergeDoc->FlushAndRescan(true);
		GetMainFrame()->WatchDocuments(pMergeDoc);
	}
	for (auto pWebPageDiffFrame : GetAllWebPageDiffFrames())
		pWebPageDiffFrame->RefreshOptions();
	for (auto pOpenDoc : GetAllOpenDocs())
		pOpenDoc->RefreshOptions();
}

/// Get list of OpenDocs (documents underlying edit sessions)
OpenDocList &CMainFrame::GetAllOpenDocs()
{
	return static_cast<OpenDocList &>(GetDocList(theApp.GetOpenTemplate()));
}

/// Get list of MergeDocs (documents underlying edit sessions)
MergeDocList &CMainFrame::GetAllMergeDocs()
{
	return static_cast<MergeDocList &>(GetDocList(theApp.GetDiffTemplate()));
}

/// Get list of DirDocs (documents underlying a scan)
DirDocList &CMainFrame::GetAllDirDocs()
{
	return static_cast<DirDocList &>(GetDocList(theApp.GetDirTemplate()));
}

/// Get list of HexMergeDocs (documents underlying edit sessions)
HexMergeDocList &CMainFrame::GetAllHexMergeDocs()
{
	return static_cast<HexMergeDocList &>(GetDocList(theApp.GetHexMergeTemplate()));
}

std::vector<CImgMergeFrame *> CMainFrame::GetAllImgMergeFrames()
{
	std::vector<CImgMergeFrame *> list;
	// Close Non-Document/View frame with confirmation
	CMDIChildWnd *pChild = static_cast<CMDIChildWnd *>(CWnd::FromHandle(m_hWndMDIClient)->GetWindow(GW_CHILD));
	while (pChild != nullptr)
	{
		CMDIChildWnd *pNextChild = static_cast<CMDIChildWnd *>(pChild->GetWindow(GW_HWNDNEXT));
		if (GetFrameType(pChild) == FRAME_IMGFILE)
			list.push_back(static_cast<CImgMergeFrame *>(pChild));
		pChild = pNextChild;
	}
	return list;
}

std::vector<CWebPageDiffFrame *> CMainFrame::GetAllWebPageDiffFrames()
{
	std::vector<CWebPageDiffFrame *> list;
	// Close Non-Document/View frame with confirmation
	CMDIChildWnd *pChild = static_cast<CMDIChildWnd *>(CWnd::FromHandle(m_hWndMDIClient)->GetWindow(GW_CHILD));
	while (pChild != nullptr)
	{
		CMDIChildWnd *pNextChild = static_cast<CMDIChildWnd *>(pChild->GetWindow(GW_HWNDNEXT));
		if (GetFrameType(pChild) == FRAME_WEBPAGE)
			list.push_back(static_cast<CWebPageDiffFrame *>(pChild));
		pChild = pNextChild;
	}
	return list;
}

/**
 * @brief Get all IMergeDoc instances (text, binary, image, webpage comparisons)
 * @return Vector of IMergeDoc pointers from all open comparison windows
 */
std::vector<IMergeDoc*> CMainFrame::GetAllMergeDocuments()
{
	std::vector<IMergeDoc*> allDocs;
	for (auto* doc : GetAllMergeDocs())
		allDocs.push_back(doc);
	for (auto* doc : GetAllHexMergeDocs())
		allDocs.push_back(doc);
	for (auto* doc : GetAllImgMergeFrames())
		allDocs.push_back(doc);
	for (auto* doc : GetAllWebPageDiffFrames())
		allDocs.push_back(doc);
	return allDocs;
}

CFrameWnd* GetFrameWndByDocument(IMergeDoc* pDoc)
{
	CDocument* pDocBase = dynamic_cast<CDocument*>(pDoc);
	if (pDocBase)
	{
		POSITION pos = pDocBase->GetFirstViewPosition();
		if (pos == nullptr)
			return nullptr;
		auto* pView = pDocBase->GetNextView(pos);
		return pView ? pView->GetParentFrame() : nullptr;
	}
	return dynamic_cast<CFrameWnd*>(pDoc);
}

/**
 * @brief Unified handler for generating reports from any comparison window type.
 * Called from CMergeDoc, CImgMergeFrame, and CWebPageDiffFrame OnToolsGenerateReport().
 * Displays file dialog and decides between single or multi-document report.
 */
void CMainFrame::OnToolsGenerateReport()
{
	FileCmpReportDlg dlg;
	IMergeDoc* pMergeDoc = GetActiveIMergeDoc();
	std::vector<FileCmpReportDlg::Item> windowInfoList;

	for (auto* pDoc : GetAllMergeDocuments())
	{
		if (pDoc == nullptr || pDoc->GetDocumentType() == IMergeDoc::DocumentType::Unknown)
			continue;
		CFrameWnd* pFrame = GetFrameWndByDocument(pDoc);
		if (pFrame == nullptr)
			continue;

		FileCmpReportDlg::Item item;
		item.title = MergeTextFormatter::GetTitleString(*pDoc);
		item.data = reinterpret_cast<uintptr_t>(pDoc);
		item.checked = (pDoc == pMergeDoc);
		item.iImage = DiffImageListUtils::GetDiffImageIndex(pDoc);
		windowInfoList.push_back(item);
	}
	dlg.SetItems(windowInfoList);

	INT_PTR ans = dlg.DoModal();
	if (ans == IDCANCEL)
		return;

	String s = dlg.GetOptions().reportFile;
	std::vector<IMergeDoc*> docs;
	for (const auto data : dlg.GetOptions().selectedData)
		docs.push_back(reinterpret_cast<IMergeDoc*>(data));

	if (docs.empty())
		return;

	if (s.empty())
	{
		auto wTemp = std::make_shared<TempFile>();
		wTemp->Create(_T(""), _T(".html"));
		s = wTemp->GetPath();
		m_tempFiles.push_back(wTemp);
	}

	CWaitCursor waitStatus;

	String sError;
	CFileCmpReport::Options options;
	SetReportOptions(options);
	bool bSuccess = CFileCmpReport::GenerateDocumentReport(docs, s, options, sError);
	if (bSuccess && dlg.GetOptions().copyToClipboard)
		bSuccess = CFileCmpReport::CopyToClipboard(s, sError);
	if (bSuccess)
	{
		I18n::MessageBox(IDS_REPORT_SUCCESS, MB_OK | MB_ICONINFORMATION);

		if (dlg.GetOptions().openReportFile)
			shell::Open(s.c_str());
	}
	else
	{
		AfxMessageBox(sError.c_str(), MB_OK | MB_ICONSTOP);
	}
}

/**
 * @brief Obtain a merge doc to display a difference in files.
 * @return Pointer to CMergeDoc to use. 
 */
template<class DocClass>
DocClass * GetMergeDocForDiff(CMultiDocTemplate *pTemplate, IDirDoc *pDirDoc, int nFiles, IMergeDoc::DocumentType documentType, bool bMakeVisible)
{
	// Create a new merge doc
	DocClass::m_nBuffersTemp = nFiles;
	DocClass::m_documentTypeTemp = documentType;
	DocClass *pMergeDoc = static_cast<DocClass*>(pTemplate->OpenDocumentFile(nullptr, bMakeVisible));
	if (pMergeDoc != nullptr && pDirDoc != nullptr)
	{
		pDirDoc->AddMergeDoc(pMergeDoc);
		pMergeDoc->SetDirDoc(pDirDoc);
	}
	return pMergeDoc;
}

/**
 * @brief Generate patch from files selected.
 *
 * Creates a patch from selected files in active directory compare, or
 * active file compare. Files in file compare must be saved before
 * creating a patch.
 */
void CMainFrame::OnToolsGeneratePatch()
{
	CPatchTool patcher;
	std::vector<TableProps> tablePropsList;
	std::vector<TempFile> tempUnpackedFiles;
	bool modified = false;
	for (auto* doc : GetAllMergeDocs())
	{
		// If there are changes in files, tell user to save them first
		if (doc->IsModified())
			modified = true;

		bool checked = (doc == dynamic_cast<CMergeDoc*>(GetActiveIMergeDoc()));
		String title = doc->GetTitle();

		// Determine diff status based on diff count
		int diffStatus = (doc->GetDiffCount() == 0) ? DIFFIMG_TEXTSAME : DIFFIMG_TEXTDIFF;

		String lfile = doc->GetPath(0);
		String rfile = doc->GetPath(1);
		String altLeft;
		String altRight;
		const PackingInfo* pUnpacker = doc->GetUnpacker();
		if (pUnpacker != nullptr && !pUnpacker->GetPluginPipeline().empty())
		{
			PackingInfo infoUnpacker(*pUnpacker);
			std::vector<int> subcodes;
			PluginPipelineContext ctx;
			ctx.filteredFilenames = doc->GetPath(0) + _T("|") + doc->GetPath(1);
			if (doc->GetPreparedTableProperties())
				ctx.tableProps = *doc->GetPreparedTableProperties();
			ctx.variables = { lfile };
			if (!infoUnpacker.Unpacking(0, &subcodes, lfile, ctx))
			{
				I18n::MessageBox(IDS_FILEERROR, MB_ICONSTOP);
				return;
			}
			altLeft = doc->GetPath(0);
			if (lfile != altLeft)
				tempUnpackedFiles.emplace_back(lfile);
			subcodes.clear();
			ctx.variables = { rfile };
			if (!infoUnpacker.Unpacking(1, &subcodes, rfile, ctx))
			{
				I18n::MessageBox(IDS_FILEERROR, MB_ICONSTOP);
				return;
			}
			altRight = doc->GetPath(1);
			if (rfile != altRight)
				tempUnpackedFiles.emplace_back(rfile);
		}

		TableProps leftTableProps = doc->GetCurrentTableProperties(0);
		TableProps rightTableProps = doc->GetCurrentTableProperties(1);
		tablePropsList.push_back(leftTableProps);
		tablePropsList.push_back(rightTableProps);
		patcher.AddFiles(lfile, altLeft, rfile, altRight,
			title, checked, diffStatus, doc->GetPrediffer(), doc->GetAligner(),
			&leftTableProps, &rightTableProps);
	}

	if (modified)
	{
		I18n::MessageBox(IDS_SAVEFILES_FORPATCH, MB_ICONSTOP);
		return;
	}

	patcher.CreatePatch();
}

void CMainFrame::OnToolsGenerateArchive()
{
	ArchiveTool packager;
	for (auto* pDoc : GetAllMergeDocuments())
	{
		if (pDoc == nullptr)
			continue;
		const bool checked = pDoc == GetActiveIMergeDoc();
		int diffStatus = DiffImageListUtils::GetDiffImageIndex(pDoc);
		packager.AddDocument(pDoc, checked, diffStatus);
	}
	CFileCmpReport::Options options;
	SetReportOptions(options);
	packager.SetReportOptions(options);
	packager.CreateArchive();
}

void CMainFrame::OnDropFiles(const std::vector<String>& dropped_files)
{
	PathContext tFiles(dropped_files);
	const size_t fileCount = tFiles.GetSize();

	bool recurse = GetOptionsMgr()->GetBool(OPT_CMP_INCLUDE_SUBDIRS);
	// Do a reverse comparison with the current 'Include subfolders' settings when pressing Control key
	if (::GetAsyncKeyState(VK_CONTROL) & 0x8000)
		recurse = !recurse;

	// If user has <Shift> pressed with one file selected,
	// assume it is an archive and set filenames to same
	if (::GetAsyncKeyState(VK_SHIFT) < 0 && fileCount == 1)
	{
		tFiles.SetRight(tFiles[0]);
	}

	// Check if they dropped a project file
	fileopenflags_t dwFlags[3] = {FFILEOPEN_NONE, FFILEOPEN_NONE, FFILEOPEN_NONE};
	if (fileCount == 1)
	{
		if (CMergeApp::IsProjectFile(tFiles[0]))
		{
			theApp.LoadAndOpenProjectFile(tFiles[0]);
			return;
		}
		if (ConflictFileParser::IsConflictFile(tFiles[0]))
		{
			DoOpenConflict(tFiles[0], nullptr, true);
			return;
		}
	}

	CMainFrame::OpenFolderParams openFolderParams(recurse);
	DoFileOrFolderOpen(&tFiles, dwFlags, nullptr, _T(""), nullptr, nullptr, nullptr, nullptr, 0, &openFolderParams);
}

void CMainFrame::OnPluginUnpackMode(UINT nID )
{
	switch (nID)
	{
	case ID_UNPACK_MANUAL:
		FileTransform::AutoUnpacking = false;
		break;
	case ID_UNPACK_AUTO:
		FileTransform::AutoUnpacking = true;
		break;
	}
	for (auto pDirDoc : GetAllDirDocs())
	{
		pDirDoc->GetPluginManager().SetUnpackerSettingAll(FileTransform::AutoUnpacking);
		pDirDoc->UpdateAllViews(nullptr);
	}
	GetOptionsMgr()->SaveOption(OPT_PLUGINS_UNPACKER_MODE, static_cast<int>(FileTransform::AutoUnpacking));
}

void CMainFrame::OnUpdatePluginUnpackMode(CCmdUI* pCmdUI) 
{
	pCmdUI->Enable(GetOptionsMgr()->GetBool(OPT_PLUGINS_ENABLED));

	if (pCmdUI->m_nID == ID_UNPACK_MANUAL)
		pCmdUI->SetRadio(!FileTransform::AutoUnpacking);
	if (pCmdUI->m_nID == ID_UNPACK_AUTO)
		pCmdUI->SetRadio(FileTransform::AutoUnpacking);
}

void CMainFrame::OnPluginPrediffMode(UINT nID)
{
	switch (nID)
	{
	case ID_PREDIFFER_MANUAL:
		FileTransform::AutoPrediffing = false;
		break;
	case ID_PREDIFFER_AUTO:
		FileTransform::AutoPrediffing = true;
		break;
	}
	PrediffingInfo infoPrediffer;
	for (auto pMergeDoc : GetAllMergeDocs())
		pMergeDoc->SetPrediffer(&infoPrediffer);
	for (auto pDirDoc : GetAllDirDocs())
	{
		pDirDoc->GetPluginManager().SetPrediffSettingAll(FileTransform::AutoPrediffing);
		pDirDoc->UpdateAllViews(nullptr);
	}
	GetOptionsMgr()->SaveOption(OPT_PLUGINS_PREDIFFER_MODE, FileTransform::AutoPrediffing);
}

void CMainFrame::OnUpdatePluginPrediffMode(CCmdUI* pCmdUI) 
{
	pCmdUI->Enable(GetOptionsMgr()->GetBool(OPT_PLUGINS_ENABLED));

	if (pCmdUI->m_nID == ID_PREDIFFER_MANUAL)
		pCmdUI->SetRadio(!FileTransform::AutoPrediffing);
	if (pCmdUI->m_nID == ID_PREDIFFER_AUTO)
		pCmdUI->SetRadio(FileTransform::AutoPrediffing);
}

void CMainFrame::OnPluginAlignMode(UINT nID)
{
	switch (nID)
	{
	case ID_ALIGNER_MANUAL:
		FileTransform::AutoAligning = false;
		break;
	case ID_ALIGNER_AUTO:
		FileTransform::AutoAligning = true;
		break;
	}
	AligningInfo infoAligner;
	for (auto pMergeDoc : GetAllMergeDocs())
		pMergeDoc->SetAligner(&infoAligner);
	for (auto pDirDoc : GetAllDirDocs())
	{
		pDirDoc->GetPluginManager().SetAlignSettingAll(FileTransform::AutoAligning);
		pDirDoc->UpdateAllViews(nullptr);
	}
	GetOptionsMgr()->SaveOption(OPT_PLUGINS_ALIGNER_MODE, FileTransform::AutoAligning);
}

void CMainFrame::OnUpdatePluginAlignMode(CCmdUI* pCmdUI) 
{
	pCmdUI->Enable(GetOptionsMgr()->GetBool(OPT_PLUGINS_ENABLED));

	if (pCmdUI->m_nID == ID_ALIGNER_MANUAL)
		pCmdUI->SetRadio(!FileTransform::AutoAligning);
	if (pCmdUI->m_nID == ID_ALIGNER_AUTO)
		pCmdUI->SetRadio(FileTransform::AutoAligning);
}

/**
 * @brief Called when "Reload Plugins" item is updated
 */
void CMainFrame::OnUpdatePluginRelatedMenu(CCmdUI* pCmdUI)
{
	bool enabled = GetOptionsMgr()->GetBool(OPT_PLUGINS_ENABLED);
	if (enabled && (pCmdUI->m_nID == ID_APPLY_PREDIFFER || pCmdUI->m_nID == ID_APPLY_ALIGNER || pCmdUI->m_nID == ID_TRANSFORM_WITH_SCRIPT))
		enabled = GetFrameType(GetActiveFrame()) == FRAME_FILE;
	pCmdUI->Enable(enabled);
}

void CMainFrame::OnReloadPlugins()
{
	CAllThreadsScripts::GetActiveSet()->ReloadAllScripts();
}

/** @brief Return active merge edit view, if can figure it out/is available */
CMergeEditView * CMainFrame::GetActiveMergeEditView()
{
	// NB: GetActiveDocument does not return the Merge Doc 
	//     even when the merge edit view is in front
	// NB: CMergeEditFrame::GetActiveView returns `nullptr` when location view active
	// So we have this rather complicated logic to try to get a merge edit view
	// We look at the front child window, which should be a frame
	// and we can get a MergeEditView from it, if it is a CMergeEditFrame
	// (DirViews use a different frame type)
	CMergeEditFrame * pFrame = dynamic_cast<CMergeEditFrame *>(GetActiveFrame());
	if (pFrame == nullptr) return nullptr;
	// Try to get the active MergeEditView (ie, left or right)
	if (pFrame->GetActiveView() != nullptr && pFrame->GetActiveView()->IsKindOf(RUNTIME_CLASS(CMergeEditView)))
	{
		return dynamic_cast<CMergeEditView *>(pFrame->GetActiveView());
	}
	return pFrame->GetMergeDoc()->GetActiveMergeView();
}

/**
 * @brief Save WinMerge configuration and info to file
 */
void CMainFrame::OnSaveConfigData()
{
	CConfigLog configLog;
	String sError;

	if (configLog.WriteLogFile(sError))
	{
		String sFileName = configLog.GetFileName();
		CMergeApp::OpenFileToExternalEditor(sFileName);
	}
	else
	{
		String sFileName = configLog.GetFileName();
		String msg = strutils::format_string2(_("Cannot open file\n%1\n\n%2"), sFileName, sError);
		AfxMessageBox(msg.c_str(), MB_OK | MB_ICONSTOP);
	}
}

/**
 * @brief Open two new empty docs, 'Scratchpads'
 * 
 * Allows user to open two empty docs, to paste text to
 * compare from clipboard.
 * @note File filenames are set emptys and filedescriptors
 * are loaded from resource.
 * @sa CMergeDoc::OpenDocs()
 * @sa CMergeDoc::TrySaveAs()
 */
bool CMainFrame::DoFileNew(UINT nID, int nPanes,
	const fileopenflags_t dwFlags[], const String strDesc[],
	const PrediffingInfo *infoPrediffer /*= nullptr*/,
	const AligningInfo *infoAligner /*= nullptr*/,
	const OpenParams *pOpenParams)
{
	// Load emptyfile descriptors and open empty docs
	// Use default codepage
	FileLocation fileloc[3];
	String strDesc2[3];
	if (nPanes == 2)
	{
		strDesc2[0] = _("Untitled Left");
		strDesc2[1] = _("Untitled Right");
	}
	else
	{
		strDesc2[0] = _("Untitled Left");
		strDesc2[1] = _("Untitled Middle");
		strDesc2[2] = _("Untitled Right");
	}
	for (int i = 0; i < nPanes; ++i)
	{
		if (strDesc && !strDesc[i].empty())
			strDesc2[i] = strDesc[i];
		fileloc[i].encoding.SetCodepage(ucr::getDefaultCodepage());
	}

	if (nID != ID_MERGE_COMPARE_FOLDER)
		return ShowMergeDoc(nID, nullptr, nPanes, fileloc, dwFlags, strDesc2, _T(""), nullptr, infoPrediffer, infoAligner, pOpenParams);

	PathContext paths;
	std::vector<std::shared_ptr<TempFolder>> newFolders;
	unsigned dwFlags2[3] = {};

	for (int i = 0; i < nPanes; ++i)
	{
		auto pTempFolder = std::make_shared<TempFolder>();
		String path = pTempFolder->Create();
		if (path.empty())
			return false;
		paths.SetPath(i, path);
		newFolders.push_back(pTempFolder);
		dwFlags2[i] = FFILEOPEN_NOMRU | (dwFlags ? dwFlags[i] : 0);
	}

	// Keep temp folders alive until WinMerge exits
	for (auto& f : newFolders)
		m_tempFolders.push_back(f);

	return DoFileOrFolderOpen(&paths, dwFlags2, strDesc2);
}

/**
 * @brief Open Filters dialog
 */
void CMainFrame::OnToolsFilters()
{
	String title = _("Filters");
	CFiltersPropertySheet sht(title.c_str());
	LineFiltersDlg lineFiltersDlg;
	SubstitutionFiltersDlg substitutionFiltersDlg;
	FileFiltersDlg fileFiltersDlg;
	auto lineFilters = std::make_unique<LineFiltersList>(LineFiltersList());
	auto SubstitutionFilters = std::make_unique<SubstitutionFiltersList>(SubstitutionFiltersList());
	auto* pGlobalFileFilter = theApp.GetGlobalFileFilter();
	const String origFilter = pGlobalFileFilter->GetMaskOrExpression();
	sht.AddPage(&fileFiltersDlg);
	sht.AddPage(&lineFiltersDlg);
	sht.AddPage(&substitutionFiltersDlg);
	sht.m_psh.dwFlags |= PSH_NOAPPLYNOW; // Hide 'Apply' button since we don't need it

	// Make sure all filters are up-to-date
	pGlobalFileFilter->ReloadUpdatedFilters();

	fileFiltersDlg.SetFileFilterHelper(pGlobalFileFilter);
	const bool lineFiltersEnabledOrig = GetOptionsMgr()->GetBool(OPT_LINEFILTER_ENABLED);
	lineFiltersDlg.m_bIgnoreRegExp = lineFiltersEnabledOrig;

	lineFilters->CloneFrom(theApp.m_pLineFilters.get());
	lineFiltersDlg.SetList(lineFilters.get());

	SubstitutionFilters->CloneFrom(theApp.m_pSubstitutionFiltersList.get());
	substitutionFiltersDlg.SetList(SubstitutionFilters.get());

	sht.SetActivePage(AfxGetApp()->GetProfileInt(_T("Settings"), _T("FilterStartPage"), 0));

	if (sht.DoModal() == IDOK)
	{
		String sFilter = pGlobalFileFilter->GetMaskOrExpression();
		GetOptionsMgr()->SaveOption(OPT_FILEFILTER_CURRENT, sFilter);
		bool linefiltersEnabled = lineFiltersDlg.m_bIgnoreRegExp;
		GetOptionsMgr()->SaveOption(OPT_LINEFILTER_ENABLED, linefiltersEnabled);

		// Check if compare documents need rescanning
		bool bFileCompareRescan = false;
		bool bFolderCompareRescan = false;
		CFrameWnd * pFrame = GetActiveFrame();
		FRAMETYPE frame = GetFrameType(pFrame);
		if (frame == FRAME_FILE)
		{
			if
			(
				   linefiltersEnabled != lineFiltersEnabledOrig
				|| !lineFilters->Compare(theApp.m_pLineFilters.get())
				|| !SubstitutionFilters->Compare(theApp.m_pSubstitutionFiltersList.get())
			)
			{
				bFileCompareRescan = true;
			}
		}
		else if (frame == FRAME_FOLDER)
		{
			const String newFilter = pGlobalFileFilter->GetMaskOrExpression();
			if (lineFiltersEnabledOrig != linefiltersEnabled || 
					!theApp.m_pLineFilters->Compare(lineFilters.get()) || origFilter != newFilter)
			{
				int res = I18n::MessageBox(IDS_FILTERCHANGED, MB_ICONWARNING | MB_YESNO);
				if (res == IDYES)
					bFolderCompareRescan = true;
			}
		}

		// Save new filters before (possibly) rescanning
		theApp.m_pLineFilters->CloneFrom(lineFilters.get());
		theApp.m_pLineFilters->SaveFilters();

		theApp.m_pSubstitutionFiltersList->CloneFrom(SubstitutionFilters.get());
		theApp.m_pSubstitutionFiltersList->SaveFilters();

		if (bFileCompareRescan)
		{
			for (auto pMergeDoc : GetAllMergeDocs())
				pMergeDoc->FlushAndRescan(true);
		}
		else if (bFolderCompareRescan)
		{
			for (auto pDirDoc : GetAllDirDocs())
				pDirDoc->Rescan();
		}
	}
}

/**
 * @brief Open Filters dialog.
 */
void CMainFrame::SelectFilter()
{
	OnToolsFilters();
}

/**
 * @brief Closes application with ESC.
 *
 * Application is closed if:
 * - 'Close Windows with ESC' option is enabled and
 *    there is no open document windows
 * - '-e' commandline switch is given
 */
BOOL CMainFrame::PreTranslateMessage(MSG* pMsg)
{
	if (m_wndMenuBar.PreTranslateMessage(pMsg))
		return TRUE;
	if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_INSERT)
	{
		CWnd* pFocus = GetFocus();
		if (pFocus != nullptr)
		{
			tchar_t szClassName[32];
			::GetClassName(pFocus->m_hWnd, szClassName, _countof(szClassName));
			if (tc::tcscmp(szClassName, WC_EDIT) == 0)
			{
				// Let Edit/ComboBox controls handle Shift+Insert/Ctrl+Insert themselves
				// instead of intercepting via the accelerator table (#3585)
				return CWnd::PreTranslateMessage(pMsg);
			}
		}
	}
	// Check if we got 'ESC pressed' -message
	if ((pMsg->message == WM_KEYDOWN) && (pMsg->wParam == VK_ESCAPE))
	{
		const int nEscCloses = GetOptionsMgr()->GetInt(OPT_CLOSE_WITH_ESC);
		if ((theApp.m_bEscShutdown || 3 == nEscCloses) && m_wndTabBar.GetItemCount() <= 1)
		{
			AfxGetMainWnd()->SendMessage(WM_COMMAND, ID_APP_EXIT);
			return TRUE;
		}
		else if (1 == nEscCloses && 0 == m_wndTabBar.GetItemCount())
		{
			AfxGetMainWnd()->PostMessage(WM_COMMAND, ID_APP_EXIT);
			return FALSE;
		}
	}

	if (WM_KEYDOWN == pMsg->message && VK_TAB == pMsg->wParam && GetAsyncKeyState(VK_CONTROL) < 0 && m_wndManager.GetChildCount() > 1)
	{
		m_wndManager.ShowDialog(this);
		return TRUE;
	}

	return __super::PreTranslateMessage(pMsg);
}

/**
 * @brief Show/hide menubar.
 */
void CMainFrame::OnViewMenuBar()
{
	const bool bMenuVisible = !GetOptionsMgr()->GetBool(OPT_SHOW_MENUBAR);
	__super::ShowControlBar(&m_wndMenuBar, bMenuVisible, 0);
	GetOptionsMgr()->SaveOption(OPT_SHOW_MENUBAR, bMenuVisible);
	m_wndMenuBar.SetAlwaysVisible(bMenuVisible);
	UpdateSystemMenu();
}

/**
 * @brief Updates "Menu Bar" menuitem.
 */
void CMainFrame::OnUpdateViewMenuBar(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_SHOW_MENUBAR));
}

/**
 * @brief Show/hide output pane
 */
void CMainFrame::OnViewOutputBar()
{
	const bool visible = m_wndOutputBar.m_hWnd != nullptr && !!m_wndOutputBar.IsVisible();
	GetOptionsMgr()->SaveOption(OPT_SHOW_OUTPUTBAR, !visible);
	ShowOutputPane(!visible);
}

/**
 * @brief Updates "Output pane" menuitem.
 */
void CMainFrame::OnUpdateViewOutputBar(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_wndOutputBar.m_hWnd != nullptr && !!m_wndOutputBar.IsVisible());
}

/**
 * @brief Show/hide statusbar.
 */
void CMainFrame::OnViewStatusBar()
{
	bool bShow = !GetOptionsMgr()->GetBool(OPT_SHOW_STATUSBAR);
	GetOptionsMgr()->SaveOption(OPT_SHOW_STATUSBAR, bShow);

	__super::ShowControlBar(&m_wndStatusBar, bShow, 0);
}

/**
 * @brief Updates "Show Tabbar" menuitem.
 */
void CMainFrame::OnUpdateViewTabBar(CCmdUI* pCmdUI) 
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_SHOW_TABBAR));
}

/**
 * @brief Show/hide tabbar.
 */
void CMainFrame::OnViewTabBar()
{
	bool bShow = !GetOptionsMgr()->GetBool(OPT_SHOW_TABBAR);
	GetOptionsMgr()->SaveOption(OPT_SHOW_TABBAR, bShow);

	__super::ShowControlBar(&m_wndTabBar, bShow, 0);

	UpdateTitleBarAndTabBar();
}

/**
 * @brief Updates "On Title Bar" menuitem.
 */
void CMainFrame::OnUpdateViewTabBarOnTitleBar(CCmdUI* pCmdUI) 
{
	pCmdUI->Enable(m_bTabsOnTitleBar.has_value());
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_TABBAR_ON_TITLEBAR));
}

/**
 * @brief Show/hide tabbar.
 */
void CMainFrame::OnViewTabBarOnTitleBar()
{
	bool bOnTitleBar = !GetOptionsMgr()->GetBool(OPT_TABBAR_ON_TITLEBAR);
	if (m_bTabsOnTitleBar.has_value())
		m_bTabsOnTitleBar = bOnTitleBar;
	GetOptionsMgr()->SaveOption(OPT_TABBAR_ON_TITLEBAR, bOnTitleBar);
	UpdateTitleBarAndTabBar();
}

/**
 * @brief Updates "Automatically Resize Panes" menuitem.
 */
void CMainFrame::OnUpdateResizePanes(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_RESIZE_PANES));
}


/**
 * @brief Enable/disable automatic pane resizing.
 */
void CMainFrame::OnResizePanes()
{
	bool bResize = !GetOptionsMgr()->GetBool(OPT_RESIZE_PANES);
	GetOptionsMgr()->SaveOption(OPT_RESIZE_PANES, bResize);
	// TODO: Introduce a common merge frame superclass?
	CFrameWnd *pActiveFrame = GetActiveFrame();
	if (CMergeEditFrame *pFrame = DYNAMIC_DOWNCAST(CMergeEditFrame, pActiveFrame))
	{
		pFrame->UpdateAutoPaneResize();
		if (bResize)
			pFrame->UpdateSplitter();
	}
	else if (CHexMergeFrame *pFrame1 = DYNAMIC_DOWNCAST(CHexMergeFrame, pActiveFrame))
	{
		pFrame1->UpdateAutoPaneResize();
		if (bResize)
			pFrame1->UpdateSplitter();
	}
}

/**
 * @brief Open project-file.
 */
void CMainFrame::OnFileOpenProject()
{
	String sFilepath;
	
	// get the default projects path
	String strProjectPath = GetOptionsMgr()->GetString(OPT_PROJECTS_PATH);
	if (!SelectFile(GetSafeHwnd(), sFilepath, true, strProjectPath.c_str(), _T(""),
			_("WinMerge Project Files (*.WinMerge)|*.WinMerge||")))
		return;
	
	strProjectPath = paths::GetParentPath(sFilepath);
	// store this as the new project path
	GetOptionsMgr()->SaveOption(OPT_PROJECTS_PATH, strProjectPath);

	theApp.LoadAndOpenProjectFile(sFilepath);
}

/**
 * @brief Receive command line from another instance.
 *
 * This function receives command line when only single-instance
 * is allowed. New instance tried to start sends its command line
 * to here so we can open paths it was meant to.
 */
LRESULT CMainFrame::OnCopyData(WPARAM wParam, LPARAM lParam)
{
	COPYDATASTRUCT* pCopyData = (COPYDATASTRUCT*)lParam;
	const tchar_t* pchData = (const tchar_t*)pCopyData->lpData;
	// Bail out if data isn't zero-terminated
	DWORD cchData = pCopyData->cbData / sizeof(tchar_t);
	if (cchData == 0 || pchData[cchData - 1] != _T('\0'))
		return FALSE;
	ReplyMessage(TRUE);
	if (lstrlen(pchData) + 1 < cchData)
	{
		// pchData + lstrlen(pchData) + 1 points to the current directory
		SetCurrentDirectory(pchData + lstrlen(pchData) + 1);
	}
	MergeCmdLineInfo cmdInfo(pchData);
	theApp.ApplyCommandLineConfigOptions(cmdInfo);
	theApp.ParseArgsAndDoOpen(cmdInfo, this);
	return TRUE;
}

LRESULT CMainFrame::OnUser1(WPARAM wParam, LPARAM lParam)
{
	UNREFERENCED_PARAMETER(wParam);
	UNREFERENCED_PARAMETER(lParam);
	IMergeDoc* pMergeDoc = GetActiveIMergeDoc();
	if (pMergeDoc)
		pMergeDoc->CheckFileChanged();
	return 0;
}

void CMainFrame::ProcessLog()
{
	static const String pattern = _T("%Y-%m-%dT%H:%M:%S");

	EnterCriticalSection(&m_cs);

	const bool bShow = std::any_of(m_logBuffer.begin(), m_logBuffer.end(),
		[](const auto& msg) { return msg.second; });

	if (bShow && (m_wndOutputBar.m_hWnd == nullptr || !m_wndOutputBar.IsVisible()))
		ShowOutputPane(true);

	if (!m_pOutputDoc)
		m_pOutputDoc = static_cast<COutputDoc*>(theApp.GetOutputTemplate()->CreateNewDocument());

	if (m_logging > 0 && !m_pLogChannel)
	{
		Poco::Channel::Ptr pSimpleFileChannel= new Poco::SimpleFileChannel(
			ucr::toUTF8(paths::ConcatPath(env::GetTemporaryPath(), _T("WinMerge.log"))));
		m_pLogChannel = new Poco::AsyncChannel(pSimpleFileChannel);
	}
	
	size_t size = 0;
	for (const auto& msg : m_logBuffer)
		size += msg.first->text.length() + 34;
	String text;
	text.reserve(size);
	for (const auto& msg : m_logBuffer)
	{
		const String logline = msg.first->format(pattern, true);
		text += logline + _T("\r\n");
		if (m_logging > 0 && m_pLogChannel)
		{
			static const Poco::Message::Priority prio[] = { Poco::Message::PRIO_ERROR, Poco::Message::PRIO_WARNING, Poco::Message::PRIO_INFORMATION };
			if (m_logging == 1 || (m_logging == 2 && msg.first->level <= Logger::LogLevel::WARN))
				m_pLogChannel->log(Poco::Message("", ucr::toUTF8(logline), prio[static_cast<int>(msg.first->level)]));
		}
		delete msg.first;
	}
	m_logBuffer.clear();

	LeaveCriticalSection(&m_cs);

	m_pOutputDoc->AppendLineWithAutoTrim(text);
}

/**
 * @brief Close all open windows.
 * 
 * Asks about saving unsaved files and then closes all open windows.
 */
void CMainFrame::OnWindowCloseAll()
{
	CMDIChildWnd *pChild = MDIGetActive();
	while (pChild != nullptr)
	{
		CDocument* pDoc;
		if ((pDoc = pChild->GetActiveDocument()) != nullptr)
		{
			if (!pDoc->SaveModified())
				return;
			pDoc->OnCloseDocument();
		}
		else if (GetFrameType(pChild) == FRAME_IMGFILE)
		{
			if (!static_cast<CImgMergeFrame *>(pChild)->CloseNow())
				return;
		}
		else if (GetFrameType(pChild) == FRAME_WEBPAGE)
		{
			if (!static_cast<CWebPageDiffFrame *>(pChild)->CloseNow())
				return;
		}
		else
		{
			pChild->DestroyWindow();
		}
		pChild = MDIGetActive();
	}
	return;
}

/**
 * @brief Enables Window/Close All item if there are open windows.
 */ 
void CMainFrame::OnUpdateWindowCloseAll(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(MDIGetActive() != nullptr);
}

/**
 * @brief Access to the singleton main frame (where we have some globals)
 */
CMainFrame * GetMainFrame()
{
	CWnd * mainwnd = AfxGetMainWnd();
	ASSERT(mainwnd != nullptr);
	CMainFrame *pMainframe = dynamic_cast<CMainFrame*>(mainwnd);
	ASSERT(pMainframe != nullptr);
	return pMainframe;
}

/**
 * @brief Opens dialog for user to Load, edit and save project files.
 * This dialog gets current compare paths and filter (+other properties
 * possible in project files) and initializes the dialog with them.
 */
void CMainFrame::OnSaveProject()
{
	CMultiDocTemplate* pOpenTemplate = theApp.GetOpenTemplate();
	if (m_pMenus[MENU_OPENVIEW] == nullptr)
		pOpenTemplate->m_hMenuShared = NewOpenViewMenu();
	COpenDoc *pOpenDoc = static_cast<COpenDoc *>(pOpenTemplate->CreateNewDocument());

	CFrameWnd * pFrame = GetActiveFrame();
	FRAMETYPE frame = pFrame ? GetFrameType(pFrame) : FRAME_OTHER;

	if (frame == FRAME_FILE || frame == FRAME_HEXFILE || frame == FRAME_IMGFILE || frame == FRAME_WEBPAGE)
	{
		if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		{
			PathContext paths;
			for (int pane = 0; pane < pMergeDoc->GetFileCount(); ++pane)
			{
				pOpenDoc->m_dwFlags[pane] = FFILEOPEN_PROJECT | (pMergeDoc->GetReadOnly(pane) ? FFILEOPEN_READONLY : 0);
				paths.SetPath(pane, pMergeDoc->GetPath(pane), false);
				pOpenDoc->m_strDesc[pane] = pMergeDoc->GetDescription(pane);
			}
			pOpenDoc->m_files = paths;
			pOpenDoc->m_bRecurse = GetOptionsMgr()->GetBool(OPT_CMP_INCLUDE_SUBDIRS);
			pOpenDoc->m_strExt = theApp.GetGlobalFileFilter()->GetMaskOrExpression();
			pOpenDoc->m_strUnpackerPipeline = pMergeDoc->GetUnpacker() ? pMergeDoc->GetUnpacker()->GetPluginPipeline() : _T("");
			pOpenDoc->m_strPredifferPipeline = pMergeDoc->GetPrediffer() ? pMergeDoc->GetPrediffer()->GetPluginPipeline() : _T("");
			switch (frame)
			{
			case FRAME_FILE:
			{
				CMergeDoc* pDoc = static_cast<CMergeDoc*>(pMergeDoc);
				if (pDoc->m_ptBuf[0]->GetTableEditing())
				{
					pOpenDoc->m_nWindowType = ID_MERGE_COMPARE_TABLE - ID_MERGE_COMPARE_TEXT + 1;
					pOpenDoc->m_cTableDelimiter = pDoc->m_ptBuf[0]->GetFieldDelimiter();
					pOpenDoc->m_cTableQuote = pDoc->m_ptBuf[0]->GetFieldEnclosure();
					pOpenDoc->m_bTableAllowNewLinesInQuotes = pDoc->m_ptBuf[0]->GetAllowNewlinesInQuotes();
				}
				else
				{
					pOpenDoc->m_nWindowType = ID_MERGE_COMPARE_TEXT - ID_MERGE_COMPARE_TEXT + 1;
				}
				break;
			}
			case FRAME_HEXFILE:
				pOpenDoc->m_nWindowType = ID_MERGE_COMPARE_HEX - ID_MERGE_COMPARE_TEXT + 1;
				break;
			case FRAME_IMGFILE:
				pOpenDoc->m_nWindowType = ID_MERGE_COMPARE_IMAGE - ID_MERGE_COMPARE_TEXT + 1;
				break;
			case FRAME_WEBPAGE:
				pOpenDoc->m_nWindowType = ID_MERGE_COMPARE_WEBPAGE - ID_MERGE_COMPARE_TEXT + 1;
				break;
			}
		}
	}
	else if (frame == FRAME_FOLDER)
	{
		// Get paths currently in compare
		if (const CDirDoc* pDoc = static_cast<const CDirDoc*>(pFrame->GetActiveDocument()))
		{
			const CDiffContext& ctxt = pDoc->GetDiffContext();

			// Set-up the dialog
			for (int pane = 0; pane < ctxt.GetCompareDirs(); ++pane)
			{
				pOpenDoc->m_dwFlags[pane] = FFILEOPEN_PROJECT | (pDoc->GetReadOnly(pane) ? FFILEOPEN_READONLY : 0);
				pOpenDoc->m_files.SetPath(pane, paths::AddTrailingSlash(ctxt.GetNormalizedPath(pane)));
				pOpenDoc->m_strDesc[pane] = pDoc->GetDescription(pane);
			}
			pOpenDoc->m_bRecurse = ctxt.m_bRecursive;
			pOpenDoc->m_strExt = static_cast<FileFilterHelper*>(ctxt.m_piFilterGlobal)->GetMaskOrExpression();
			pOpenDoc->m_hiddenItems = ctxt.m_vCurrentlyHiddenItems;
		}
	}

	CFrameWnd *pOpenFrame = pOpenTemplate->CreateNewFrame(pOpenDoc, nullptr);
	pOpenTemplate->InitialUpdateFrame(pOpenFrame, pOpenDoc);
}

/** 
 * @brief Start flashing window if window is inactive.
 */
void CMainFrame::StartFlashing()
{
	CWnd * activeWindow = GetActiveWindow();
	if (activeWindow != this)
		FlashWindowEx(FLASHW_ALL | FLASHW_TIMERNOFG, 3, 0);
}

void CMainFrame::OnActivateApp(BOOL bActive, DWORD dwThreadID)
{
	__super::OnActivateApp(bActive, dwThreadID);

	if (bActive && GetOptionsMgr()->GetInt(OPT_AUTO_RELOAD_MODIFIED_FILES) == AUTO_RELOAD_MODIFIED_FILES_ONWINDOWACTIVATED)
	{
		if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
			PostMessage(WM_USER + 1);
	}

	m_wndTabBar.UpdateActive(bActive);
}

void CMainFrame::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS FAR* lpncsp)
{
	RECT rcWindow = lpncsp->rgrc[0];
	__super::OnNcCalcSize(bCalcValidRects, lpncsp);
	if (m_bTabsOnTitleBar.value_or(false) && m_wndTabBar.IsVisible())
	{
		if (IsZoomed())
		{
			lpncsp->rgrc[0].top = rcWindow.top + 0;
			//lpncsp->rgrc[0].left += 1;
			//lpncsp->rgrc[0].right -= 1;
			lpncsp->rgrc[0].bottom -= 1;
		}
		else
			lpncsp->rgrc[0].top = rcWindow.top + 0;
	}
}

void CMainFrame::OnSize(UINT nType, int cx, int cy)
{
	m_wndTabBar.Update(m_bTabsOnTitleBar.value_or(false), (nType == SIZE_MAXIMIZED));
	__super::OnSize(nType, cx, cy);
}

BOOL CMainFrame::CreateToolbar()
{
	if (!m_wndMenuBar.Create(this))
	{
		return FALSE;
	}
	m_wndMenuBar.SetMDIButtonVisibility(static_cast<MDIButtonVisibility>(GetOptionsMgr()->GetInt(OPT_MDI_BUTTON_VISIBILITY)));

	// Remove TBSTYLE_TOOLTIPS if you don't want tooltips
	if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT | TBSTYLE_TRANSPARENT | TBSTYLE_TOOLTIPS))
	{
		return FALSE;
	}

	if (!m_wndReBar.Create(this, 0,
		WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_ALIGN_TOP))
	{
		return FALSE;
	}

	// Remove this if you don't want a resizable toolbar
	m_wndToolBar.SetBarStyle(m_wndToolBar.GetBarStyle() |
		CBRS_FLYBY | CBRS_SIZE_DYNAMIC);
	m_wndToolBar.GetToolBarCtrl().SetExtendedStyle(TBSTYLE_EX_DRAWDDARROWS);

	LoadToolbarImages();
	UpdateToolbar();

	m_wndReBar.AddBar(&m_wndMenuBar);
	m_wndReBar.AddBar(&m_wndToolBar, nullptr, nullptr, RBBS_GRIPPERALWAYS | RBBS_FIXEDBMP | RBBS_BREAK);

	if (!GetOptionsMgr()->GetBool(OPT_SHOW_TOOLBAR))
	{
		__super::ShowControlBar(&m_wndToolBar, false, 0);
	}

	if (!GetOptionsMgr()->GetBool(OPT_SHOW_MENUBAR))
	{
		__super::ShowControlBar(&m_wndMenuBar, false, 0);
		m_wndMenuBar.SetAlwaysVisible(false);
	}

	m_wndReBar.LoadStateFromString(GetOptionsMgr()->GetString(OPT_REBAR_STATE).c_str());
	if (HWND hTip = m_wndToolBar.GetToolBarCtrl().GetToolTips()->GetSafeHwnd())
		DarkMode::setDarkTooltips(hTip, static_cast<int>(DarkMode::ToolTipsType::tooltip));
	return TRUE;
}

CSize CMainFrame::GetToolbarButtonSize() const
{
	const int toolbarUnit = MulDiv(8, GetSystemMetrics(SM_CXSMICON), 16);
	const int imageSize = toolbarUnit *
		(2 + std::clamp(GetOptionsMgr()->GetInt(OPT_TOOLBAR_SIZE),
			0, ID_TOOLBAR_HUGE - ID_TOOLBAR_SMALL));
	return CSize(imageSize + toolbarUnit, imageSize + toolbarUnit);
}

/** @brief Load toolbar images from the resource. */
void CMainFrame::LoadToolbarImages()
{
	const int cxSMICON = GetSystemMetrics(SM_CXSMICON);
	const int toolbarNewImgSize = MulDiv(8, cxSMICON, 16) * 
		(2 + std::clamp(GetOptionsMgr()->GetInt(OPT_TOOLBAR_SIZE), 0, ID_TOOLBAR_HUGE - ID_TOOLBAR_SMALL));
	CToolBarCtrl& BarCtrl = m_wndToolBar.GetToolBarCtrl();
	CImageList imgEnabled, imgDisabled;
	if (!LoadPngResourceToImageList(AfxGetInstanceHandle(), IDR_TOOLBAR_ENABLED32_PNG, ToolbarButtons::GetToolbarImageCount(),
		toolbarNewImgSize, toolbarNewImgSize - 1, imgEnabled, &imgDisabled))
	{
		TRACE(_T("LoadToolbarImages: failed to load toolbar resource %u\n"), IDR_TOOLBAR_ENABLED32_PNG);
		return;
	}
	
	if (CImageList* pImgList = BarCtrl.SetImageList(&imgEnabled))
		pImgList->DeleteImageList();
	if (CImageList* pImgList = BarCtrl.SetDisabledImageList(&imgDisabled))
		pImgList->DeleteImageList();
	imgEnabled.Detach();
	imgDisabled.Detach();

	const CSize sizeButton = GetToolbarButtonSize();
	BarCtrl.SetButtonSize(sizeButton);
}

void CMainFrame::UpdateToolbarBandSize()
{
	const CSize sizeButton = GetToolbarButtonSize();
	REBARBANDINFO rbbi{ sizeof rbbi };
	rbbi.fMask = RBBIM_CHILDSIZE;
	rbbi.cyMinChild = sizeButton.cy;
	m_wndReBar.GetReBarCtrl().SetBandInfo(1, &rbbi);
}

std::vector<UINT> CMainFrame::GetToolbarButtons()
{
	auto* pFrame = GetActiveFrame();
	if (!pFrame || GetWindowsManager().GetChildCount() == 0)
		return ToolbarButtons::GetToolbarButtons(FRAME_NONE, 0, false, false);
	int nFiles = 0;
	FRAMETYPE frame = GetFrameType(pFrame);
	bool bHasDirDoc = false;
	bool bHasMergeResultPane = false;
	if (auto* pMergeDoc = GetActiveIMergeDoc())
	{
		nFiles = pMergeDoc->GetFileCount();
		bHasDirDoc = pMergeDoc->GetDirDoc() != nullptr;
		if (auto* pMergeDoc2 = dynamic_cast<CMergeDoc*>(pMergeDoc))
			bHasMergeResultPane = pMergeDoc2->IsMergeResultPaneVisible();
	}
	return ToolbarButtons::GetToolbarButtons(frame, nFiles, bHasDirDoc, bHasMergeResultPane);
}

void CMainFrame::UpdateToolbar()
{
	auto toolbarIcons = GetToolbarButtons();
	int toolbarIconCount = static_cast<int>(toolbarIcons.size());

	if (m_toolbarButtons == toolbarIcons)
		return;

	CToolBarCtrl& barCtrl = m_wndToolBar.GetToolBarCtrl();

	barCtrl.SetRedraw(FALSE);

	// Remove all existing buttons
	int buttonCount = barCtrl.GetButtonCount();
	while (buttonCount > 0)
		barCtrl.DeleteButton(--buttonCount);

	// Add buttons with correct image indices
	std::vector<TBBUTTON> buttons(toolbarIconCount);
	for (int i = 0; i < toolbarIconCount; i++)
	{
		TBBUTTON& btn = buttons[i];
		UINT cmdID = toolbarIcons[i];
		if (cmdID == 0)
		{
			// Separator - create a button with specific separator properties
			btn.idCommand = 0;
			btn.fsState = TBSTATE_ENABLED;
			btn.fsStyle = TBSTYLE_SEP;
			btn.iBitmap = 0;
		}
		else
		{
			// Get the image index for this command
			btn.idCommand = cmdID;
			btn.iBitmap = ToolbarButtons::GetToolbarImageIndex(cmdID);
			btn.fsState = TBSTATE_ENABLED;
			btn.fsStyle = TBSTYLE_BUTTON;

			// Check if this button should have dropdown style
			if (cmdID == ID_OPTIONS || cmdID == ID_FILE_NEW || 
				cmdID == ID_FILE_OPEN || cmdID == ID_FILE_SAVE)
			{
				btn.fsStyle |= TBSTYLE_DROPDOWN;
			}
		}
	}
	barCtrl.AddButtons(static_cast<int>(buttons.size()), buttons.data());
	// Required to keep this in sync with MFC's internal button count (m_nCount)
	m_wndToolBar.m_nCount = static_cast<int>(toolbarIconCount);

	barCtrl.SetRedraw(TRUE);

	m_toolbarButtons = std::move(toolbarIcons);
}

/**
 * @brief Called when the document title is modified.
 */
void CMainFrame::OnUpdateFrameTitle(BOOL bAddToTitle)
{
	CFrameWnd::OnUpdateFrameTitle(bAddToTitle);
	
	if (m_wndTabBar.m_hWnd != nullptr)
		m_wndTabBar.UpdateTabs();
}

/** @brief Show none/small/big/huge toolbar. */
void CMainFrame::OnToolbarSize(UINT id)
{
	if (id == ID_TOOLBAR_NONE)
	{
		GetOptionsMgr()->SaveOption(OPT_SHOW_TOOLBAR, false);
		__super::ShowControlBar(&m_wndToolBar, false, 0);
	}
	else
	{
		GetOptionsMgr()->SaveOption(OPT_SHOW_TOOLBAR, true);
		GetOptionsMgr()->SaveOption(OPT_TOOLBAR_SIZE, id - ID_TOOLBAR_SMALL);

		LoadToolbarImages();
		UpdateToolbarBandSize();

		__super::ShowControlBar(&m_wndToolBar, true, 0);
	}
}

/** @brief Show none/small/big/huge toolbar. */
void CMainFrame::OnUpdateToolbarSize(CCmdUI *pCmdUI)
{
	if (!GetOptionsMgr()->GetBool(OPT_SHOW_TOOLBAR))
		pCmdUI->SetRadio(pCmdUI->m_nID == ID_TOOLBAR_NONE);
	else
		pCmdUI->SetRadio((pCmdUI->m_nID - ID_TOOLBAR_SMALL) == static_cast<UINT>(GetOptionsMgr()->GetInt(OPT_TOOLBAR_SIZE)));
}

/** @brief Lang aware version of CFrameWnd::OnToolTipText() */
BOOL CMainFrame::OnToolTipText(UINT, NMHDR* pNMHDR, LRESULT* pResult)
{
	ASSERT(pNMHDR->code == TTN_NEEDTEXTA || pNMHDR->code == TTN_NEEDTEXTW);

	// need to handle both ANSI and UNICODE versions of the message
	TOOLTIPTEXTA* pTTTA = (TOOLTIPTEXTA*)pNMHDR;
	TOOLTIPTEXTW* pTTTW = (TOOLTIPTEXTW*)pNMHDR;
	String strFullText;
	CString strTipText;
	UINT_PTR nID = pNMHDR->idFrom;
	if (pNMHDR->code == TTN_NEEDTEXTA && (pTTTA->uFlags & TTF_IDISHWND) ||
		pNMHDR->code == TTN_NEEDTEXTW && (pTTTW->uFlags & TTF_IDISHWND))
	{
		// idFrom is actually the HWND of the tool
		nID = ::GetDlgCtrlID((HWND)nID);
	}

	if (nID != 0) // will be zero on a separator
	{
		// check replace mice scrolling multiline tooltips
		const static std::unordered_map<UINT, UINT> miceShortcut =
		{
			 {ID_PREVDIFF, ID_MICE_PREVDIFF}
			,{ID_NEXTDIFF, ID_MICE_NEXTDIFF}
			,{ID_L2R,      ID_MICE_L2R}
			,{ID_R2L,      ID_MICE_R2L}
			,{ID_L2RNEXT,  ID_MICE_L2RNEXT}
			,{ID_R2LNEXT,  ID_MICE_R2LNEXT}
		};
		auto mID = miceShortcut.find(static_cast<UINT>(nID));
		if (mID != miceShortcut.end())
		{
			nID = mID->second;

			static bool firstCall = true;
			if (firstCall)
			{
				firstCall = false;
				// Setup multiline tooltips
				LONG_PTR dwStyle = ::GetWindowLongPtr(pNMHDR->hwndFrom, GWL_EXSTYLE);
				dwStyle |= TTS_NOPREFIX;
				::SetWindowLongPtr(pNMHDR->hwndFrom, GWL_EXSTYLE, dwStyle);
				::SendMessage(pNMHDR->hwndFrom, TTM_SETMAXTIPWIDTH, 0, 1024);
			}
		}

		strFullText = I18n::LoadString(static_cast<UINT>(nID));
		// don't handle the message if no string resource found
		if (strFullText.empty())
			return FALSE;

		// this is the command id, not the button index
		// skip first position of newline character, accept multiline
		const auto newline1st = strFullText.find(_T("\n"));
		if (newline1st == String::npos)
			return FALSE;
		strTipText = strFullText.substr(newline1st + 1).c_str();
	}
	if (pNMHDR->code == TTN_NEEDTEXTA)
	{
		m_upszLongTextA.reset(new CHAR[256]);
		pTTTA->lpszText = m_upszLongTextA.get();
		_wcstombsz(pTTTA->lpszText, strTipText, 256);
	}
	else
	{
		m_upszLongTextW.reset(new WCHAR[256]);
		pTTTW->lpszText = m_upszLongTextW.get();
		lstrcpyn(pTTTW->lpszText, strTipText, 256);
	}
	*pResult = 0;

	// bring the tooltip window above other popup windows
	::SetWindowPos(pNMHDR->hwndFrom, HWND_TOP, 0, 0, 0, 0,
		SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOOWNERZORDER);

	return TRUE;    // message was handled
}

/**
 * @brief Ask user for close confirmation when closing the mainframe.
 * This function asks if user wants to close multiple open windows when user
 * selects (perhaps accidentally) to close WinMerge (application).
 * @return true if user agreeds to close all windows.
 */
bool CMainFrame::AskCloseConfirmation()
{
	const DirDocList &dirdocs = GetAllDirDocs();
	const MergeDocList &mergedocs = GetAllMergeDocs();

	int ret = IDYES;
	const size_t count = dirdocs.GetCount() + mergedocs.GetCount();
	if (count > 1)
	{
		// Check that we don't have one empty dirdoc + mergedoc situation.
		// That happens since we open "hidden" dirdoc for every file compare.
		if (dirdocs.GetCount() == 1)
		{
			IDirDoc *pDoc = dirdocs.GetHead();
			if (!pDoc->HasDiffs())
				return true;
		}
		ret = I18n::MessageBox(IDS_CLOSEALL_WINDOWS, MB_YESNO | MB_ICONWARNING);
	}
	return (ret == IDYES);
}

/**
 * @brief Shows the release notes for user.
 * This function opens release notes HTML document into browser.
 */
void CMainFrame::OnHelpReleasenotes()
{
	String sPath = paths::ConcatPath(env::GetProgPath(),strutils::format(RelNotes, I18n::GetLangName()));
	if (paths::DoesPathExist(sPath) != paths::IS_EXISTING_FILE)
		sPath = paths::ConcatPath(env::GetProgPath(), strutils::format(RelNotes, _T("")));
	shell::Open(sPath.c_str());
}

/**
 * @brief Shows the translations page.
 * This function opens translations page URL into browser.
 */
void CMainFrame::OnHelpTranslations()
{
	shell::Open(TranslationsUrl);
}

/**
 * @brief Called when user selects File/Open Conflict...
 */
void CMainFrame::OnFileOpenConflict()
{
	String conflictFile;
	if (SelectFile(GetSafeHwnd(), conflictFile))
	{
		DoOpenConflict(conflictFile);
	}
}

/**
 * @brief Called when user selects File/Open Clipboard
 */
void CMainFrame::OnFileOpenClipboard()
{
	DoOpenClipboard();
}

bool CMainFrame::DoOpenClipboard(UINT nID, int nBuffers /*= 2*/, const fileopenflags_t dwFlags[] /*= nullptr*/,
	const String strDesc[] /*= nullptr*/,
	const PackingInfo* infoUnpacker /*= nullptr*/,
	const PrediffingInfo* infoPrediffer /*= nullptr*/,
	const AligningInfo* infoAligner /*= nullptr*/,
	const OpenParams* pOpenParams /*= nullptr*/)
{
	auto historyItems = ClipboardHistory::GetItems(nBuffers, nBuffers);

	String strDesc2[3];
	fileopenflags_t dwFlags2[3];
	for (int i = 0; i < nBuffers; ++i)
	{
		strDesc2[i] = (strDesc && !strDesc[i].empty()) ?
			strDesc[i] : historyItems[nBuffers - i - 1].description;
		dwFlags2[i] = (dwFlags ? dwFlags[i] : 0) | FFILEOPEN_NOMRU;
	}
	for (int i = 0; i < 2; ++i)
	{
		PathContext tmpPathContext;
		for (int pane = 0; pane < nBuffers; ++pane)
		{
			auto item = historyItems[nBuffers - pane - 1];
			if (i == 0 && item.pBitmapTempFile)
			{
				tmpPathContext.SetPath(pane, item.pBitmapTempFile->GetPath());
				m_tempFiles.push_back(item.pBitmapTempFile);
			}
			if (i == 1 && item.pTextTempFile)
			{
				tmpPathContext.SetPath(pane, item.pTextTempFile->GetPath());
				m_tempFiles.push_back(item.pTextTempFile);
			}
		}
		if (tmpPathContext.GetSize() == nBuffers)
			DoFileOpen(nID, &tmpPathContext, dwFlags2, strDesc2, _T(""), infoUnpacker, infoPrediffer, infoAligner, pOpenParams);
	}
	return true;
}

/**
 * @brief Select and open conflict file for resolving.
 * This function lets user to select conflict file to resolve.
 * Then we parse conflict file to two files to "merge" and
 * save resulting file over original file.
 *
 * Set left-side file read-only as it is the repository file which cannot
 * be modified anyway. Right-side file is user's file which is set as
 * modified by default so user can just save it and accept workspace
 * file as resolved file.
 * @param [in] conflictFile Full path to conflict file to open.
 * @param [in] checked If true, do not check if it really is project file.
 * @return `true` if conflict file was opened for resolving.
 */
bool CMainFrame::DoOpenConflict(const String& conflictFile, const String strDesc[] /*= nullptr*/, bool checked /*= false*/)
{
	bool conflictCompared = false;

	if (!checked)
	{
		bool confFile = ConflictFileParser::IsConflictFile(conflictFile);
		if (!confFile)
		{
			String message = strutils::format_string1(_("The file\n%1\nis not a conflict file."), conflictFile);
			AfxMessageBox(message.c_str(), MB_ICONSTOP);
			return false;
		}
	}

	// Create temp files and put them into the list,
	// from where they get deleted when MainFrame is deleted.
	String ext = paths::FindExtension(conflictFile);
	auto wTemp = std::make_shared<TempFile>(TempFile());
	String workFile = wTemp->Create(_T("confw_"), ext);
	m_tempFiles.push_back(wTemp);
	auto vTemp = std::make_shared<TempFile>(TempFile());
	String revFile = vTemp->Create(_T("confv_"), ext);
	m_tempFiles.push_back(vTemp);
	auto bTemp = std::make_shared<TempFile>(TempFile());
	String baseFile = vTemp->Create(_T("confb_"), ext);
	m_tempFiles.push_back(bTemp);

	// Parse conflict file into two files.
	bool inners, threeWay;
	int iGuessEncodingType = GetOptionsMgr()->GetInt(OPT_CP_DETECT);
	bool success = ConflictFileParser::ParseConflictFile(conflictFile, workFile, revFile, baseFile, iGuessEncodingType, inners, threeWay);

	if (success)
	{
		// Open parsed conflict sides. The result pane, when requested, saves
		// its merged text over the original conflict file.
		OpenTextFileParams openParams;
		openParams.m_strSaveAsPath = conflictFile;
		if (!threeWay)
		{
			String strDesc2[2] = { 
				(strDesc && !strDesc[0].empty()) ? strDesc[0] : _("Theirs File"),
				(strDesc && !strDesc[2].empty()) ? strDesc[2] : _("Mine File") };
			fileopenflags_t dwFlags[2] = {FFILEOPEN_READONLY | FFILEOPEN_NOMRU,
				GetOptionsMgr()->GetBool(OPT_MERGE_RESULT_PANE_ENABLED) ? FFILEOPEN_READONLY | FFILEOPEN_NOMRU | FFILEOPEN_SETFOCUS : FFILEOPEN_NOMRU | FFILEOPEN_MODIFIED};
			PathContext tmpPathContext(revFile, workFile);
			conflictCompared = DoFileOrFolderOpen(&tmpPathContext, dwFlags, strDesc2, L"", nullptr, nullptr, nullptr, nullptr, 0, &openParams);
		}
		else
		{
			String strDesc3[3] = {
				(strDesc && !strDesc[0].empty()) ? strDesc[0] : _("Base File"),
				(strDesc && !strDesc[1].empty()) ? strDesc[1] : _("Theirs File"),
				(strDesc && !strDesc[2].empty()) ? strDesc[2] : _("Mine File") };
			PathContext tmpPathContext(baseFile, revFile, workFile);
			fileopenflags_t dwFlags[3] = {FFILEOPEN_READONLY | FFILEOPEN_NOMRU, FFILEOPEN_READONLY | FFILEOPEN_NOMRU, 
				GetOptionsMgr()->GetBool(OPT_MERGE_RESULT_PANE_ENABLED) ? FFILEOPEN_READONLY | FFILEOPEN_NOMRU | FFILEOPEN_SETFOCUS : FFILEOPEN_NOMRU | FFILEOPEN_MODIFIED};
			conflictCompared = DoFileOrFolderOpen(&tmpPathContext, dwFlags, strDesc3, L"", nullptr, nullptr, nullptr, nullptr, 0, &openParams);
		}
	}
	else
	{
		I18n::MessageBox(IDS_ERROR_CONF_RESOLVE, MB_ICONSTOP);
	}
	return conflictCompared;
}

bool CMainFrame::DoSelfCompare(UINT nID, const String& file, const String strDesc[] /*= nullptr*/,
	const PackingInfo *infoUnpacker /*= nullptr*/,
	const PrediffingInfo *infoPrediffer /*= nullptr*/,
	const AligningInfo *infoAligner /*= nullptr*/,
	const OpenParams *pOpenParams /*= nullptr*/)
{
	String ext = paths::FindExtension(file);
	auto wTemp = std::make_shared<TempFile>(TempFile());
	String copiedFile;
	if (paths::IsURL(file))
	{
		CWaitCursor wait;
		copiedFile = file;
		PackingInfo infoUnpacker2 = infoUnpacker ? *infoUnpacker : PackingInfo{};
		PluginPipelineContext pipelineContext;
		pipelineContext.filteredFilenames = copiedFile;
		pipelineContext.variables = { copiedFile };
		if (!infoUnpacker2.Unpacking(0, nullptr, copiedFile, pipelineContext))
		{
			String sError = strutils::format_string1(_("File not unpacked: %1"), file);
			AfxMessageBox(sError.c_str(), MB_OK | MB_ICONSTOP | MB_MODELESS);
			return false;
		}
		wTemp->Attach(copiedFile);
	}
	else
	{
		copiedFile = wTemp->Create(_T("self-compare_"), ext);
		try
		{
			TFile(file).copyTo(copiedFile);
		}
		catch (Poco::Exception& e)
		{
			RootLogger::Error(e.displayText());
		}
	}
	m_tempFiles.push_back(wTemp);

	String strDesc2[2] = { 
		(strDesc && !strDesc[0].empty()) ? strDesc[0] : _("Original File"),
		(strDesc && !strDesc[1].empty()) ? strDesc[1] : _("") };
	fileopenflags_t dwFlags[2] = {FFILEOPEN_READONLY | FFILEOPEN_NOMRU, FFILEOPEN_NOMRU};
	PathContext tmpPathContext(copiedFile, file);
	bool result = DoFileOpen(nID, &tmpPathContext, dwFlags, strDesc2, _T(""), infoUnpacker, infoPrediffer, infoAligner, pOpenParams);

	// Register in MRU using AddToRecentDocs with single-file PathContext in self-compare mode
	if (result)
		AddToRecentDocs(PathContext(file), (unsigned *)dwFlags, strDesc, _T(""), infoUnpacker, infoPrediffer, infoAligner, nID, pOpenParams, true);

	return result;
}

/**
 * @brief Get type of frame (File/Folder compare).
 * @param [in] pFrame Pointer to frame to check.
 * @return FRAMETYPE of the given frame.
*/
CMainFrame::FRAMETYPE CMainFrame::GetFrameType(const CFrameWnd * pFrame)
{
	bool bMergeFrame = !!pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame));
	bool bHexMergeFrame = !!pFrame->IsKindOf(RUNTIME_CLASS(CHexMergeFrame));
	bool bImgMergeFrame = !!pFrame->IsKindOf(RUNTIME_CLASS(CImgMergeFrame));
	bool bWebPageDiffFrame = !!pFrame->IsKindOf(RUNTIME_CLASS(CWebPageDiffFrame));
	bool bDirFrame = !!pFrame->IsKindOf(RUNTIME_CLASS(CDirFrame));

	if (bMergeFrame)
		return FRAME_FILE;
	else if (bHexMergeFrame)
		return FRAME_HEXFILE;
	else if (bImgMergeFrame)
		return FRAME_IMGFILE;
	else if (bWebPageDiffFrame)
		return FRAME_WEBPAGE;
	else if (bDirFrame)
		return FRAME_FOLDER;
	else
		return FRAME_OTHER;
}

/**
 * @brief Show the plugins list dialog.
 */
void CMainFrame::OnPluginsList()
{
	PluginsListDlg dlg;
	dlg.DoModal();
}

void CMainFrame::OnMenubarButtonDropDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	m_wndMenuBar.OnMenuBarMenuItem(reinterpret_cast<LPNMTOOLBAR>(pNMHDR)->iItem);
	*pResult = 0;
}

void CMainFrame::OnToolbarButtonDropDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTOOLBAR pToolBar = reinterpret_cast<LPNMTOOLBAR>(pNMHDR);
	m_wndToolBar.ClientToScreen(&(pToolBar->rcButton));
	BCMenu menu;
	int id;
	switch (pToolBar->iItem)
	{
	case ID_FILE_NEW:
		id = IDR_POPUP_NEW;
		break;
	case ID_FILE_OPEN:
		id = IDR_POPUP_OPEN;
		break;
	case ID_FILE_SAVE:
		id = IDR_POPUP_SAVE;
		break;
	default:
		id = IDR_POPUP_DIFF_OPTIONS;
		break;
	}
	VERIFY(menu.LoadMenu(id));
	I18n::TranslateMenu(menu.m_hMenu);
	CMenu* pPopup = menu.GetSubMenu(0);
	if (pPopup != nullptr)
	{
		pPopup->TrackPopupMenu(TPM_RIGHTALIGN | TPM_RIGHTBUTTON, 
			pToolBar->rcButton.right, pToolBar->rcButton.bottom, this);
	}
	*pResult = 0;
}

void CMainFrame::OnDiffWhitespace(UINT nID)
{
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_WHITESPACE, nID - ID_DIFF_OPTIONS_WHITESPACE_COMPARE);
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffWhitespace(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio((pCmdUI->m_nID - ID_DIFF_OPTIONS_WHITESPACE_COMPARE) == static_cast<UINT>(GetOptionsMgr()->GetInt(OPT_CMP_IGNORE_WHITESPACE)));
	pCmdUI->Enable();
}

void CMainFrame::OnDiffIgnoreBlankLines()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_BLANKLINES, !GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_BLANKLINES));
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffIgnoreBlankLines(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_BLANKLINES));
	pCmdUI->Enable();
}

void CMainFrame::OnDiffIgnoreCase()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_CASE, !GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_CASE));
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffIgnoreCase(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_CASE));
	pCmdUI->Enable();
}

void CMainFrame::OnDiffIgnoreNumbers()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_NUMBERS, !GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_NUMBERS));
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffIgnoreNumbers(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_NUMBERS));
	pCmdUI->Enable();
}

void CMainFrame::OnDiffIgnoreEOL()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_EOL, !GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_EOL));
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffIgnoreEOL(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_EOL));
	pCmdUI->Enable();
}

void CMainFrame::OnDiffIgnoreCP()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_CODEPAGE, !GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_CODEPAGE));
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffIgnoreCP(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_CODEPAGE));
	pCmdUI->Enable();
}

void CMainFrame::OnDiffIgnoreComments()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_FILTER_COMMENTLINES, !GetOptionsMgr()->GetBool(OPT_CMP_FILTER_COMMENTLINES));
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffIgnoreComments(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_FILTER_COMMENTLINES));
	pCmdUI->Enable();
}

void CMainFrame::OnDiffIgnoreMissingTrailingEol()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_MISSING_TRAILING_EOL, !GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_MISSING_TRAILING_EOL));
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffIgnoreMissingTrailingEol(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_MISSING_TRAILING_EOL));
	pCmdUI->Enable();
}

void CMainFrame::OnDiffIgnoreLineBreaks()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_IGNORE_LINE_BREAKS, !GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_LINE_BREAKS));
	ApplyDiffOptions();
}

void CMainFrame::OnUpdateDiffIgnoreLineBreaks(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_IGNORE_LINE_BREAKS));
	pCmdUI->Enable();
}

void CMainFrame::OnIncludeSubfolders()
{
	GetOptionsMgr()->SaveOption(OPT_CMP_INCLUDE_SUBDIRS, !GetOptionsMgr()->GetBool(OPT_CMP_INCLUDE_SUBDIRS));
	// Update all dirdoc settings
	for (auto pDirDoc : GetAllDirDocs())
		pDirDoc->RefreshOptions();
	for (auto pOpenDoc : GetAllOpenDocs())
		pOpenDoc->RefreshOptions();
}

void CMainFrame::OnUpdateIncludeSubfolders(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(GetOptionsMgr()->GetBool(OPT_CMP_INCLUDE_SUBDIRS));
	pCmdUI->Enable();
}

void CMainFrame::OnCompareMethod(UINT nID)
{ 
	GetOptionsMgr()->SaveOption(OPT_CMP_METHOD, nID - ID_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS);
	for (auto pOpenDoc : GetAllOpenDocs())
		pOpenDoc->RefreshOptions();
}

void CMainFrame::OnUpdateCompareMethod(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio((pCmdUI->m_nID - ID_DIFF_OPTIONS_COMPMETHOD_FULL_CONTENTS) == static_cast<UINT>(GetOptionsMgr()->GetInt(OPT_CMP_METHOD)));
	pCmdUI->Enable();
}

LRESULT CMainFrame::OnMDIButtonContextMenu(WPARAM wParam, LPARAM lParam)
{
	CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
	if (pt.x == -1 && pt.y == -1)
		::GetCursorPos(&pt);
	CMenu menu;
	menu.CreatePopupMenu();

	auto visibility = GetOptionsMgr()->GetInt(OPT_MDI_BUTTON_VISIBILITY);

	UINT flagsAuto = MF_STRING | (visibility == static_cast<int>(MDIButtonVisibility::AutoHide) ? MF_CHECKED : 0);
	UINT flagsShow = MF_STRING | (visibility == static_cast<int>(MDIButtonVisibility::AlwaysShow) ? MF_CHECKED : 0);
	UINT flagsHide = MF_STRING | (visibility == static_cast<int>(MDIButtonVisibility::AlwaysHide) ? MF_CHECKED : 0);

	menu.AppendMenu(flagsAuto, 1, _("&Auto-hide MDI buttons").c_str());
	menu.AppendMenu(flagsShow, 2, _("Always &show MDI buttons").c_str());
	menu.AppendMenu(flagsHide, 3, _("Always &hide MDI buttons").c_str());

	int cmd = menu.TrackPopupMenu(
		TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
		pt.x, pt.y, this);

	if (cmd == 0)
		return 0;

	MDIButtonVisibility newVis = MDIButtonVisibility::AutoHide;
	switch (cmd)
	{
	case 2: newVis = MDIButtonVisibility::AlwaysShow; break;
	case 3: newVis = MDIButtonVisibility::AlwaysHide; break;
	}

	GetOptionsMgr()->SaveOption(OPT_MDI_BUTTON_VISIBILITY, static_cast<int>(newVis));
	m_wndMenuBar.SetMDIButtonVisibility(newVis);

	return 0;
}

void CMainFrame::OnMRUs(UINT nID)
{
	std::vector<MruHelper::RecentCompare> mrus = MruHelper::GetRecentCompares(GetOptionsMgr()->GetInt(OPT_MRU_MAX));
	const size_t idx = static_cast<size_t>(nID) - ID_MRU_FIRST;
	if (idx < mrus.size())
		OpenRecentCompare(mrus[idx].params);
}

/**
 * @brief Open a comparison of the recent comparison list (MruHelper::GetRecentCompares)
 * @param [in] params Command line parameters of the entry (without the program name)
 */
void CMainFrame::OpenRecentCompare(const String& params)
{
	// The first token is the program name, which MergeCmdLineInfo skips
	MergeCmdLineInfo cmdInfo((_T("WinMergeU.exe ") + params).c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo, this);
}

void CMainFrame::OnUpdateNoMRUs(CCmdUI* pCmdUI)
{
	// append the MRU submenu
	CMenu *pMenu = pCmdUI->m_pSubMenu ? pCmdUI->m_pSubMenu : pCmdUI->m_pMenu;
	if (pMenu == nullptr)
		return;
	HMENU hMenu = pMenu->m_hMenu;
	
	// empty the menu
	size_t i = ::GetMenuItemCount(hMenu);
	while (i --)
		::DeleteMenu(hMenu, 0, MF_BYPOSITION);

	std::vector<MruHelper::RecentCompare> mrus = MruHelper::GetRecentCompares(GetOptionsMgr()->GetInt(OPT_MRU_MAX));
	// Menu IDs are limited to ID_MRU_FIRST..ID_MRU_LAST (OPT_MRU_MAX allows more items)
	if (mrus.size() > ID_MRU_LAST - ID_MRU_FIRST + 1)
		mrus.resize(ID_MRU_LAST - ID_MRU_FIRST + 1);

	if (mrus.size() == 0)
	{
		// no script : create a <empty> entry
		::AppendMenu(hMenu, MF_STRING, ID_NO_MRU, I18n::LoadString(IDS_NO_EDIT_SCRIPTS).c_str());
	}
	else
	{
		// or fill in the submenu with the scripts names
		int ID = ID_MRU_FIRST;	// first ID in menu
		for (i = 0 ; i < mrus.size() ; i++, ID++)
			::AppendMenu(hMenu, MF_STRING, ID, 
				((i < 9 ?
					strutils::format(_T("&%d %.128s"), i+1, mrus[i].title) :
					strutils::format(_T("&%c %.128s"), 'a' + i - 9, mrus[i].title))
					).c_str());
	}

	pCmdUI->Enable(true);
}

/**
 * @brief Switch Merging/Editing mode and update
 * buffer read-only states accordingly
 */
void CMainFrame::OnMergingMode()
{
	bool bMergingMode = theApp.GetMergingMode();

	if (!bMergingMode)
		I18n::MessageBox(IDS_MERGE_MODE, MB_ICONINFORMATION | MB_DONT_DISPLAY_AGAIN, IDS_MERGE_MODE);
	theApp.SetMergingMode(!bMergingMode);
}

/**
 * @brief Update Menuitem for Merging Mode
 */
void CMainFrame::OnUpdateMergingMode(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(true);
	pCmdUI->SetCheck(theApp.GetMergingMode());
}

/**
 * @brief Update MergingMode UI in statusbar
 */
void CMainFrame::OnUpdateMergingStatus(CCmdUI *pCmdUI)
{
	String text = theApp.GetMergingMode() ? _T("\u2191\u2193") : _T("Alt");
	pCmdUI->SetText(text.c_str());
	pCmdUI->Enable(true);
}

/**
 * @brief Update plugin name
 * @param [in] pCmdUI UI component to update.
 */
void CMainFrame::OnUpdatePluginName(CCmdUI* pCmdUI)
{
	std::vector<SubPaneButton> buttons;
	String pluginNames;
	if (auto pMergeDoc = GetActiveIMergeDoc())
	{
		const PackingInfo* infoUnpacker = pMergeDoc->GetUnpacker();
		if (infoUnpacker && !infoUnpacker->GetPluginPipeline().empty())
			pluginNames += infoUnpacker->GetPluginPipeline() + _T("&&");
		const PrediffingInfo* infoPrediffer = pMergeDoc->GetPrediffer();
		if (infoPrediffer && !infoPrediffer->GetPluginPipeline().empty())
			pluginNames += infoPrediffer->GetPluginPipeline() + _T("&&");
		const AligningInfo* infoAligner = pMergeDoc->GetAligner();
		if (infoAligner && !infoAligner->GetPluginPipeline().empty())
			pluginNames += infoAligner->GetPluginPipeline() + _T("&&");
		const EditorScriptInfo* infoEditorScript = pMergeDoc->GetEditorScript();
		if (infoEditorScript && !infoEditorScript->GetPluginPipeline().empty())
			pluginNames += infoEditorScript->GetPluginPipeline() + _T("&&");
		if (!pluginNames.empty())
			pluginNames = pluginNames.substr(0, pluginNames.length() - 1);
		else
			pluginNames = strutils::strip_hot_key(_("&Plugins"));
		if (m_wndStatusBar.GetPaneIcon(1) == nullptr)
		{
			if (!m_hIconPlugin)
				m_hIconPlugin = ::LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_PLUGINS));
			m_wndStatusBar.SetPaneIcon(1, m_hIconPlugin);
		}
		buttons.push_back({ strutils::strip_hot_key(_("Unpac&ker")) });
		switch (pMergeDoc->GetDocumentType())
		{
		case IMergeDoc::Text:
		case IMergeDoc::Table:
			buttons.push_back({ strutils::strip_hot_key(_("&Prediffer")) });
			buttons.push_back({ strutils::strip_hot_key(_("Ali&gner")) });
			break;
		}
	}
	else
	{
		m_wndStatusBar.SetPaneIcon(1, nullptr);
	}
	pCmdUI->SetText(pluginNames.c_str());
	m_wndStatusBar.SetSubPaneButtons(1, buttons);
}

/**
 * @brief Called to update the item count in the status bar
 */
void CMainFrame::OnUpdateStatusNum(CCmdUI* pCmdUI)
{
	pCmdUI->SetText(_T(""));
}

/**
 * @brief Called when user clicks on the status bar
 */
void CMainFrame::OnStatusBarClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	LPNMMOUSE pNMMouse = reinterpret_cast<LPNMMOUSE>(pNMHDR);
	int index = static_cast<int>(pNMMouse->dwItemSpec);
	if (index < 0)
		return;
	if (index == 1)
	{
		CPoint point = pNMMouse->pt;
		int subidx = m_wndStatusBar.HitTestSubPaneButton(index, point);
		if (subidx < 0)
			return;
		if (auto pMergeDoc = GetActiveIMergeDoc())
		{
			PathContext paths;
			for (int i = 0; i < pMergeDoc->GetFileCount(); ++i)
				paths.SetPath(i, pMergeDoc->GetPath(i));
			String filteredFilenames = strutils::join(paths.begin(), paths.end(), _T("|"));
			std::vector<CRect> rects;
			m_wndStatusBar.GetSubPaneButtonRects(index, rects);
			CPoint pt = CPoint(rects[subidx].left, rects[subidx].top);
			m_wndStatusBar.ClientToScreen(&pt);
			if (subidx == 0)
				PluginMenu::ShowMenu(pMergeDoc->GetUnpacker(), filteredFilenames, FileTransform::UnpackerEventNames,
					PluginMenu::AddSelectMenu, ID_UNPACKERS_FIRST, pt.x, pt.y, this);
			else if (subidx == 1)
				PluginMenu::ShowMenu(pMergeDoc->GetPrediffer(), filteredFilenames, FileTransform::PredifferEventNames,
					PluginMenu::FlattenMenu | PluginMenu::AddSelectMenu, ID_PREDIFFERS_FIRST, pt.x, pt.y, this);
			else if (subidx == 2)
				PluginMenu::ShowMenu(pMergeDoc->GetAligner(), filteredFilenames, FileTransform::AlignerEventNames,
					PluginMenu::FlattenMenu | PluginMenu::AddSelectMenu, ID_ALIGNERS_FIRST, pt.x, pt.y, this);
		}
	}
	else if (index == 2)
	{
		OnMergingMode();
	}
}

/**
 * @brief Move to next file
 */
void CMainFrame::OnNextFile()
{
	if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		if (IDirDoc* pDirDoc = pMergeDoc->GetDirDoc())
			pDirDoc->MoveToNextFile(pMergeDoc);
}

/**
 * @brief Called when Move to next file is updated
 */
void CMainFrame::OnUpdateNextFile(CCmdUI* pCmdUI)
{
	bool enabled = false;
	if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		if (IDirDoc* pDirDoc = pMergeDoc->GetDirDoc())
			enabled = !pDirDoc->IsLastFile();
	pCmdUI->Enable(enabled);
}

/**
 * @brief Move to previous file
 */
void CMainFrame::OnPrevFile()
{
	if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		if (IDirDoc* pDirDoc = pMergeDoc->GetDirDoc())
			pDirDoc->MoveToPrevFile(pMergeDoc);
}

/**
 * @brief Called when Move to previous file is updated
 */
void CMainFrame::OnUpdatePrevFile(CCmdUI* pCmdUI)
{
	bool enabled = false;
	if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		if (IDirDoc* pDirDoc = pMergeDoc->GetDirDoc())
			enabled = !pDirDoc->IsFirstFile();
	pCmdUI->Enable(enabled);
}

/**
 * @brief Move to first file
 */
void CMainFrame::OnFirstFile()
{
	if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		if (IDirDoc* pDirDoc = pMergeDoc->GetDirDoc())
			pDirDoc->MoveToFirstFile(pMergeDoc);
}

/**
 * @brief Called when Move to first file is updated
 */
void CMainFrame::OnUpdateFirstFile(CCmdUI* pCmdUI)
{
	bool enabled = false;
	if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		if (IDirDoc* pDirDoc = pMergeDoc->GetDirDoc())
			enabled = !pDirDoc->IsFirstFile();
	pCmdUI->Enable(enabled);
}

/**
 * @brief Move to last file
 */
void CMainFrame::OnLastFile()
{
	if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		if (IDirDoc* pDirDoc = pMergeDoc->GetDirDoc())
			pDirDoc->MoveToLastFile(pMergeDoc);
}

/**
 * @brief Called when Move to last file item is updated
 */
void CMainFrame::OnUpdateLastFile(CCmdUI* pCmdUI)
{
	bool enabled = false;
	if (IMergeDoc* pMergeDoc = GetActiveIMergeDoc())
		if (IDirDoc* pDirDoc = pMergeDoc->GetDirDoc())
			enabled = !pDirDoc->IsLastFile();
	pCmdUI->Enable(enabled);
}

void CMainFrame::ReloadMenu()
{
	// set the menu of the main frame window
	UINT idMenu = IDR_MAINFRAME;
	CMergeApp *pApp = dynamic_cast<CMergeApp *> (AfxGetApp());
	CMainFrame * pMainFrame = dynamic_cast<CMainFrame *> ((CFrameWnd*)pApp->m_pMainWnd);
	HMENU hNewDefaultMenu = pMainFrame->NewDefaultMenu(idMenu);
	HMENU hNewMergeMenu = pMainFrame->NewMergeViewMenu();
	HMENU hNewMergeResult2WayMenu = pMainFrame->NewMergeViewResultView2WayMenu();
	HMENU hNewMergeResult3WayMenu = pMainFrame->NewMergeViewResultView3WayMenu();
	HMENU hNewImgMergeMenu = pMainFrame->NewImgMergeViewMenu();
	HMENU hNewWebPageDiffMenu = pMainFrame->NewWebPageDiffViewMenu();
	HMENU hNewDirMenu = pMainFrame->NewDirViewMenu();
	if (hNewDefaultMenu != nullptr && hNewMergeMenu != nullptr && hNewMergeResult2WayMenu != nullptr &&
		hNewMergeResult3WayMenu != nullptr && hNewDirMenu != nullptr)
	{
		// Note : for Windows98 compatibility, use FromHandle and not Attach/Detach
		CMenu * pNewDefaultMenu = CMenu::FromHandle(hNewDefaultMenu);
		CMenu * pNewMergeMenu = CMenu::FromHandle(hNewMergeMenu);
		CMenu * pNewMergeResult2WayMenu = CMenu::FromHandle(hNewMergeResult2WayMenu);
		CMenu * pNewMergeResult3WayMenu = CMenu::FromHandle(hNewMergeResult3WayMenu);
		CMenu * pNewImgMergeMenu = CMenu::FromHandle(hNewImgMergeMenu);
		CMenu * pNewWebPageDiffMenu = CMenu::FromHandle(hNewWebPageDiffMenu);
		CMenu * pNewDirMenu = CMenu::FromHandle(hNewDirMenu);

		CWnd *pFrame = CWnd::FromHandle(::GetWindow(pMainFrame->m_hWndMDIClient, GW_CHILD));
		while (pFrame != nullptr)
		{
			if (pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)))
			{
				CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(static_cast<CFrameWnd*>(pFrame)->GetActiveDocument());
				HMENU hMenu = hNewMergeMenu;
				if (pDoc != nullptr && pDoc->GetMergeResultBuildState())
					hMenu = pDoc->GetFileCount() == 2 ? hNewMergeResult2WayMenu : hNewMergeResult3WayMenu;
				static_cast<CMergeEditFrame *>(pFrame)->SetSharedMenu(hMenu);
			}
			if (pFrame->IsKindOf(RUNTIME_CLASS(CHexMergeFrame)))
				static_cast<CHexMergeFrame *>(pFrame)->SetSharedMenu(hNewMergeMenu);
			if (pFrame->IsKindOf(RUNTIME_CLASS(CImgMergeFrame)))
				static_cast<CImgMergeFrame *>(pFrame)->SetSharedMenu(hNewImgMergeMenu);
			if (pFrame->IsKindOf(RUNTIME_CLASS(CWebPageDiffFrame)))
				static_cast<CWebPageDiffFrame *>(pFrame)->SetSharedMenu(hNewWebPageDiffMenu);
			else if (pFrame->IsKindOf(RUNTIME_CLASS(COpenFrame)))
				static_cast<COpenFrame *>(pFrame)->SetSharedMenu(hNewDefaultMenu);
			else if (pFrame->IsKindOf(RUNTIME_CLASS(CDirFrame)))
				static_cast<CDirFrame *>(pFrame)->SetSharedMenu(hNewDirMenu);
			pFrame = pFrame->GetNextWindow();
		}

		CFrameWnd *pActiveFrame = pMainFrame->GetActiveFrame();
		if (pActiveFrame != nullptr)
		{
			if (pActiveFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)))
			{
				CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pActiveFrame->GetActiveDocument());
				CMenu *pMenu = pNewMergeMenu;
				if (pDoc != nullptr && pDoc->GetMergeResultBuildState())
					pMenu = pDoc->GetFileCount() == 2 ? pNewMergeResult2WayMenu : pNewMergeResult3WayMenu;
				pMainFrame->MDISetMenu(pMenu, nullptr);
			}
			else if (pActiveFrame->IsKindOf(RUNTIME_CLASS(CHexMergeFrame)))
				pMainFrame->MDISetMenu(pNewMergeMenu, nullptr);
			else if (pActiveFrame->IsKindOf(RUNTIME_CLASS(CImgMergeFrame)))
				pMainFrame->MDISetMenu(pNewImgMergeMenu, nullptr);
			else if (pActiveFrame->IsKindOf(RUNTIME_CLASS(CWebPageDiffFrame)))
				pMainFrame->MDISetMenu(pNewWebPageDiffMenu, nullptr);
			else if (pActiveFrame->IsKindOf(RUNTIME_CLASS(CDirFrame)))
				pMainFrame->MDISetMenu(pNewDirMenu, nullptr);
			else
				pMainFrame->MDISetMenu(pNewDefaultMenu, nullptr);
		}
		else
			pMainFrame->MDISetMenu(pNewDefaultMenu, nullptr);

		// Don't delete the old menu
		// There is a bug in BCMenu or in Windows98 : the new menu does not
		// appear correctly if we destroy the old one
		//			if (pOldDefaultMenu != nullptr)
		//				pOldDefaultMenu->DestroyMenu();
		//			if (pOldMergeMenu != nullptr)
		//				pOldMergeMenu->DestroyMenu();
		//			if (pOldDirMenu = nullptr)
		//				pOldDirMenu->DestroyMenu();

		// m_hMenuDefault is used to redraw the main menu when we close a child frame
		// if this child frame had a different menu
		pMainFrame->m_hMenuDefault = hNewDefaultMenu;
		pApp->GetOpenTemplate()->m_hMenuShared = hNewDefaultMenu;
		pApp->GetDiffTemplate()->m_hMenuShared = hNewMergeMenu;
		pApp->GetDirTemplate()->m_hMenuShared = hNewDirMenu;

		// force redrawing the menu bar
		pMainFrame->DrawMenuBar();
	}
}

/**
 * @brief Update only the shared menu for a text comparison frame.
 */
void CMainFrame::UpdateMergeViewMenu(CMergeEditFrame* pFrame)
{
	if (pFrame == nullptr)
		return;

	CMergeApp* pApp = dynamic_cast<CMergeApp*>(AfxGetApp());
	CMainFrame* pMainFrame = pApp != nullptr ? dynamic_cast<CMainFrame*>(pApp->m_pMainWnd) : nullptr;
	if (pMainFrame == nullptr)
		return;

	CMergeDoc* pDoc = pFrame->GetMergeDoc();
	int view = MENU_MERGEVIEW;
	if (pDoc != nullptr && pDoc->GetMergeResultBuildState())
		view = pDoc->GetFileCount() == 2 ? MENU_MERGEVIEW_RESULTVIEW_2WAY : MENU_MERGEVIEW_RESULTVIEW_3WAY;

	HMENU& hCachedMenu = view == MENU_MERGEVIEW_RESULTVIEW_2WAY ? pMainFrame->m_hMenuMergeViewResult2Way :
		view == MENU_MERGEVIEW_RESULTVIEW_3WAY ? pMainFrame->m_hMenuMergeViewResult3Way : pMainFrame->m_hMenuMergeView;
	if (hCachedMenu == nullptr)
	{
		switch (view)
		{
		case MENU_MERGEVIEW_RESULTVIEW_2WAY:
			pMainFrame->NewMergeViewResultView2WayMenu();
			break;
		case MENU_MERGEVIEW_RESULTVIEW_3WAY:
			pMainFrame->NewMergeViewResultView3WayMenu();
			break;
		default:
			pMainFrame->NewMergeViewMenu();
			break;
		}
	}
	const HMENU hMenu = hCachedMenu;
	if (hMenu == nullptr)
		return;

	pFrame->SetSharedMenu(hMenu);
	if (pMainFrame->GetActiveFrame() == pFrame)
	{
		pMainFrame->MDISetMenu(CMenu::FromHandle(hMenu), nullptr);
		pMainFrame->DrawMenuBar();
	}
}

IMergeDoc* CMainFrame::GetActiveIMergeDoc()
{
	CFrameWnd* pFrame = GetActiveFrame();
	if (!pFrame)
		return nullptr;
	IMergeDoc* pMergeDoc = dynamic_cast<IMergeDoc*>(pFrame->GetActiveDocument());
	if (!pMergeDoc)
		pMergeDoc = dynamic_cast<IMergeDoc *>(pFrame);
	return pMergeDoc;
}

void CMainFrame::WatchDocuments(IMergeDoc* pMergeDoc)
{
	const int reloadType = GetOptionsMgr()->GetInt(OPT_AUTO_RELOAD_MODIFIED_FILES);
	const int nFiles = pMergeDoc->GetFileCount();
	for (int pane = 0; pane < nFiles; ++pane)
	{
		const String path = pMergeDoc->GetPath(pane);
		if (!path.empty())
		{
			if (reloadType == AUTO_RELOAD_MODIFIED_FILES_IMMEDIATELY)
			{
				m_pDirWatcher->Add(reinterpret_cast<uintptr_t>(pMergeDoc) + pane,
					false,
					pMergeDoc->GetPath(pane),
					[this, pMergeDoc](const String& path, DirWatcher::ACTION action)
					{
						PostMessage(WM_USER + 1);
					});
			}
			else
			{
				m_pDirWatcher->Remove(reinterpret_cast<uintptr_t>(pMergeDoc) + pane);
			}
		}
	}
}

void CMainFrame::UnwatchDocuments(IMergeDoc* pMergeDoc)
{
	const int nFiles = pMergeDoc->GetFileCount();
	for (int pane = 0; pane < nFiles; ++pane)
		m_pDirWatcher->Remove(reinterpret_cast<uintptr_t>(pMergeDoc) + pane);
}

void CMainFrame::WaitAndDoMessageLoop(bool& completed, int ms)
{
	long lIdleCount = 0;
	while (!completed)
	{
		MSG msg;
		while (::PeekMessage(&msg, nullptr, NULL, NULL, PM_NOREMOVE))
		{
			if (!AfxGetApp()->PumpMessage())
				break;
		}
		if (!theApp.OnIdle(lIdleCount++))
			lIdleCount = 0;
		Sleep(ms);
	}
}

void CMainFrame::OutputLog(Logger::LogLevel level, const std::chrono::system_clock::time_point& tp, const String& msg, bool show)
{
	LogMessage* p = new LogMessage(level, tp, msg);

	EnterCriticalSection(&m_cs);

	m_logBuffer.emplace_back(p, show);
	if (m_logBuffer.size() == 1)
	{
		if (!SetTimer(IDT_FLUSHLOG, 100, nullptr))
		{
			m_logBuffer.pop_back();
			delete p;
		}
	}

	LeaveCriticalSection(&m_cs);
}

void CMainFrame::UpdateDocTitle()
{
	CDocManager* pDocManager = AfxGetApp()->m_pDocManager;
	POSITION posTemplate = pDocManager->GetFirstDocTemplatePosition();
	ASSERT(posTemplate != nullptr);

	while (posTemplate != nullptr)
	{
		CDocTemplate* pTemplate = pDocManager->GetNextDocTemplate(posTemplate);

		ASSERT(pTemplate != nullptr);

		for (auto pDoc : GetDocList(static_cast<CMultiDocTemplate *>(pTemplate)))
		{
			static_cast<CDocument *>(const_cast<void *>(pDoc))->SetTitle(nullptr);
			((CFrameWnd*)AfxGetApp()->m_pMainWnd)->OnUpdateFrameTitle(TRUE);
		}
	}
}

void CMainFrame::OnAccelQuit()
{
	// TODO: Add your command handler code here

	SendMessage(WM_CLOSE);
}

void CMainFrame::UpdateSystemMenu()
{
	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu == nullptr)
		return;
	bool bFound = false;
	const int cnt = pSysMenu->GetMenuItemCount();
	for (int i = 0; i < cnt; ++i)
		if (pSysMenu->GetMenuItemID(i) == ID_VIEW_MENU_BAR)
			bFound = true;
	if (!bFound)
	{
		pSysMenu->AppendMenu(MF_SEPARATOR);
		pSysMenu->AppendMenu(MF_STRING, ID_VIEW_MENU_BAR, _("Men&u Bar").c_str());
	}
	const bool bChecked = GetOptionsMgr()->GetBool(OPT_SHOW_MENUBAR);
	pSysMenu->CheckMenuItem(ID_VIEW_MENU_BAR, MF_BYCOMMAND | (bChecked ? MF_CHECKED : MF_UNCHECKED));
}

void CMainFrame::ShowOutputPane(bool bShow)
{
	if (m_wndOutputBar.m_hWnd == nullptr)
	{
		EnableDocking(CBRS_ALIGN_TOP | CBRS_ALIGN_BOTTOM | CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT);

		FrameWndHelper::RemoveBarBorder(this);

		String sCaption = I18n::LoadString(IDS_OUTPUTBAR_CAPTION);
		if (!m_wndOutputBar.Create(this, sCaption.c_str(), WS_CHILD | WS_VISIBLE, ID_VIEW_OUTPUT_BAR))
		{
			TRACE0("Failed to create tab bar\n");
			return;
		}

		if (!m_pOutputDoc)
			m_pOutputDoc = static_cast<COutputDoc*>(theApp.GetOutputTemplate()->CreateNewDocument());

		COutputView* pOutputView = new COutputView;
		const DWORD dwStyle = AFX_WS_DEFAULT_VIEW & ~WS_BORDER;
		pOutputView->Create(nullptr, nullptr, dwStyle, CRect(0, 0, 100, 40), &m_wndOutputBar, 200, nullptr);
		m_pOutputDoc->AddView(pOutputView);
		pOutputView->SendMessage(WM_INITIALUPDATE);

		CEPoint pt{ 0, pOutputView->GetLineCount() - 1 };
		pOutputView->SetCursorPos(pt);

		m_wndOutputBar.SetBarStyle(m_wndOutputBar.GetBarStyle() | CBRS_SIZE_DYNAMIC | CBRS_ALIGN_BOTTOM);
		m_wndOutputBar.EnableDocking(CBRS_ALIGN_TOP | CBRS_ALIGN_BOTTOM | CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT);
		CRect rc{ 0, 0, 0, 0 };
		DockControlBar(&m_wndOutputBar);

		CDockState pDockState;
		pDockState.LoadState(_T("Settings-MainFrame"));
		if (FrameWndHelper::EnsureValidDockState(this, pDockState)) // checks for valid so won't ASSERT
			SetDockState(pDockState);
		// for the dimensions of the diff and location pane, use the CSizingControlBar loader
		m_wndOutputBar.LoadState(_T("Settings-MainFrame"));
	}

	__super::ShowControlBar(&m_wndOutputBar, bShow, 0);
}
/**
 * @brief Save coordinates of the frame, splitters, and bars
 *
 * @note Do not save the maximized/restored state here. We are interested
 * in the state of the active frame, and maybe this frame is not active
 */
void CMainFrame::SavePosition()
{
	if (m_wndOutputBar.m_hWnd != nullptr)
	{
		if (!m_wndOutputBar.IsVisible())
			GetOptionsMgr()->SaveOption(OPT_SHOW_OUTPUTBAR, false);
		// save the bars layout
		// save docking positions and sizes
		CDockState m_pDockState;
		GetDockState(m_pDockState);
		m_pDockState.SaveState(_T("Settings-MainFrame"));
		// for the dimensions of the output pane, use the CSizingControlBar save
		m_wndOutputBar.SaveState(_T("Settings-MainFrame"));
	}	
}

void CMainFrame::OnSysCommand(UINT nID, LPARAM lParam)
{
	if (nID == ID_VIEW_MENU_BAR)
	{
		OnViewMenuBar();
		return;
	}
	__super::OnSysCommand(nID, lParam);
}

/**
 * @brief Called when the system settings change.
 */
void CMainFrame::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
	if (WinMergeDarkMode::IsImmersiveColorSet(lpszSection))
	{
		const DarkMode::DarkModeType dmTypeNew =
			WinMergeDarkMode::GetDarkModeType(GetOptionsMgr()->GetInt(OPT_COLOR_MODE));
		const DarkMode::DarkModeType dmTypeOld =
			WinMergeDarkMode::GetDarkModeType(GetOptionsMgr()->GetInt(OPT_COLOR_MODE_EFFECTIVE));
		if (dmTypeNew != dmTypeOld)
		{
			const String path = ColorSchemes::GetColorSchemePath(dmTypeNew == DarkMode::DarkModeType::dark ?
				GetOptionsMgr()->GetString(OPT_COLOR_SCHEME_DARK) : GetOptionsMgr()->GetString(OPT_COLOR_SCHEME));
			SysColorHook::Unhook(AfxGetInstanceHandle());
			GetOptionsMgr()->ImportOptions(path);
			GetOptionsMgr()->SaveOption(OPT_COLOR_MODE_EFFECTIVE, dmTypeNew == DarkMode::DarkModeType::dark ? 1 : 0);

			Options::SyntaxColors::Load(GetOptionsMgr(), theApp.GetMainSyntaxColors());

			DarkMode::setDarkModeConfigEx(static_cast<UINT>(dmTypeNew));
			DarkMode::setDefaultColors(true);
			DarkMode::setDarkTitleBarEx(m_hWnd, true);
			CMergeApp::ReloadCustomSysColors();

			// Update all dirdoc settings
			for (auto pMergeDoc : GetAllMergeDocs())
				pMergeDoc->RefreshOptions();
			for (auto pDirDoc : GetAllDirDocs())
				pDirDoc->RefreshOptions();
			for (auto pHexMergeDoc : GetAllHexMergeDocs())
				pHexMergeDoc->RefreshOptions();
			for (auto pImgMergeFrame : GetAllImgMergeFrames())
				pImgMergeFrame->RefreshOptions();
			for (auto pWebPageDiffFrame : GetAllWebPageDiffFrames())
				pWebPageDiffFrame->RefreshOptions();
			for (auto pOpenDoc : GetAllOpenDocs())
				pOpenDoc->RefreshOptions();

			AfxGetMainWnd()->SendMessage(WM_SYSCOLORCHANGE);
			RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE | RDW_ALLCHILDREN);
		}
	}
	__super::OnSettingChange(uFlags, lpszSection);
}
