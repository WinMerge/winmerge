/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    Copyright (C) 1997-2000  Thingamahoochie Software
//    Author: Dean Grimm
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  Merge.cpp
 *
 * @brief Defines the class behaviors for the application.
 *
 */

#include "stdafx.h"
#include "Merge.h"
#include "Constants.h"
#include "UnicodeString.h"
#include "unicoder.h"
#include "Environment.h"
#include "OptionsMgr.h"
#include "OptionsInit.h"
#include "RegOptionsMgr.h"
#include "IniOptionsMgr.h"
#include "OpenDoc.h"
#include "OpenFrm.h"
#include "OpenView.h"
#include "HexMergeDoc.h"
#include "HexMergeFrm.h"
#include "HexMergeView.h"
#include "AboutDlg.h"
#include "PreferencesDlg.h"
#include "SelectPluginDlg.h"
#include "MainFrm.h"
#include "MergeEditFrm.h"
#include "DirFrame.h"
#include "MergeDoc.h"
#include "DirDoc.h"
#include "OutputDoc.h"
#include "DirView.h"
#include "OutputView.h"
#include "PropBackups.h"
#include "FileOrFolderSelect.h"
#include "FileFilterHelper.h"
#include "LineFiltersList.h"
#include "SubstitutionFiltersList.h"
#include "SyntaxColors.h"
#include "CCrystalTextMarkers.h"
#include "OptionsSyntaxColors.h"
#include "Plugins.h"
#include "ProjectFile.h"
#include "MergeEditSplitterView.h"
#include "LanguageSelect.h"
#include "OptionsDef.h"
#include "MergeCmdLineInfo.h"
#include "ConflictFileParser.h"
#include "JumpList.h"
#include "stringdiffs.h"
#include "TFile.h"
#include "paths.h"
#include "Shell.h"
#include "CompareStats.h"
#include "TestMain.h"
#include "charsets.h" // For shutdown cleanup
#include "OptionsProject.h"
#include "OptionsFont.h"
#include "MergeAppCOMClass.h"
#include "RegKey.h"
#include "Win_VersionHelper.h"
#include "BCMenu.h"
#include "MouseHook.h"
#include "SysColorHook.h"
#include "Logger.h"
#include "ColorSchemes.h"
#include "CrashLogger.h"
#include "FileSaveHelper.h"
#include "CrystalLineSyntaxParser.h"
#include "TreeSitterParser.h"
#include "SyntaxParserRegistry.h"
#include "7zCommon.h"
#include "PluginMenu.h"
#include <../src/mfc/afximpl.h>
#include <Poco/Channel.h>
#include <Poco/AsyncChannel.h>
#include <Poco/Message.h>
#include <Poco/SimpleFileChannel.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// CMergeApp

BEGIN_MESSAGE_MAP(CMergeApp, CWinApp)
	//{{AFX_MSG_MAP(CMergeApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ON_COMMAND(ID_HELP, OnHelp)
	ON_COMMAND_EX_RANGE(ID_FILE_PROJECT_MRU_FIRST, ID_FILE_PROJECT_MRU_LAST, OnOpenRecentFile)
	ON_UPDATE_COMMAND_UI(ID_FILE_PROJECT_MRU_FIRST, CWinApp::OnUpdateRecentFileMenu)
	ON_COMMAND(ID_FILE_PRINT_SETUP, CWinApp::OnFilePrintSetup)
	//}}AFX_MSG_MAP
	// Standard file based document commands
	//ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
	//ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
	// Standard print setup command
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CMergeApp construction

CMergeApp::CMergeApp() :
  m_bNeedIdleTimer(false)
, m_pOpenTemplate(nullptr)
, m_pDiffTemplate(nullptr)
, m_pHexMergeTemplate(nullptr)
, m_pDirTemplate(nullptr)
, m_pOutputTemplate(nullptr)
, m_mainThreadScripts(nullptr)
, m_nLastCompareResult(-1)
, m_bNonInteractive(false)
, m_pOptions(nullptr)
, m_pGlobalFileFilter(nullptr)
, m_nActiveOperations(0)
, m_pLangDlg(new CLanguageSelect())
, m_bEscShutdown(false)
, m_bExitIfNoDiff(MergeCmdLineInfo::ExitNoDiff::Disabled)
, m_pLineFilters(new LineFiltersList())
, m_pSubstitutionFiltersList(new SubstitutionFiltersList())
, m_pSyntaxColors(new SyntaxColors())
, m_pMarkers(new CCrystalTextMarkers())
, m_bMergingMode(false)
, m_bEnableExitCode(false)
, m_lfDiff{}
, m_lfDir{}
{
	// add construction code here,
	// Place all significant initialization in InitInstance
}

/**
 * @brief Chose which options manager should be initialized.
 * @return IniOptionsMgr if initial config file exists,
 *   CRegOptionsMgr otherwise.
 */
static COptionsMgr *CreateOptionManager(const MergeCmdLineInfo& cmdInfo)
{
	String iniFilePath = cmdInfo.m_sIniFilepath;
	if (!iniFilePath.empty())
	{
		iniFilePath = paths::GetLongPath(iniFilePath);
		if (paths::CreateIfNeeded(paths::GetParentPath(iniFilePath)))
			return new CIniOptionsMgr(iniFilePath);
	}
	iniFilePath = paths::ConcatPath(env::GetProgPath(), _T("winmerge.ini"));
	if (paths::DoesPathExist(iniFilePath) == paths::IS_EXISTING_FILE)
		return new CIniOptionsMgr(iniFilePath);
	return new CRegOptionsMgr(_T("Thingamahoochie\\WinMerge\\"));
}

static void ConfigureLogger(const MergeCmdLineInfo& cmdInfo, int logging)
{
	if (cmdInfo.m_nLogLevel.has_value())
		logging = *cmdInfo.m_nLogLevel;
	else if (logging == 0 && !cmdInfo.m_sLogFile.empty())
		logging = 1;
	if (logging <= 0)
		return;

	const String logPath = cmdInfo.m_sLogFile.empty()
		? paths::ConcatPath(env::GetTemporaryPath(), _T("WinMerge.log"))
		: cmdInfo.m_sLogFile;
	Poco::Channel::Ptr fileChannel = new Poco::AsyncChannel(
		new Poco::SimpleFileChannel(ucr::toUTF8(logPath)));
	static const Poco::Message::Priority priorities[] = { Poco::Message::PRIO_ERROR, Poco::Message::PRIO_WARNING, Poco::Message::PRIO_INFORMATION };
	Logger::Get().AddOutputFunction([fileChannel, logging](Logger::LogLevel level, const std::chrono::system_clock::time_point& tp, const String& msg)
		mutable {
			const auto maxLogLevel = static_cast<Logger::LogLevel>(3 - logging);
			if (level <= maxLogLevel)
				fileChannel->log(Poco::Message("", ucr::toUTF8(LogMessage(level, tp, msg).format(_T("%Y-%m-%dT%H:%M:%S"), true)), priorities[static_cast<int>(level)]));
		});
}

HANDLE CMergeApp::CreateMutexHandle() const
{
	// Create exclusion mutex name
	tchar_t szDesktopName[MAX_PATH] = _T("Win9xDesktop");
	DWORD dwLengthNeeded;
	GetUserObjectInformation(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME,
		szDesktopName, sizeof(szDesktopName), &dwLengthNeeded);
	// Combine window class name and desktop name to form a unique mutex name.
	// As the window class name is decorated to distinguish between ANSI and
	// UNICODE build, so will be the mutex name.
	String sMutexName = strutils::format(_T("%s-%s"), GetWindowClassName(), szDesktopName);
	return CreateMutex(nullptr, FALSE, sMutexName.c_str());
}

static HWND ActivatePreviousInstanceAndSendCommandline(tchar_t* cmdLine)
{
	HWND hWnd = FindWindow(theApp.GetWindowClassName(), nullptr);
	if (hWnd == nullptr)
		return nullptr;
	if (IsIconic(hWnd))
		ShowWindow(hWnd, SW_RESTORE);
	SetForegroundWindow(GetLastActivePopup(hWnd));
	tchar_t szCurrentDirectory[MAX_PATH]{};
	GetCurrentDirectory(sizeof(szCurrentDirectory) / sizeof(szCurrentDirectory[0]), szCurrentDirectory);
	String cmdLineCurDir = cmdLine + String(1, '\0') + szCurrentDirectory;
	COPYDATASTRUCT data = { 0, static_cast<DWORD>(cmdLineCurDir.length() + 1) * sizeof(tchar_t), (void*)cmdLineCurDir.c_str()};
	if (!SendMessage(hWnd, WM_COPYDATA, NULL, (LPARAM)&data))
		return nullptr;
	return hWnd;
}

static void WaitForExitPreviousInstance(HWND hWnd)
{
	DWORD dwProcessId = 0;
	GetWindowThreadProcessId(hWnd, &dwProcessId);
	HANDLE hProcess = OpenProcess(SYNCHRONIZE, FALSE, dwProcessId);
	if (hProcess)
		WaitForSingleObject(hProcess, INFINITE);
}

static int ConvertLastCompareResultToExitCode(int nLastCompareResult)
{
	if (nLastCompareResult == 0)
		return 0;
	else if (nLastCompareResult > 0)
		return 1;
	return 2;
}

const tchar_t* CMergeApp::GetWindowClassName() const
{
	if (!m_sWindowClassName.empty())
		return m_sWindowClassName.c_str();
	static const tchar_t szClassName[] = _T("WinMergeWindowClassW");
	if (!m_sGroupName.empty())
	{
		// Create class name with group: "WinMergeWindowClassW-groupname"
		m_sWindowClassName = String(szClassName) + _T("-") + m_sGroupName;
	}
	else
	{
		// Use default class name
		m_sWindowClassName = szClassName;
	}
	return m_sWindowClassName.c_str();
}

std::vector<JumpList::Item> CMergeApp::CreateUserTasks(MergeCmdLineInfo::usertasksflags_t flags)
{
	std::vector<JumpList::Item> items;
	if (flags & MergeCmdLineInfo::NEW_TEXT_COMPARE)
		items.emplace_back(_(""), _T("/new /t text"), _("New Text Compare"), _T(""), _T(""), 0);
	if (flags & MergeCmdLineInfo::NEW_TABLE_COMPARE)
		items.emplace_back(_(""), _T("/new /t table"), _("New Table Compare"), _T(""), _T(""), 0);
	if (flags & MergeCmdLineInfo::NEW_BINARY_COMPARE)
		items.emplace_back(_(""), _T("/new /t binary"), _("New Binary Compare"), _T(""), _T(""), 0);
	if (flags & MergeCmdLineInfo::NEW_IMAGE_COMPARE)
		items.emplace_back(_(""), _T("/new /t image"), _("New Image Compare"), _T(""), _T(""), 0);
	if (flags & MergeCmdLineInfo::NEW_WEBPAGE_COMPARE)
		items.emplace_back(_(""), _T("/new /t webpage"), _("New Webpage Compare"), _T(""), _T(""), 0);
	if (flags & MergeCmdLineInfo::NEW_FOLDER_COMPARE)
		items.emplace_back(_(""), _T("/new /t folder"), _("New Folder Compare"), _T(""), _T(""), 0);
	if (flags & MergeCmdLineInfo::CLIPBOARD_COMPARE)
		items.emplace_back(_(""), _T("/clipboard-compare"), _("Clipboard Compare"), _T(""), _T(""), 0);
	if (flags & MergeCmdLineInfo::SHOW_OPTIONS_DIALOG)
		items.emplace_back(_(""), _T("/show-dialog options"), _("Options"), _T(""), _T(""), 0);
	return items;
}

CMergeApp::~CMergeApp()
{
}
/////////////////////////////////////////////////////////////////////////////
// The one and only CMergeApp object

CMergeApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CMergeApp initialization

/**
 * @brief Initialize WinMerge application instance.
 * @return TRUE if application initialization succeeds (and we'll run it),
 *   FALSE if something failed and we exit the instance.
 * @todo We could handle these failure situations more gratefully, i.e. show
 *  at least some error message to the user..
 */
BOOL CMergeApp::InitInstance()
{
	// Prevents DLL hijacking
#ifdef _WIN64
	::SetSearchPathMode(BASE_SEARCH_PATH_ENABLE_SAFE_SEARCHMODE | BASE_SEARCH_PATH_PERMANENT);
	::SetDllDirectory(_T(""));
#else
	HMODULE hLibrary = GetModuleHandle(_T("kernel32.dll"));
	BOOL (WINAPI *pfnSetSearchPathMode)(DWORD) = (BOOL (WINAPI *)(DWORD))GetProcAddress(hLibrary, "SetSearchPathMode");
	if (pfnSetSearchPathMode != nullptr)
		pfnSetSearchPathMode(0x00000001L /*BASE_SEARCH_PATH_ENABLE_SAFE_SEARCHMODE*/ | 0x00008000L /*BASE_SEARCH_PATH_PERMANENT*/);
	BOOL (WINAPI *pfnSetDllDirectoryA)(LPCSTR) = (BOOL (WINAPI *)(LPCSTR))GetProcAddress(hLibrary, "SetDllDirectoryA");
	if (pfnSetDllDirectoryA != nullptr)
		pfnSetDllDirectoryA("");
#endif

	JumpList::SetCurrentProcessExplicitAppUserModelID(L"Thingamahoochie.WinMerge");

	InitCommonControls();    // initialize common control library
	CWinApp::InitInstance(); // call parent class method

	m_imageForInitializingGdiplus.Load((IStream*)nullptr); // initialize GDI+

	// Runtime switch so programmer may set this in interactive debugger
	int dbgmem = 0;
	if (dbgmem)
	{
		// get current setting
		int tmpFlag = _CrtSetDbgFlag( _CRTDBG_REPORT_FLAG );
		// Keep freed memory blocks in the heap's linked list and mark them as freed
		tmpFlag |= _CRTDBG_DELAY_FREE_MEM_DF;
		// Call _CrtCheckMemory at every allocation and deallocation request.
		// WARNING: This slows down WinMerge *A LOT*
		tmpFlag |= _CRTDBG_CHECK_ALWAYS_DF;
		// Set the new state for the flag
		_CrtSetDbgFlag( tmpFlag );
	}

	// CCrystalEdit Drag and Drop functionality needs AfxOleInit.
	if(!AfxOleInit())
	{
		TRACE(_T("AfxOleInitFailed. OLE functionality disabled"));
	}

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

	// Revoke the standard OLE Message Filter to avoid drawing frame while loading files.
	COleMessageFilter* pOldFilter = AfxOleGetMessageFilter();
	pOldFilter->Revoke();

	// Load registry keys from WinMerge.reg if existing WinMerge.reg
	env::LoadRegistryFromFile(paths::ConcatPath(env::GetProgPath(), _T("WinMerge.reg")));

	// Parse command-line arguments.
#ifdef TEST_WINMERGE
	MergeCmdLineInfo cmdInfo(_T(""));
#else
	MergeCmdLineInfo cmdInfo(GetCommandLine());
#endif
	m_pOptions.reset(CreateOptionManager(cmdInfo));
	if (cmdInfo.m_bNoPrefs)
		m_pOptions->SetSerializing(false); // Turn off serializing to registry.

	if (dynamic_cast<CRegOptionsMgr*>(m_pOptions.get()) != nullptr)
		Options::CopyHKLMValues();

	Options::Init(m_pOptions.get()); // Implementation in OptionsInit.cpp
	ApplyCommandLineConfigOptions(cmdInfo);
	if (cmdInfo.m_sErrorMessages.size() > 0)
	{
		for (auto& msg : cmdInfo.m_sErrorMessages)
			OutputConsole(msg);
	}

	// Store group name for later use by CMainFrame
	if (!cmdInfo.m_sGroupName.empty())
		SetGroupName(cmdInfo.m_sGroupName);

	// Initialize temp folder
	SetupTempPath();
	ConfigureLogger(cmdInfo, GetOptionsMgr()->GetInt(OPT_LOGGING));

	// If paths were given to commandline we consider this being an invoke from
	// commandline (from other application, shellextension etc).
	bool bCommandLineInvoke = cmdInfo.m_Files.GetSize() > 0;

	// WinMerge registry settings are stored under HKEY_CURRENT_USER/Software/Thingamahoochie
	// This is the name of the company of the original author (Dean Grimm)
	SetRegistryKey(_T("Thingamahoochie"));

	int nSingleInstance = cmdInfo.m_nSingleInstance.has_value() ?
		*cmdInfo.m_nSingleInstance : GetOptionsMgr()->GetInt(OPT_SINGLE_INSTANCE);

	HANDLE hMutex = CreateMutexHandle();
	if (hMutex != nullptr)
		WaitForSingleObject(hMutex, INFINITE);
	if (nSingleInstance != 0 && GetLastError() == ERROR_ALREADY_EXISTS)
	{
		// Activate previous instance and send commandline to it
		HWND hWnd = ActivatePreviousInstanceAndSendCommandline(GetCommandLine());
		if (hWnd != nullptr)
		{
			ReleaseMutex(hMutex);
			CloseHandle(hMutex);
			if (nSingleInstance != 1)
				WaitForExitPreviousInstance(hWnd);
			return FALSE;
		}
	}

	LoadStdProfileSettings(GetOptionsMgr()->GetInt(OPT_MRU_MAX));  // Load standard INI file options (including MRU)

	// Initialize i18n (multiple language) support
	m_pLangDlg->InitializeLanguage((WORD)GetOptionsMgr()->GetInt(OPT_SELECTED_LANGUAGE));

	if (m_pSyntaxColors != nullptr)
		Options::SyntaxColors::Init(GetOptionsMgr(), m_pSyntaxColors.get());

#if !defined(_M_ARM)
	if (IsWin10_OrGreater())
	{
		DarkMode::LoadDarkModeDll();

		const DarkMode::DarkModeType dmTypeOld =
			WinMergeDarkMode::GetDarkModeType(GetOptionsMgr()->GetInt(OPT_COLOR_MODE_EFFECTIVE));
		const DarkMode::DarkModeType dmType =
			WinMergeDarkMode::GetDarkModeType(GetOptionsMgr()->GetInt(OPT_COLOR_MODE));
		if (dmTypeOld != dmType)
		{
			const String path = ColorSchemes::GetColorSchemePath( 
				GetOptionsMgr()->GetString(dmType == DarkMode::DarkModeType::dark ? OPT_COLOR_SCHEME_DARK : OPT_COLOR_SCHEME));
			if (GetOptionsMgr()->ImportOptions(path) == COption::OPT_OK && m_pSyntaxColors != nullptr)
				Options::SyntaxColors::Load(GetOptionsMgr(), m_pSyntaxColors.get());
			GetOptionsMgr()->SaveOption(OPT_COLOR_MODE_EFFECTIVE, dmType == DarkMode::DarkModeType::dark ? 1 : 0);
		}
		DarkMode::initDarkMode();
		DarkMode::setDarkModeConfigEx(static_cast<unsigned>(dmType));
		DarkMode::setDefaultColors(true);
	}
#endif

	SysColorHook::Init();
	charsets_init();
	UpdateCodepageModule();

	// Install crash logger
#ifndef _M_ARM
	if (IsWin10_OrGreater())
		CrashLogger::Install();
#else
// NOTE:
// CrashLogger is disabled on ARM32.
// Stack walking via DbgHelp/StackWalk64 is unreliable on ARM32
// and may cause additional failures during exception handling.
#endif

	FileTransform::AutoUnpacking = GetOptionsMgr()->GetBool(OPT_PLUGINS_UNPACKER_MODE);
	FileTransform::AutoPrediffing = GetOptionsMgr()->GetBool(OPT_PLUGINS_PREDIFFER_MODE);
	FileTransform::AutoAligning = GetOptionsMgr()->GetBool(OPT_PLUGINS_ALIGNER_MODE);

	NONCLIENTMETRICS ncm = { sizeof NONCLIENTMETRICS };
	if (SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof NONCLIENTMETRICS, &ncm, 0))
	{
		const int lfHeight = -MulDiv(9, CClientDC(CWnd::GetDesktopWindow()).GetDeviceCaps(LOGPIXELSY), 72);
		if (abs(ncm.lfMenuFont.lfHeight) > abs(lfHeight))
			ncm.lfMenuFont.lfHeight = lfHeight;
		if (wcscmp(ncm.lfMenuFont.lfFaceName, L"Meiryo") == 0 || wcscmp(ncm.lfMenuFont.lfFaceName, L"\U000030e1\U000030a4\U000030ea\U000030aa"/* "Meiryo" in Japanese */) == 0)
			wcscpy_s(ncm.lfMenuFont.lfFaceName, L"Meiryo UI");
		m_fontGUI.CreateFontIndirect(&ncm.lfMenuFont);
	}

	if (m_pMarkers != nullptr)
		m_pMarkers->LoadFromRegistry();

	CCrystalTextView::SetRenderingModeDefault(static_cast<CCrystalTextView::RENDERING_MODE>(GetOptionsMgr()->GetInt(OPT_RENDERING_MODE)));

	InitSyntaxParserFactories();

	if (m_pLineFilters != nullptr)
		m_pLineFilters->Initialize(GetOptionsMgr());

	if (m_pSubstitutionFiltersList != nullptr)
		m_pSubstitutionFiltersList->Initialize(GetOptionsMgr());

	ReloadCustomSysColors();

	strdiff::Init(); // String diff init
	strdiff::SetBreakChars(GetOptionsMgr()->GetString(OPT_BREAK_SEPARATORS).c_str());

	if (IsWin10_OrGreater())
		BCMenu::DisableOwnerDraw();

	m_bMergingMode = GetOptionsMgr()->GetBool(OPT_MERGE_MODE);

	m_mainThreadScripts = new CAssureScriptsForThread(new MergeAppCOMClass());

	if (cmdInfo.m_nDialogType != MergeCmdLineInfo::NO_DIALOG)
	{
		ShowDialog(cmdInfo.m_nDialogType);
		return FALSE;
	}
	if (cmdInfo.m_bShowCompareAsMenu)
	{
		cmdInfo.m_bShowCompareAsMenu = false;
		if (!ShowCompareAsMenu(cmdInfo))
			return FALSE;
	}

	if (GetOptionsMgr()->GetBool(OPT_MOUSE_HOOK_ENABLED))
		CMouseHook::SetMouseHook();

	m_lfDiff = Options::Font::Load(GetOptionsMgr(), OPT_FONT_FILECMP);
	m_lfDir = Options::Font::Load(GetOptionsMgr(), OPT_FONT_DIRCMP);

	// create main MDI Frame window
	CMainFrame* pMainFrame = new CMainFrame;
	if (!pMainFrame->LoadFrame(IDR_MAINFRAME))
	{
		if (hMutex != nullptr)
		{
			ReleaseMutex(hMutex);
			CloseHandle(hMutex);
		}
		return FALSE;
	}
	m_pMainWnd = pMainFrame;

	// Init menus -- hMenuDefault is for MainFrame
	pMainFrame->m_hMenuDefault = pMainFrame->NewDefaultMenu();

	// Set the menu
	// Note : for Windows98 compatibility, use FromHandle and not Attach/Detach
	CMenu * pNewMenu = CMenu::FromHandle(pMainFrame->m_hMenuDefault);
	pMainFrame->MDISetMenu(pNewMenu, nullptr);

	// The main window has been initialized, so activate it.
	pMainFrame->ActivateFrame(cmdInfo.m_nCmdShow);

	// Since this function actually opens paths for compare it must be
	// called after initializing CMainFrame!
	bool bContinue = true;
	if (!ParseArgsAndDoOpen(cmdInfo, pMainFrame) && bCommandLineInvoke)
		bContinue = false;

	if (hMutex != nullptr)
		ReleaseMutex(hMutex);

	// If user wants to cancel the compare, close WinMerge
	if (!bContinue)
	{
		pMainFrame->PostMessage(WM_CLOSE, 0, 0);
	}

#ifdef TEST_WINMERGE
	WinMergeTest::TestAll();
#endif

	return bContinue;
}

void CMergeApp::InitSyntaxParserFactories()
{
	using namespace LangServices;

	auto& registry = SyntaxParserRegistry::GetInstance();

	auto& crystal = CrystalLineSyntaxParserFactory::GetInstance();
	auto& treeSitter = TreeSitterSyntaxParserFactory::GetInstance();

	const std::array<ISyntaxParserFactory*, 2> allFactories{ &crystal, &treeSitter };
	for (auto* factory : allFactories)
		registry.UnregisterFactory(factory);

	static const std::array<std::vector<ISyntaxParserFactory*>, 4> modes{
		std::vector<ISyntaxParserFactory*>{ &crystal },                 // Built-in only
		std::vector<ISyntaxParserFactory*>{ &crystal,& treeSitter },    // Built-in first
		std::vector<ISyntaxParserFactory*>{ &treeSitter,& crystal },    // Tree-sitter first
		std::vector<ISyntaxParserFactory*>{ &treeSitter }               // Tree-sitter only
	};

	int mode = GetOptionsMgr()->GetInt(OPT_SYNTAX_HIGHLIGHT_MODE);
	if (mode < 0 || mode >= static_cast<int>(modes.size()))
		mode = 3;

	for (auto* factory : modes[mode])
		registry.RegisterFactory(factory);
}

void CMergeApp::OutputConsole(const String& message)
{
	if (AttachConsole(ATTACH_PARENT_PROCESS))
	{
		DWORD dwWritten;
		String line = _T("WinMerge: ") + message + _T("\n");
		WriteConsole(GetStdHandle(STD_OUTPUT_HANDLE), line.c_str(), static_cast<DWORD>(line.length()), &dwWritten, nullptr);
		FreeConsole();
	}
}

CMultiDocTemplate* CMergeApp::GetOpenTemplate()
{
	// Open view
	if (!m_pOpenTemplate)
	{
		m_pOpenTemplate = new CMultiDocTemplate(
			IDR_MAINFRAME,
			RUNTIME_CLASS(COpenDoc),
			RUNTIME_CLASS(COpenFrame), // custom MDI child frame
			RUNTIME_CLASS(COpenView));
		AddDocTemplate(m_pOpenTemplate);
	}
	return m_pOpenTemplate;
}

CMultiDocTemplate* CMergeApp::GetDiffTemplate()
{
	// Merge Edit view
	if (!m_pDiffTemplate)
	{
		m_pDiffTemplate = new CMultiDocTemplate(
			IDR_MERGEDOCTYPE,
			RUNTIME_CLASS(CMergeDoc),
			RUNTIME_CLASS(CMergeEditFrame), // custom MDI child frame
			RUNTIME_CLASS(CMergeEditSplitterView));
		AddDocTemplate(m_pDiffTemplate);
	}
	return m_pDiffTemplate;
}

CMultiDocTemplate* CMergeApp::GetHexMergeTemplate()
{
	if (!m_pHexMergeTemplate)
	{
		// Hex Merge view
		m_pHexMergeTemplate = new CMultiDocTemplate(
			IDR_MERGEDOCTYPE,
			RUNTIME_CLASS(CHexMergeDoc),
			RUNTIME_CLASS(CHexMergeFrame), // custom MDI child frame
			RUNTIME_CLASS(CHexMergeView));
		AddDocTemplate(m_pHexMergeTemplate);
	}
	return m_pHexMergeTemplate;
}

CMultiDocTemplate* CMergeApp::GetDirTemplate()
{
	if (!m_pDirTemplate)
	{
		// Directory view
		m_pDirTemplate = new CMultiDocTemplate(
			IDR_DIRDOCTYPE,
			RUNTIME_CLASS(CDirDoc),
			RUNTIME_CLASS(CDirFrame), // custom MDI child frame
			RUNTIME_CLASS(CDirView));
		AddDocTemplate(m_pDirTemplate);
	}
	return m_pDirTemplate;
}

CMultiDocTemplate* CMergeApp::GetOutputTemplate()
{
	if (!m_pOutputTemplate)
	{
		// Output view
		m_pOutputTemplate = new CMultiDocTemplate(
			IDR_DIRDOCTYPE,
			RUNTIME_CLASS(COutputDoc),
			nullptr,
			RUNTIME_CLASS(COutputView));
		AddDocTemplate(m_pOutputTemplate);
	}
	return m_pOutputTemplate;
}

static void OpenContributersFile(int&)
{
	CMergeApp::OpenFileToExternalEditor(paths::ConcatPath(env::GetProgPath(), ContributorsPath));
}

static void OpenUrl(int&)
{
	shell::Open(WinMergeURL);
}

// App command to run the dialog
void CMergeApp::OnAppAbout()
{
	CAboutDlg aboutDlg;
	aboutDlg.m_onclick_contributers += Poco::delegate(OpenContributersFile);
	aboutDlg.m_onclick_url += Poco::delegate(OpenUrl);
	aboutDlg.DoModal();
	aboutDlg.m_onclick_contributers.clear();
	aboutDlg.m_onclick_url.clear();
}

/////////////////////////////////////////////////////////////////////////////
// CMergeApp commands

/**
 * @brief Called when application is about to exit.
 * This functions is called when application is exiting, so this is
 * good place to do cleanups.
 * @return Application's exit value (returned from WinMain()).
 */
int CMergeApp::ExitInstance()
{
	// Disable crash logging before shutdown (to avoid logging shutdown crashes)
#ifndef _M_ARM
	CrashLogger::Disable();
#endif

	CMouseHook::UnhookMouseHook();

	charsets_cleanup();

	//  Save registry keys if existing WinMerge.reg
	env::SaveRegistryToFile(paths::ConcatPath(env::GetProgPath(), _T("WinMerge.reg")), RegDir);

	// Remove tempfolder
	const String temp = env::GetTemporaryPath();
	ClearTempfolder(temp);

	// Cleanup left over tempfiles from previous instances.
	// Normally this should not need to do anything - but if for some reason
	// WinMerge did not delete temp files this makes sure they are removed.
	CleanupWMtemp();

	strdiff::Close();
	delete m_mainThreadScripts;
	CWinApp::ExitInstance();
	
	const int exitstatus = m_bEnableExitCode ? ConvertLastCompareResultToExitCode(m_nLastCompareResult) : 0;
	if (!WaitZombieThreads())
		TerminateProcess(GetCurrentProcess(), exitstatus);
	return exitstatus;
}

static String makeLogString(const tchar_t* lpszPrompt, int result)
{
	const std::vector<String> Answers = {
		_T(""),
		_("OK"),
		_("Cancel"),
		_("Abort"),
		_("Retry"),
		_("Ignore"),
		_("Yes"),
		_("No"),
		_("Close"),
		_("Help"),
		_("Try Again"),
		_("Continue"),
	};
	String ans = (result < 0 || result >= static_cast<int>(Answers.size())) ? _T("Unknown") : Answers[result];
	String msg = String(lpszPrompt) + _T(": ") + ans;
	return msg;
}

int CMergeApp::DoMessageBox(const tchar_t* lpszPrompt, UINT nType, UINT nIDPrompt, const tchar_t* lpszRegistryKey)
{
	// This is a convenient point for breakpointing !!!

	// Create a handle to store the parent window of the message box.
	CWnd* pParentWnd = CWnd::GetActiveWindow();

	// Check whether an active window was retrieved successfully.
	if (pParentWnd == nullptr)
	{
		// Try to retrieve a handle to the last active popup.
		CWnd * mainwnd = GetMainWnd();
		if (mainwnd != nullptr)
			pParentWnd = mainwnd->GetLastActivePopup();
	}

	// Use our own message box implementation, which adds the
	// do not show again checkbox, and implements it on subsequent calls
	// (if caller set the style)

	if (m_bNonInteractive)
	{
		String msg = lpszPrompt;
		if ((nType & 0xf) != 0)
			msg += _T(": Cancel");
		OutputConsole(msg);
		return IDCANCEL;
	}

	// Create the message box dialog.
	CMessageBoxDialog dlgMessage(pParentWnd, lpszPrompt, _T(""), nType | MB_RIGHT_ALIGN,
		nIDPrompt, lpszRegistryKey);

	if (m_pMainWnd->IsIconic())
		m_pMainWnd->ShowWindow(SW_RESTORE);

	// Display the message box dialog and return the result.
	int result = static_cast<int>(dlgMessage.DoModal());
	String const msg = makeLogString(lpszPrompt, result);
	if ((nType & MB_ICONMASK) == MB_ICONERROR || (nType & MB_ICONMASK) == MB_ICONWARNING)
		RootLogger::Warn(msg);
	else
		RootLogger::Info(msg);
	return result;
}

int CMergeApp::DoMessageBox(const tchar_t* lpszPrompt, UINT nType, UINT nIDPrompt)
{
	return DoMessageBox(lpszPrompt, nType, nIDPrompt, nullptr);
}

bool CMergeApp::IsReallyIdle() const
{
	if (!m_pDirTemplate)
		return true;
	bool idle = true;
	POSITION pos = m_pDirTemplate->GetFirstDocPosition();
	while (pos != nullptr)
	{
		CDirDoc *pDirDoc = static_cast<CDirDoc *>(m_pDirTemplate->GetNextDoc(pos));
		if (const CompareStats *pCompareStats = pDirDoc->GetCompareStats())
		{
			if (!pCompareStats->IsCompareDone() || pDirDoc->GetGeneratingReport())
				idle = false;
		}
	}
    return idle;
}

BOOL CMergeApp::OnIdle(LONG lCount)
{
	if (CWinApp::OnIdle(lCount))
		return TRUE;

	// Check for previous crash (only once, on first idle)
	static bool s_bCrashChecked = false;
	if (!s_bCrashChecked && CrashLogger::HasPreviousCrash())
	{
		s_bCrashChecked = true;
		CrashLogger::CheckAndReportPreviousCrash();
	}

	// If anyone has requested notification when next idle occurs, send it
	if (m_bNeedIdleTimer)
	{
		m_bNeedIdleTimer = false;
		m_pMainWnd->SendMessageToDescendants(WM_TIMER, IDLE_TIMER, lCount, TRUE, FALSE);
	}

	if (m_bNonInteractive && IsReallyIdle())
		m_pMainWnd->PostMessage(WM_CLOSE, 0, 0);

	if (typeid(*GetOptionsMgr()) == typeid(CRegOptionsMgr))
	{
		static_cast<CRegOptionsMgr*>(GetOptionsMgr())->CloseKeys();
	}

	static int count = 0;
	if (++count > 1)
	{
		count = 0;
		while (!m_idleFuncs.empty())
		{
			m_idleFuncs.front()();
			m_idleFuncs.pop_front();
		}
	}

	return FALSE;
}

/**
 * @brief Load any known file filters.
 *
 * This function loads filter files from paths we know contain them.
 * @note User's filter location may not be set yet.
 */
void CMergeApp::InitializeFileFilters()
{
	assert(m_pGlobalFileFilter != nullptr);
	m_pGlobalFileFilter->SetUserFilterPath(GetOptionsMgr()->GetString(OPT_FILTER_USERPATH));
	m_pGlobalFileFilter->LoadAllFileFilters();
}

void CMergeApp::ApplyCommandLineConfigOptions(MergeCmdLineInfo& cmdInfo)
{
	if (cmdInfo.m_bNoPrefs)
		m_pOptions->SetSerializing(false); // Turn off serializing to registry.

	for (const auto& it : cmdInfo.m_Options)
	{
		if (m_pOptions->Set(it.first, it.second) == COption::OPT_NOTFOUND)
		{
			String longname = m_pOptions->ExpandShortName(it.first);
			if (!longname.empty())
			{
				m_pOptions->Set(longname, it.second);
			}
			else
			{
				cmdInfo.m_sErrorMessages.push_back(strutils::format_string1(_T("Invalid key '%1' specified in /config option"), it.first));
			}
		}
	}
}

bool CMergeApp::ShowCompareAsMenu(MergeCmdLineInfo& cmdInfo)
{
	CMenu menu;
	VERIFY(menu.LoadMenu(IDR_POPUP_COMPARE));
	I18n::TranslateMenu(menu.m_hMenu);
	CMenu* pPopup = menu.GetSubMenu(0);
	if (!pPopup)
		return false;
	String filteredFilenames = strutils::join(cmdInfo.m_Files.begin(), cmdInfo.m_Files.end(), _T("|"));
	PluginMenu::AppendPluginMenus(pPopup, nullptr, filteredFilenames, FileTransform::UnpackerEventNames,
		PluginMenu::AddAllMenu|PluginMenu::AddSelectMenu, ID_UNPACKERS_FIRST);

	CPoint point;
	GetCursorPos(&point);

	CWnd wnd;
	RECT rc{point.x, point.y, point.x, point.y};
	wnd.CreateEx(0, _T("static"), _T(""), WS_POPUP, rc, nullptr, 0);
	wnd.ShowWindow(SW_SHOW);

	int nID = pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_NONOTIFY  | TPM_RETURNCMD, point.x, point.y, &wnd);
	switch (nID)
	{
	case ID_MERGE_COMPARE_TEXT:
		cmdInfo.m_nWindowType = MergeCmdLineInfo::TEXT;
		break;
	case ID_MERGE_COMPARE_TABLE:
		cmdInfo.m_nWindowType = MergeCmdLineInfo::TABLE;
		break;
	case ID_MERGE_COMPARE_HEX:
		cmdInfo.m_nWindowType = MergeCmdLineInfo::BINARY;
		break;
	case ID_MERGE_COMPARE_IMAGE:
		cmdInfo.m_nWindowType = MergeCmdLineInfo::IMAGE;
		break;
	case ID_MERGE_COMPARE_WEBPAGE:
		cmdInfo.m_nWindowType = MergeCmdLineInfo::WEBPAGE;
		break;
	default:
		if (nID == ID_OPEN_WITH_UNPACKER)
		{
			CSelectPluginDlg dlg(cmdInfo.m_sUnpacker, cmdInfo.m_Files.GetSize() > 0 ? cmdInfo.m_Files[0] : _T(""),
				CSelectPluginDlg::PluginType::Unpacker, false, AfxGetMainWnd());
			if (dlg.DoModal() == IDOK)
				cmdInfo.m_sUnpacker = dlg.GetPluginPipeline();
		}
		else if(nID >= ID_UNPACKERS_FIRST && nID <= ID_UNPACKERS_LAST)
		{
			cmdInfo.m_sUnpacker = PluginMenu::GetPluginPipelineByMenuId(nullptr, nID, FileTransform::UnpackerEventNames, ID_UNPACKERS_FIRST);
		}
		else
		{
			return false;
		}
		break;
	}
	return true;
}

void CMergeApp::ShowDialog(MergeCmdLineInfo::DialogType type)
{
	switch (type)
	{
	case MergeCmdLineInfo::OPTIONS_DIALOG:
	{
		CPreferencesDlg dlg(GetOptionsMgr(), GetMainSyntaxColors());
		dlg.DoModal();
		break;
	}
	case MergeCmdLineInfo::ABOUT_DIALOG:
	{
		OnAppAbout();
		break;
	}
	default:
		break;
	}
}

/**
 * @brief Adjust file and folder paths for comparison.
 */
static PathContext AdjustFileFolderPaths(const PathContext& paths)
{
	PathContext pathsAdjusted = paths;
	if (paths.GetSize() < 2)
		return pathsAdjusted;
	paths::PATH_EXISTENCE p1 = paths::DoesPathExist(paths[0]);
	paths::PATH_EXISTENCE p2 = paths::DoesPathExist(paths[1]);
	if ((p1 == paths::IS_EXISTING_FILE) && (p2 == paths::IS_EXISTING_DIR) && !IsArchiveFile(paths[0]))
	{
		pathsAdjusted[1] = paths::ConcatPath(paths[1], paths::FindFileName(paths[0]));
		if (paths.GetSize() > 2)
		{
			paths::PATH_EXISTENCE p3 = paths::DoesPathExist(paths[2]);
			if (p3 == paths::IS_EXISTING_DIR)
				pathsAdjusted[2] = paths::ConcatPath(paths[2], paths::FindFileName(paths[0]));
		}
	}
	return pathsAdjusted;
}

/** @brief Read command line arguments and open files for comparison.
 *
 * The name of the function is a legacy code from the time that this function
 * actually parsed the command line. Today the parsing is done using the
 * MergeCmdLineInfo class.
 * @param [in] cmdInfo Commandline parameters info.
 * @param [in] pMainFrame Pointer to application main frame.
 * @return `true` if we opened the compare, `false` if the compare was canceled.
 */
bool CMergeApp::ParseArgsAndDoOpen(MergeCmdLineInfo& cmdInfo, CMainFrame* pMainFrame)
{
	bool bCompared = false;
	String strDesc[3];
	unsigned nID = cmdInfo.m_nWindowType == MergeCmdLineInfo::AUTOMATIC ?
		0 : static_cast<unsigned>(cmdInfo.m_nWindowType) + ID_MERGE_COMPARE_TEXT - 1;

	m_bNonInteractive = cmdInfo.m_bNonInteractive;
	m_bEnableExitCode = cmdInfo.m_bEnableExitCode;

	if (cmdInfo.m_nDialogType != MergeCmdLineInfo::NO_DIALOG)
	{
		ShowDialog(cmdInfo.m_nDialogType);
		return false;
	}

	if (cmdInfo.m_bShowCompareAsMenu)
	{
		cmdInfo.m_bShowCompareAsMenu = false;
		if (!ShowCompareAsMenu(cmdInfo))
			return false;
	}

	if (cmdInfo.m_dwUserTasksFlags.has_value())
	{
		JumpList::AddUserTasks(CreateUserTasks(*cmdInfo.m_dwUserTasksFlags));
		CRegKeyEx reg;
		if (ERROR_SUCCESS == reg.Open(HKEY_CURRENT_USER, RegDir))
			reg.WriteDword(_T("UserTasksFlags"), *cmdInfo.m_dwUserTasksFlags);
	}

	// Set the global file filter.
	if (!cmdInfo.m_sFileFilter.empty())
	{
		GetGlobalFileFilter()->SetMaskOrExpression(cmdInfo.m_sFileFilter);
	}

	// Set codepage.
	if (cmdInfo.m_nCodepage)
	{
		UpdateDefaultCodepage(2,cmdInfo.m_nCodepage);
	}

	// Set compare method
	if (cmdInfo.m_nCompMethod.has_value())
		GetOptionsMgr()->Set(OPT_CMP_METHOD, *cmdInfo.m_nCompMethod);

	// Unless the user has requested to see WinMerge's usage open files for
	// comparison.
	if (cmdInfo.m_bShowUsage)
	{
		ShowHelp(CommandLineHelpLocation);
	}
	else
	{
		// Set the required information we need from the command line:
		std::unique_ptr<PackingInfo> infoUnpacker;
		std::unique_ptr<PrediffingInfo> infoPrediffer;
		std::unique_ptr<AligningInfo> infoAligner;
		if (!cmdInfo.m_sUnpacker.empty())
			infoUnpacker.reset(new PackingInfo(cmdInfo.m_sUnpacker));
		if (!cmdInfo.m_sPrediffer.empty())
			infoPrediffer.reset(new PrediffingInfo(cmdInfo.m_sPrediffer));
		if (!cmdInfo.m_sAligner.empty())
			infoAligner.reset(new AligningInfo(cmdInfo.m_sAligner));

		m_bExitIfNoDiff = cmdInfo.m_bExitIfNoDiff;
		m_bEscShutdown = cmdInfo.m_bEscShutdown;

		strDesc[0] = cmdInfo.m_sLeftDesc;
		if (cmdInfo.m_Files.GetSize() < 3)
		{
			strDesc[1] = cmdInfo.m_sRightDesc;
		}
		else
		{
			strDesc[1] = cmdInfo.m_sMiddleDesc;
			strDesc[2] = cmdInfo.m_sRightDesc;
		}

		std::unique_ptr<CMainFrame::OpenParams> pOpenParams(new CMainFrame::OpenAutoParams());
		pOpenParams->m_sDisplayFilter = cmdInfo.m_sDisplayFilter;
		if (auto* pOpenTextFileParams = dynamic_cast<CMainFrame::OpenTextFileParams*>(pOpenParams.get()))
		{
			pOpenTextFileParams->m_line = cmdInfo.m_nLineIndex;
			pOpenTextFileParams->m_char = cmdInfo.m_nCharIndex;
			pOpenTextFileParams->m_fileExt = cmdInfo.m_sFileExt;
			pOpenTextFileParams->m_strSaveAsPath = cmdInfo.m_sOutputpath;
		}
		if (auto* pOpenTableFileParams = dynamic_cast<CMainFrame::OpenTableFileParams*>(pOpenParams.get()))
		{
			pOpenTableFileParams->m_tableDelimiter = cmdInfo.m_cTableDelimiter;
			pOpenTableFileParams->m_tableQuote = cmdInfo.m_cTableQuote;
			pOpenTableFileParams->m_tableAllowNewlinesInQuotes = cmdInfo.m_bTableAllowNewlinesInQuotes;
		}
		if (auto* pOpenBinaryFileParams = dynamic_cast<CMainFrame::OpenBinaryFileParams*>(pOpenParams.get()))
		{
			pOpenBinaryFileParams->m_strSaveAsPath = cmdInfo.m_sOutputpath;
		}
		if (auto* pOpenImageFileParams = dynamic_cast<CMainFrame::OpenImageFileParams*>(pOpenParams.get()))
		{
			pOpenImageFileParams->m_strSaveAsPath = cmdInfo.m_sOutputpath;
		}
		if (auto* pOpenFolderFileParams = dynamic_cast<CMainFrame::OpenFolderParams*>(pOpenParams.get()))
		{
			pOpenFolderFileParams->m_bRecurse = cmdInfo.m_bRecurse;
		}
		if (cmdInfo.m_Files.GetSize() > 2)
		{
			PathContext paths = AdjustFileFolderPaths(cmdInfo.m_Files);
			fileopenflags_t dwFlags[3] = {cmdInfo.m_dwLeftFlags, cmdInfo.m_dwMiddleFlags, cmdInfo.m_dwRightFlags};
			bCompared = pMainFrame->DoFileOrFolderOpen(&paths,
				dwFlags, strDesc, cmdInfo.m_sReportFile, nullptr,
				infoUnpacker.get(), infoPrediffer.get(), infoAligner.get(), nID, pOpenParams.get());
		}
		else if (cmdInfo.m_Files.GetSize() > 1)
		{
			PathContext paths = AdjustFileFolderPaths(cmdInfo.m_Files);
			fileopenflags_t dwFlags[3] = {cmdInfo.m_dwLeftFlags, cmdInfo.m_dwRightFlags, FFILEOPEN_NONE};
			bCompared = pMainFrame->DoFileOrFolderOpen(&paths,
				dwFlags, strDesc, cmdInfo.m_sReportFile, nullptr,
				infoUnpacker.get(), infoPrediffer.get(), infoAligner.get(), nID, pOpenParams.get());
		}
		else if (cmdInfo.m_Files.GetSize() == 1)
		{
			String sFilepath = cmdInfo.m_Files[0];
			if (cmdInfo.m_bSelfCompare)
			{
				strDesc[0] = cmdInfo.m_sLeftDesc;
				strDesc[1] = cmdInfo.m_sRightDesc;
				bCompared = pMainFrame->DoSelfCompare(nID, sFilepath, strDesc,
					infoUnpacker.get(), infoPrediffer.get(), infoAligner.get(), pOpenParams.get());
			}
			else if (IsProjectFile(sFilepath))
			{
				bCompared = LoadAndOpenProjectFile(sFilepath);
			}
			else if (ConflictFileParser::IsConflictFile(sFilepath))
			{
				//For a conflict file, load the descriptions in their respective positions:  (they will be reordered as needed)
				strDesc[0] = cmdInfo.m_sLeftDesc;
				strDesc[1] = cmdInfo.m_sMiddleDesc;
				strDesc[2] = cmdInfo.m_sRightDesc;
				bCompared = pMainFrame->DoOpenConflict(sFilepath, strDesc);
			}
			else
			{
				fileopenflags_t dwFlags[3] = {cmdInfo.m_dwLeftFlags, cmdInfo.m_dwRightFlags, FFILEOPEN_NONE};
				bCompared = pMainFrame->DoFileOrFolderOpen(&cmdInfo.m_Files,
					dwFlags, strDesc, cmdInfo.m_sReportFile, nullptr,
					infoUnpacker.get(), infoPrediffer.get(), infoAligner.get(), nID, pOpenParams.get());
			}
		}
		else if (cmdInfo.m_Files.GetSize() == 0) // if there are no input args, we can check the display file dialog flag
		{
			if (cmdInfo.m_bNewCompare)
			{
				fileopenflags_t dwFlags[3] = {cmdInfo.m_dwLeftFlags, cmdInfo.m_dwRightFlags, FFILEOPEN_NONE};
				bCompared = pMainFrame->DoFileNew(nID, 2, dwFlags, strDesc, infoPrediffer.get(), infoAligner.get(), pOpenParams.get());
			}
			else if (cmdInfo.m_bClipboardCompare)
			{
				fileopenflags_t dwFlags[3] = {cmdInfo.m_dwLeftFlags, cmdInfo.m_dwRightFlags, FFILEOPEN_NONE};
				bCompared = pMainFrame->DoOpenClipboard(nID, 2, dwFlags, strDesc, infoUnpacker.get(), infoPrediffer.get(), infoAligner.get(), pOpenParams.get());
			}
			else
			{
				bool showFiles = m_pOptions->GetBool(OPT_SHOW_SELECT_FILES_AT_STARTUP);
				if (showFiles)
					pMainFrame->DoFileOrFolderOpen();
			}
		}
	}
	return bCompared;
}

void CMergeApp::UpdateDefaultCodepage(int cpDefaultMode, int cpCustomCodepage)
{
	int wLangId;

	switch (cpDefaultMode)
	{
		case 0:
			ucr::setDefaultCodepage(GetACP());
			break;
		case 1:
			tchar_t buff[32];
			wLangId = I18n::GetLangId();
			if (GetLocaleInfo(wLangId, LOCALE_IDEFAULTANSICODEPAGE, buff, sizeof(buff)/sizeof(buff[0])))
				ucr::setDefaultCodepage(tc::ttol(buff));
			else
				ucr::setDefaultCodepage(GetACP());
			break;
		case 2:
			ucr::setDefaultCodepage(cpCustomCodepage);
			break;
		default:
			// no other valid option
			assert (false);
			ucr::setDefaultCodepage(GetACP());
	}
}

/**
 * @brief Send current option settings into codepage module
 */
void CMergeApp::UpdateCodepageModule()
{
	// Get current codepage settings from the options module
	// and push them into the codepage module
	UpdateDefaultCodepage(GetOptionsMgr()->GetInt(OPT_CP_DEFAULT_MODE), GetOptionsMgr()->GetInt(OPT_CP_DEFAULT_CUSTOM));
}

/** @brief Open help from mainframe when user presses F1*/
void CMergeApp::OnHelp()
{
	ShowHelp();
}

/**
 * @brief Open given file to external editor specified in options.
 * @param [in] file Full path to file to open.
 *
 * Opens file to defined (in Options/system), Notepad by default,
 * external editor. Path is decorated with quotation marks if needed
 * (contains spaces). Also '$file' in editor path is replaced by
 * filename to open.
 * @param [in] file Full path to file to open.
 * @param [in] nLineNumber Line number to go to.
 */
void CMergeApp::OpenFileToExternalEditor(const String& file, int nLineNumber/* = 1*/)
{
	String sCmd = env::ExpandEnvironmentVariables(GetOptionsMgr()->GetString(OPT_EXT_EDITOR_CMD));
	String sFile(file);
	strutils::replace(sCmd, _T("$linenum"), strutils::to_str(nLineNumber));

	size_t nIndex = sCmd.find(_T("$file"));
	if (nIndex != String::npos)
	{
		sFile.insert(0, _T("\""));
		strutils::replace(sCmd, _T("$file"), sFile);
		nIndex = sCmd.find(' ', nIndex + sFile.length());
		if (nIndex != String::npos)
			sCmd.insert(nIndex, _T("\""));
		else
			sCmd += '"';
	}
	else
	{
		sCmd += _T(" \"");
		sCmd += sFile;
		sCmd += _T("\"");
	}

	bool retVal = false;
	STARTUPINFO stInfo = { sizeof STARTUPINFO };
	PROCESS_INFORMATION processInfo;

	retVal = !!CreateProcess(nullptr, (tchar_t*)sCmd.c_str(),
		nullptr, nullptr, FALSE, CREATE_DEFAULT_ERROR_MODE, nullptr, nullptr,
		&stInfo, &processInfo);

	if (!retVal)
	{
		// Error invoking external editor
		String msg = strutils::format_string1(_("Failed to execute external editor: %1"), sCmd);
		AfxMessageBox(msg.c_str(), MB_ICONSTOP);
	}
	else
	{
		CloseHandle(processInfo.hThread);
		CloseHandle(processInfo.hProcess);
	}
}

/** @brief Returns pointer to global file filter */
FileFilterHelper* CMergeApp::GetGlobalFileFilter()
{
	if (!m_pGlobalFileFilter)
	{
		m_pGlobalFileFilter.reset(new FileFilterHelper());

		InitializeFileFilters();

		// Read last used filter from registry
		m_pGlobalFileFilter->SetMaskOrExpression(m_pOptions->GetString(OPT_FILEFILTER_CURRENT));
	}

	return m_pGlobalFileFilter.get();
}

/**
 * @brief Show Help - this is for opening help from outside mainframe.
 * @param [in] helpLocation Location inside help, if `nullptr` main help is opened.
 */
void CMergeApp::ShowHelp(const tchar_t* helpLocation /*= nullptr*/)
{
	String sPath = paths::ConcatPath(env::GetProgPath(), strutils::format(DocsPath, I18n::GetLangName()));
	if (paths::DoesPathExist(sPath) != paths::IS_EXISTING_FILE)
		sPath = paths::ConcatPath(env::GetProgPath(), strutils::format(DocsPath, _T("")));
	if (helpLocation == nullptr)
	{
		if (paths::DoesPathExist(sPath) == paths::IS_EXISTING_FILE)
			::HtmlHelp(nullptr, sPath.c_str(), HH_DISPLAY_TOC, NULL);
		else
			shell::Open(DocsURL);
	}
	else
	{
		if (paths::DoesPathExist(sPath) == paths::IS_EXISTING_FILE)
		{
			sPath += helpLocation;
			::HtmlHelp(nullptr, sPath.c_str(), HH_DISPLAY_TOPIC, NULL);
		}
	}
}

/**
 * @brief Creates backup before file is saved or copied over.
 * This function handles formatting correct path and filename for
 * backup file. Formatting is done based on several options available
 * for users in Options/Backups dialog. After path is formatted, file
 * is simply just copied. Not much error checking, just if copying
 * succeeded or failed.
 * @param [in] bFolder Are we creating backup in folder compare?
 * @param [in] pszPath Full path to file to backup.
 * @param [in] comparedPaths Files being compared. The backup never overwrites them.
 * @return `true` if backup succeeds, or isn't just done.
 */
bool CMergeApp::CreateBackup(bool bFolder, const String& pszPath, const PathContext& comparedPaths)
{
	// Prepare backup options from registry settings
	FileSaveHelper::BackupOptions options;
	options.enableBackup = bFolder ?
		GetOptionsMgr()->GetBool(OPT_BACKUP_FOLDERCMP) :
		GetOptionsMgr()->GetBool(OPT_BACKUP_FILECMP);
	options.location = GetOptionsMgr()->GetInt(OPT_BACKUP_LOCATION);
	options.globalFolder = GetOptionsMgr()->GetString(OPT_BACKUP_GLOBALFOLDER);
	options.addBakExtension = GetOptionsMgr()->GetBool(OPT_BACKUP_ADD_BAK);
	options.addTimestamp = GetOptionsMgr()->GetBool(OPT_BACKUP_ADD_TIME);
	options.comparedPaths = comparedPaths;

	// Perform the backup
	FileSaveHelper::BackupResult result = FileSaveHelper::CreateBackup(pszPath, options);

	// If backup failed, prompt user
	if (!result.success && result.attempted)
	{
		String msg = strutils::format_string1(
			_("Unable to backup original file:\n%1\n\nContinue anyway?"),
			result.sourcePath + (result.backupPath.empty() ? _T("") : (_T("\n(\u2192 ") + result.backupPath + _T(")"))));
		if (AfxMessageBox(msg.c_str(), MB_YESNO | MB_ICONWARNING | MB_DONT_ASK_AGAIN, IDS_BACKUP_FAILED_PROMPT) != IDYES)
			return false;
	}

	return true;
}

/**
 * @brief Checks if path (file/folder) is read-only and asks overwriting it.
 *
 * @param strSavePath [in,out] Path where to save (file or folder)
 * @param bMultiFile [in] Single file or multiple files/folder
 * @param bApplyToAll [in,out] Apply last user selection for all items?
 * @return Users selection:
 * - IDOK: Item was not readonly, no actions
 * - IDYES/IDYESTOALL: Overwrite readonly item
 * - IDNO: User selected new filename (single file) or user wants to skip
 * - IDCANCEL: Cancel operation
 * @sa CMainFrame::SyncFileToVCS()
 * @sa CMergeDoc::DoSave()
 */
int CMergeApp::HandleReadonlySave(String& strSavePath, bool bMultiFile,
		bool &bApplyToAll)
{
	CFileStatus status;
	int nRetVal = IDOK;
	String s;

	if (strSavePath.empty())
		return nRetVal;

	// Check if file is readonly using FileSaveHelper
	FileSaveHelper::ReadOnlyCheckResult roCheck = FileSaveHelper::CheckReadOnly(strSavePath);

	if (roCheck.exists && roCheck.isReadOnly)
	{
		UINT userChoice = 0;

		// Don't ask again if its already asked
		if (bApplyToAll)
		{
			userChoice = IDYES;
		}
		else
		{
			// Get message and flags from FileSaveHelper
			String message = FileSaveHelper::GetReadOnlyOverrideMessage(strSavePath, bMultiFile);
			UINT flags = FileSaveHelper::GetReadOnlyMessageBoxFlags(bMultiFile);

			// Prompt for user choice
			UINT msgboxId = bMultiFile ? IDS_SAVEREADONLY_MULTI : IDS_SAVEREADONLY_FMT;
			userChoice = AfxMessageBox(message.c_str(), flags, msgboxId);
		}

		// Interpret user choice using FileSaveHelper
		FileSaveHelper::UserChoiceResult choice = FileSaveHelper::InterpretUserChoice(userChoice, bMultiFile);

		if (choice.applyToAll)
			bApplyToAll = true;

		switch (choice.action)
		{
		case FileSaveHelper::ReadOnlyAction::RemoveReadOnly:
			// Remove readonly attribute and continue
			if (FileSaveHelper::RemoveReadOnlyAttribute(strSavePath))
				nRetVal = IDYES;
			else
				nRetVal = IDCANCEL;
			break;

		case FileSaveHelper::ReadOnlyAction::SelectNew:
			// Single file: Select new filename
			if (SelectFile(AfxGetMainWnd()->GetSafeHwnd(), s, false, strSavePath.c_str()))
			{
				strSavePath = s;
				nRetVal = IDNO;
			}
			else
			{
				nRetVal = IDCANCEL;
			}
			break;

		case FileSaveHelper::ReadOnlyAction::Skip:
			// Multiple files: Skip this item
			nRetVal = IDNO;
			break;

		case FileSaveHelper::ReadOnlyAction::Cancel:
			// Cancel operation
			nRetVal = IDCANCEL;
			break;
		}
	}
	return nRetVal;
}

String CMergeApp::GetPackingErrorMessage(int pane, int paneCount, const String& path, const PackingInfo& plugin)
{
	return FileSaveHelper::GetPackingErrorMessage(pane, paneCount, path, plugin);
}

/**
 * @brief Is specified file a project file?
 * @param [in] filepath Full path to file to check.
 * @return true if file is a projectfile.
 */
bool CMergeApp::IsProjectFile(const String& filepath)
{
	String ext;
	paths::SplitFilename(filepath, nullptr, nullptr, &ext);
	if (strutils::compare_nocase(ext, ProjectFile::PROJECTFILE_EXT) == 0)
		return true;
	else
		return false;
}

/**
 * Returns true if the plugin pipeline contains plugin arguments.
 *
 * Plugin arguments loaded from project files are considered potentially risky.
 */
static bool ContainsPluginArguments(const String& pluginPipeline)
{
	String errorMessage;
	auto plugins = PluginForFile::ParsePluginPipeline(pluginPipeline, errorMessage);
	for (const auto& pipelineItem : plugins)
	{
		const auto* pPluginItem = PluginForFile::GetPluginPipelineItemPtr(pipelineItem);
		if (pPluginItem && !pPluginItem->args.empty())
			return true;
	}
	return false;
}

static bool ConfirmOpeningProjectWithPluginArguments(const ProjectFile& project)
{
	bool hasRiskyPluginPipeline = false;
	String pluginPipelines;
	for (const auto& item : project.Items())
	{
		for (const auto& pluginPipeline : { item.GetUnpacker(), item.GetPrediffer(), item.GetAligner() })
		{
			if (ContainsPluginArguments(pluginPipeline))
			{
				hasRiskyPluginPipeline = true;
				pluginPipelines += _T("\"") + pluginPipeline + _T("\"\n");
			}
		}
	}
	if (hasRiskyPluginPipeline)
	{
		int ans = AfxMessageBox(
			strutils::format_string1(
				_("This project file contains plugins with custom arguments:\n\n"
					"%1\n"
					"These arguments may affect plugin behavior or execute external programs.\n\n"
					"Do you want to open this project file?"),
				pluginPipelines).c_str(),
			MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2 | MB_DONT_ASK_AGAIN, IDS_PROJFILE_CONTAIN_PLUGIN_ARGS);
		if (IDNO == ans)
			return false;
	}
	return true;
}

bool CMergeApp::LoadProjectFile(const String& sProject, ProjectFile &project)
{
	if (sProject.empty())
		return false;

	try
	{
		project.Read(sProject);
		if (!ConfirmOpeningProjectWithPluginArguments(project))
			return false;
	}
	catch (Poco::Exception& e)
	{
		String sErr = _("Unknown error opening project file.");
		sErr += ucr::toTString(e.displayText());
		String msg = strutils::format_string2(_("Cannot open file\n%1\n\n%2"), sProject, sErr);
		AfxMessageBox(msg.c_str(), MB_ICONSTOP);
		return false;
	}

	return true;
}

bool CMergeApp::SaveProjectFile(const String& sProject, const ProjectFile &project)
{
	try
	{
		project.Save(sProject);
	}
	catch (Poco::Exception& e)
	{
		String sErr = _("Unknown error saving project file.");
		sErr += ucr::toTString(e.displayText());
		String msg = strutils::format_string2(_("Cannot open file\n%1\n\n%2"), sProject, sErr);
		AfxMessageBox(msg.c_str(), MB_ICONSTOP);
		return false;
	}

	return true;
}

/**
 * @brief Read project and perform comparison specified
 * @param [in] sProject Full path to project file.
 * @return `true` if loading project file and starting compare succeeded.
 */
bool CMergeApp::LoadAndOpenProjectFile(const String& sProject, const String& sReportFile)
{
	ProjectFile project;
	if (!LoadProjectFile(sProject, project))
		return false;

	bool rtn = true;
	for (auto& projItem : project.Items())
	{
		std::unique_ptr<PackingInfo> pInfoUnpacker;
		std::unique_ptr<PrediffingInfo> pInfoPrediffer;
		std::unique_ptr<AligningInfo> pInfoAligner;
		PathContext tFiles;
		bool bDummy = false;
		projItem.GetPaths(tFiles, bDummy);
		for (int i = 0; i < tFiles.GetSize(); ++i)
		{
			tFiles[i] = env::ExpandEnvironmentVariables(tFiles[i]);
			if (!paths::IsPathAbsolute(tFiles[i]) && !paths::IsURL(tFiles[i]) && !tFiles[i].empty())
			{
				String sProjectDir = paths::GetParentPath(sProject);
				if (tFiles[i].substr(0, 1) == _T("\\"))
				{
					if (sProjectDir.length() > 1 && sProjectDir[1] == ':')
						tFiles[i] = paths::ConcatPath(sProjectDir.substr(0, 2), tFiles[i]);
				}
				else
					tFiles[i] = paths::ConcatPath(sProjectDir, tFiles[i]);
			}
		}
		bool bLeftReadOnly = projItem.GetLeftReadOnly();
		bool bMiddleReadOnly = projItem.GetMiddleReadOnly();
		bool bRightReadOnly = projItem.GetRightReadOnly();
		if (Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Open, Options::Project::Item::FileFilter) && projItem.HasFilter())
		{
			String filter = projItem.GetFilter();
			filter = strutils::trim_ws(filter);
			GetGlobalFileFilter()->SetMaskOrExpression(filter);
		}
		bool bRecursive = GetOptionsMgr()->GetBool(OPT_CMP_INCLUDE_SUBDIRS);
		if (Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Open, Options::Project::Item::IncludeSubfolders) && projItem.HasSubfolders())
			bRecursive = projItem.GetSubfolders() > 0;
		if (Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Open, Options::Project::Item::Plugin))
		{
			if (projItem.HasUnpacker())
				pInfoUnpacker.reset(new PackingInfo(projItem.GetUnpacker()));
			if (projItem.HasPrediffer())
				pInfoPrediffer.reset(new PrediffingInfo(projItem.GetPrediffer()));
			if (projItem.HasAligner())
				pInfoAligner.reset(new AligningInfo(projItem.GetAligner()));
		}
		int nID = 0;
		if (projItem.HasWindowType())
			nID = ID_MERGE_COMPARE_TEXT + projItem.GetWindowType() - 1;
		std::unique_ptr<CMainFrame::OpenTableFileParams> pOpenTableFileParams;
		if (nID == ID_MERGE_COMPARE_TABLE)
		{
			pOpenTableFileParams = std::make_unique<CMainFrame::OpenTableFileParams>();
			pOpenTableFileParams->m_tableDelimiter = projItem.GetTableDelimiter();
			pOpenTableFileParams->m_tableQuote = projItem.GetTableQuote();
			pOpenTableFileParams->m_tableAllowNewlinesInQuotes = projItem.GetTableAllowNewLinesInQuotes();
		}

		String strDesc[3];
		fileopenflags_t dwFlags[3] = {
			static_cast<fileopenflags_t>(tFiles.GetPath(0).empty() ? FFILEOPEN_NONE : (FFILEOPEN_PROJECT | FFILEOPEN_NOMRU)),
			static_cast<fileopenflags_t>(tFiles.GetPath(1).empty() ? FFILEOPEN_NONE : (FFILEOPEN_PROJECT | FFILEOPEN_NOMRU)),
			static_cast<fileopenflags_t>(tFiles.GetPath(2).empty() ? FFILEOPEN_NONE : (FFILEOPEN_PROJECT | FFILEOPEN_NOMRU))
		};
		if (bLeftReadOnly)
			dwFlags[0] |= FFILEOPEN_READONLY;
		if (projItem.HasLeftDesc())
			strDesc[0] = projItem.GetLeftDesc();
		if (tFiles.GetSize() == 2)
		{
			if (bRightReadOnly)
				dwFlags[1] |= FFILEOPEN_READONLY;
			if (projItem.HasRightDesc())
				strDesc[1] = projItem.GetRightDesc();
		}
		else
		{
			if (bMiddleReadOnly)
				dwFlags[1] |= FFILEOPEN_READONLY;
			if (bRightReadOnly)
				dwFlags[2] |= FFILEOPEN_READONLY;
			if (projItem.HasMiddleDesc())
				strDesc[1] = projItem.GetMiddleDesc();
			if (projItem.HasRightDesc())
				strDesc[2] = projItem.GetRightDesc();
		}

		GetOptionsMgr()->Set(OPT_CMP_INCLUDE_SUBDIRS, bRecursive);

		if (Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Open, Options::Project::Item::CompareOptions))
		{
			if (projItem.HasIgnoreWhite())
				GetOptionsMgr()->Set(OPT_CMP_IGNORE_WHITESPACE, projItem.GetIgnoreWhite());
			if (projItem.HasIgnoreBlankLines())
				GetOptionsMgr()->Set(OPT_CMP_IGNORE_BLANKLINES, projItem.GetIgnoreBlankLines());
			if (projItem.HasIgnoreCase())
				GetOptionsMgr()->Set(OPT_CMP_IGNORE_CASE, projItem.GetIgnoreCase());
			if (projItem.HasIgnoreEol())
				GetOptionsMgr()->Set(OPT_CMP_IGNORE_EOL, projItem.GetIgnoreEol());
			if (projItem.HasIgnoreNumbers())
				GetOptionsMgr()->Set(OPT_CMP_IGNORE_NUMBERS, projItem.GetIgnoreNumbers());
			if (projItem.HasIgnoreCodepage())
				GetOptionsMgr()->Set(OPT_CMP_IGNORE_CODEPAGE, projItem.GetIgnoreCodepage());
			if (projItem.HasFilterCommentsLines())
				GetOptionsMgr()->Set(OPT_CMP_FILTER_COMMENTLINES, projItem.GetFilterCommentsLines());
			if (projItem.HasCompareMethod())
				GetOptionsMgr()->Set(OPT_CMP_METHOD, projItem.GetCompareMethod());
		}

		std::unique_ptr<CMainFrame::OpenFolderParams> pOpenFolderParams;
		if ((Options::Project::Get(GetOptionsMgr(), Options::Project::Operation::Open, Options::Project::Item::HiddenItems)) && projItem.HasHiddenItems())
			pOpenFolderParams = std::make_unique<CMainFrame::OpenFolderParams>(bRecursive, projItem.GetHiddenItems());
		else
			pOpenFolderParams = std::make_unique<CMainFrame::OpenFolderParams>(bRecursive);

		rtn &= GetMainFrame()->DoFileOrFolderOpen(&tFiles, dwFlags, strDesc, sReportFile,
			nullptr, pInfoUnpacker.get(), pInfoPrediffer.get(), pInfoAligner.get(), nID,
			nID == ID_MERGE_COMPARE_TABLE ?
				static_cast<CMainFrame::OpenParams*>(pOpenTableFileParams.get()) :
				static_cast<CMainFrame::OpenParams*>(pOpenFolderParams.get()));
	}

	AddToRecentProjectsMRU(sProject.c_str());
	return rtn;
}

/**
 * @brief Adds specified file to the recent projects list.
 * @param [in] sPathName Path to project file
 */
void CMergeApp::AddToRecentProjectsMRU(const tchar_t* sPathName)
{
	// sPathName will be added to the top of the MRU list.
	// If sPathName already exists in the MRU list, it will be moved to the top
	if (m_pRecentFileList != nullptr)    {
		m_pRecentFileList->Add(sPathName);
		m_pRecentFileList->WriteList();
	}
}

void CMergeApp::SetupTempPath()
{
	String instTemp = env::GetPerInstanceString(TempFolderPrefix);
	if (GetOptionsMgr()->GetBool(OPT_USE_SYSTEM_TEMP_PATH))
		env::SetTemporaryPath(paths::ConcatPath(env::GetSystemTempPath(), instTemp));
	else
		env::SetTemporaryPath(paths::ConcatPath(GetOptionsMgr()->GetString(OPT_CUSTOM_TEMP_PATH), instTemp));
}

/**
 * @brief Handles menu selection from recent projects list
 * @param [in] nID Menu ID of the selected item
 */
BOOL CMergeApp::OnOpenRecentFile(UINT nID)
{
	return LoadAndOpenProjectFile(static_cast<const tchar_t *>(m_pRecentFileList->m_arrNames[nID-ID_FILE_PROJECT_MRU_FIRST]));
}

/**
 * @brief Return if doc is in Merging/Editing mode
 */
bool CMergeApp::GetMergingMode() const
{
	return m_bMergingMode;
}

/**
 * @brief Set Merging/Editing mode
 */
void CMergeApp::SetMergingMode(bool bMergingMode)
{
	m_bMergingMode = bMergingMode;
	GetOptionsMgr()->SaveOption(OPT_MERGE_MODE, m_bMergingMode);
}

UINT CMergeApp::GetProfileInt(const tchar_t* lpszSection, const tchar_t* lpszEntry, int nDefault)
{
	COptionsMgr *pOptions = GetOptionsMgr();
	String name = strutils::format(_T("%s/%s"), lpszSection, lpszEntry);
	if (!pOptions->Get(name).IsInt())
		pOptions->InitOption(name, nDefault);
	return pOptions->GetInt(name);
}

BOOL CMergeApp::WriteProfileInt(const tchar_t* lpszSection, const tchar_t* lpszEntry, int nValue)
{
	COptionsMgr *pOptions = GetOptionsMgr();
	String name = strutils::format(_T("%s/%s"), lpszSection, lpszEntry);
	if (!pOptions->Get(name).IsInt())
		pOptions->InitOption(name, nValue);
	return pOptions->SaveOption(name, nValue) == COption::OPT_OK;
}

CString CMergeApp::GetProfileString(const tchar_t* lpszSection, const tchar_t* lpszEntry, const tchar_t* lpszDefault)
{
	COptionsMgr *pOptions = GetOptionsMgr();
	String name = strutils::format(_T("%s/%s"), lpszSection, lpszEntry);
	if (!pOptions->Get(name).IsString())
		pOptions->InitOption(name, lpszDefault ? lpszDefault : _T(""));
	return pOptions->GetString(name).c_str();
}

BOOL CMergeApp::WriteProfileString(const tchar_t* lpszSection, const tchar_t* lpszEntry, const tchar_t* lpszValue)
{
	COptionsMgr *pOptions = GetOptionsMgr();
	if (lpszEntry != nullptr)
	{
		String name = strutils::format(_T("%s/%s"), lpszSection, lpszEntry);
		if (!pOptions->Get(name).IsString())
			pOptions->InitOption(name, lpszValue ? lpszValue : _T(""));
		return pOptions->SaveOption(name, lpszValue ? lpszValue : _T("")) == COption::OPT_OK;
	}
	else
	{
		String name = strutils::format(_T("%s/"), lpszSection);
		pOptions->RemoveOption(name);
	}
	return TRUE;
}

void CMergeApp::AddZombieThread(CWinThread* pThread)
{ 
	m_threads.push_back(pThread);
}

bool CMergeApp::WaitZombieThreads()
{ 
	bool terminated = true;
	for (auto* pThread : m_threads)
	{
		DWORD dwResult = WaitForSingleObject(pThread->m_hThread, 1000);
		if (dwResult != WAIT_OBJECT_0)
			terminated = false;
		delete pThread;
	}
	return terminated;
}

void CMergeApp::ReloadCustomSysColors()
{
	SysColorHook::Unhook(AfxGetInstanceHandle());
	SysColorHook::Deserialize(GetOptionsMgr()->GetString(OPT_SYSCOLOR_HOOK_COLORS));
	if (GetOptionsMgr()->GetBool(OPT_SYSCOLOR_HOOK_ENABLED))
		SysColorHook::Hook(AfxGetInstanceHandle());
	afxData.clrBtnFace = ::GetSysColor(COLOR_BTNFACE);
	afxData.clrBtnShadow = ::GetSysColor(COLOR_BTNSHADOW);
	afxData.clrBtnHilite = ::GetSysColor(COLOR_BTNHIGHLIGHT);
	afxData.clrBtnText = ::GetSysColor(COLOR_BTNTEXT);
	afxData.clrWindowFrame = ::GetSysColor(COLOR_WINDOWFRAME);
	afxData.hbrBtnFace = ::GetSysColorBrush(COLOR_BTNFACE);
	afxData.hbrWindowFrame = ::GetSysColorBrush(COLOR_WINDOWFRAME);
	BCMenu::RecreateRadioDotBitmap();
}

