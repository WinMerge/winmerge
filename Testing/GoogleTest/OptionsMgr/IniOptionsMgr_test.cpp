#include "pch.h"
#include <gtest/gtest.h>
#include <atomic>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include "UnicodeString.h"
#include "IniOptionsMgr.h"
#include "Environment.h"
#include "paths.h"
#include "TFile.h"

namespace
{
	class IniOptionsMgrTest : public testing::Test
	{
	protected:
		void SetUp() override
		{
			m_inifile = paths::ConcatPath(env::GetTemporaryPath(), _T("wm_IniOptionsMgr_test.ini"));
		}

		void TearDown() override
		{
			TFile(m_inifile).remove();
		}

		void WriteFile(const std::string& data) const
		{
			std::ofstream(m_inifile.c_str(), std::ios::binary) << data;
		}

		std::string ReadFile() const
		{
			std::ifstream in(m_inifile.c_str(), std::ios::binary);
			return { std::istreambuf_iterator<char>(in), {} };
		}

		String m_inifile;
	};

	TEST_F(IniOptionsMgrTest, ReadEncodings)
	{
		const std::string utf16le("\xFF\xFE[\0W\0i\0n\0M\0e\0r\0g\0e\0]\0\r\0\n\0S\0=\0\xE9\0\r\0\n\0", 36);
		const std::string utf8("\xEF\xBB\xBF[Other]\r\nS=x\r\n\r\n; comment\r\n[WinMerge]\r\nS=\xC3\xA9");
		const std::string noBom("[WinMerge]\nS=e");
		const std::pair<std::string, String> cases[] = {
			{ utf16le, _T("\u00e9") }, { utf8, _T("\u00e9") }, { noBom, _T("e") }, { "", _T("default") } };
		for (const auto& [data, expected] : cases)
		{
			WriteFile(data);
			CIniOptionsMgr mgr(m_inifile);
			mgr.InitOption(_T("S"), _T("default"));
			EXPECT_EQ(expected, mgr.GetString(_T("S")));
		}
	}

	// Another WinMerge process reads the settings file while this one saves its settings
	TEST_F(IniOptionsMgrTest, ReadWhileWriting)
	{
		constexpr int count = 50;
		std::string expected = "[WinMerge]\r\n";
		for (int i = 0; i < count; ++i)
			expected += "Key" + std::to_string(i) + "=value" + std::to_string(i) + "\r\n";
		WriteFile(expected);
		{
			CIniOptionsMgr mgr(m_inifile);
			for (int i = 0; i < count; ++i)
				mgr.InitOption(strutils::format(_T("Key%d"), i), _T(""));

			std::atomic<bool> stop = false;
			std::thread reader([&]() {
				while (!stop)
					CIniOptionsMgr mgr2(m_inifile);
			});
			for (int i = 0; i < count; ++i)
				mgr.SaveOption(strutils::format(_T("Key%d"), i));
			mgr.FlushOptions();
			stop = true;
			reader.join();
		}
		EXPECT_EQ(expected, ReadFile());
	}
}
