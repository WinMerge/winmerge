#include "pch.h"
#include <gtest/gtest.h>
#include "ConflictFileParser.h"
#include "TempFile.h"
#include "UniFile.h"

namespace
{
	struct ParsedConflict
	{
		bool success = false;
		bool nested = false;
		bool threeWay = false;
		String mine;
		String theirs;
		String base;
	};

	String ReadAll(const String& path)
	{
		String text;
		UniMemFile file;
		if (file.OpenReadOnly(path))
			file.ReadStringAll(text);
		return text;
	}

	ParsedConflict Parse(const String& text)
	{
		TempFile conflict, mine, theirs, base;
		conflict.Create();
		mine.Create();
		theirs.Create();
		base.Create();

		UniStdioFile file;
		file.OpenCreateUtf8(conflict.GetPath());
		file.WriteString(text);
		file.Close();

		ParsedConflict result;
		result.success = ConflictFileParser::IsConflictFile(conflict.GetPath()) &&
			ConflictFileParser::ParseConflictFile(conflict.GetPath(),
				mine.GetPath(), theirs.GetPath(), base.GetPath(), 1, result.nested, result.threeWay);
		result.mine = ReadAll(mine.GetPath());
		result.theirs = ReadAll(theirs.GetPath());
		result.base = ReadAll(base.GetPath());
		return result;
	}
}

TEST(ConflictFileParser, TwoWay)
{
	const ParsedConflict result = Parse(
		_T("first\n")
		_T("<<<<<<< HEAD\n")
		_T("mine\n")
		_T("=======\n")
		_T("theirs\n")
		_T(">>>>>>> branch\n")
		_T("last\n"));
	EXPECT_TRUE(result.success);
	EXPECT_FALSE(result.nested);
	EXPECT_FALSE(result.threeWay);
	EXPECT_EQ(_T("first\nmine\nlast\n"), result.mine);
	EXPECT_EQ(_T("first\ntheirs\nlast\n"), result.theirs);
}

TEST(ConflictFileParser, ThreeWay)
{
	const ParsedConflict result = Parse(
		_T("first\n")
		_T("<<<<<<< HEAD\n")
		_T("mine\n")
		_T("||||||| parent\n")
		_T("base\n")
		_T("=======\n")
		_T("theirs\n")
		_T(">>>>>>> branch\n")
		_T("last\n"));
	EXPECT_TRUE(result.success);
	EXPECT_FALSE(result.nested);
	EXPECT_TRUE(result.threeWay);
	EXPECT_EQ(_T("first\nmine\nlast\n"), result.mine);
	EXPECT_EQ(_T("first\ntheirs\nlast\n"), result.theirs);
	EXPECT_EQ(_T("first\nbase\nlast\n"), result.base);
}

// Subversion writes the next marker right behind the last line
// when the files have no EOL at the end
TEST(ConflictFileParser, ThreeWay_NoEolAtEndOfFile)
{
	const ParsedConflict result = Parse(
		_T("first\n")
		_T("<<<<<<< .mine\n")
		_T("mine||||||| .r1\n")
		_T("base=======\n")
		_T("theirs>>>>>>> .r2\n"));
	EXPECT_TRUE(result.success);
	EXPECT_FALSE(result.nested);
	EXPECT_TRUE(result.threeWay);
	EXPECT_EQ(_T("first\nmine\n"), result.mine);
	EXPECT_EQ(_T("first\ntheirs\n"), result.theirs);
	EXPECT_EQ(_T("first\nbase\n"), result.base);
}
