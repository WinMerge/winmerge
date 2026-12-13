/** 
 * @file  SimpleLeft.cpp
 *
 * @brief Implementation for SimpleLeft testcase.
 */

#include "pch.h"
#include <gtest/gtest.h>
#include <tchar.h>
#include "UnicodeString.h"
#include "ProjectFile.h"

/** @brief Projectfile to load. */
static const tchar_t FileName[] = _T("..\\TestData\\SimpleLeft.WinMerge");
/** @brief Left path we should get from file. */
static const tchar_t LeftPath[] = _T("C:\\Temp\\Left");

namespace
{

class SimpleLeftTest : public testing::Test
{
protected:
	SimpleLeftTest() : m_pProjectFile(nullptr), m_pProjectFileItem(nullptr)
	{
		// You can do set-up work for each test	here.
	}

	virtual ~SimpleLeftTest()
	{
		// You can do clean-up work	that doesn't throw exceptions here.
	}

	// If	the	constructor	and	destructor are not enough for setting up
	// and cleaning up each test, you can define the following methods:

	virtual void SetUp()
	{
		// Code	here will be called	immediately	after the constructor (right
		// before each test).

		m_pProjectFile = new ProjectFile;

		bool success = m_pProjectFile->Read(FileName);
		m_pProjectFileItem = &*m_pProjectFile->Items().begin();		
	}

	virtual void TearDown()
	{
		// Code	here will be called	immediately	after each test	(right
		// before the destructor).
		delete m_pProjectFile;
	}

	// Objects declared here can be used by all tests in the test case for Foo.
	ProjectFile *m_pProjectFile;
	ProjectFileItem *m_pProjectFileItem;
};

/**
 * @brief Load the projectfile.
 */
TEST_F(SimpleLeftTest, Load)
{
	// setUp already created the project file for us, but this
	// test is for testing creation and loading..
	if (m_pProjectFile)
		delete m_pProjectFile;
	m_pProjectFile = new ProjectFile;
	ASSERT_TRUE(m_pProjectFile != NULL);

	bool success = m_pProjectFile->Read(FileName);

	// Must succeed
	ASSERT_TRUE(success == true);
}

/**
 * @brief Read left path different ways.
 */
TEST_F(SimpleLeftTest, GetLeftPath)
{
	// Has left path (only)
	bool bIsLeft = m_pProjectFileItem->HasLeft();
	ASSERT_TRUE(bIsLeft == true);
	
	// Get left path without read-only info
	String left = m_pProjectFileItem->GetLeft();
	ASSERT_TRUE(left.compare(LeftPath) == 0);

	// Get left path with read-only info
	bool bReadOnly;
	left = m_pProjectFileItem->GetLeft(&bReadOnly);
	ASSERT_TRUE(left.compare(LeftPath) == 0);
	ASSERT_TRUE(bReadOnly == false);
}

/**
 * @brief Make sure right path is not get.
 */
TEST_F(SimpleLeftTest, GetRightPath)
{
	// We don't have right path
	bool bIsRight = m_pProjectFileItem->HasRight();
	ASSERT_TRUE(bIsRight == false);

	// Get right path without read-only info
	String right = m_pProjectFileItem->GetRight();
	ASSERT_TRUE(right.empty());

	// Get right path with read-only info
	bool bReadOnly;
	right = m_pProjectFileItem->GetRight(&bReadOnly);
	ASSERT_TRUE(right.empty());
	ASSERT_TRUE(bReadOnly == false);
}

/**
 * @brief Make sure subfolder inclusion is not get.
 */
TEST_F(SimpleLeftTest, GetSubfolders)
{
	// We don't have a subfolders
	bool bHasSubfolders = m_pProjectFileItem->HasSubfolders();
	ASSERT_TRUE(bHasSubfolders == false);

	// Returns -1 if not set
	int subfolders = m_pProjectFileItem->GetSubfolders();
	ASSERT_TRUE(subfolders == -1);
}

/**
 * @brief Make sure filter is not get.
 */
TEST_F(SimpleLeftTest, GetFilter)
{
	// We don't have a filter
	bool bHasFilter = m_pProjectFileItem->HasFilter();
	ASSERT_TRUE(bHasFilter == false);

	String filter = m_pProjectFileItem->GetFilter();
	ASSERT_TRUE(filter.empty());
}

/**
 * @brief Make sure unpacker is not get.
 */
TEST_F(SimpleLeftTest, GetUnpacker)
{
	// We don't have a unpacker
	bool bHasUnpacker = m_pProjectFileItem->HasUnpacker();
	ASSERT_TRUE(bHasUnpacker == false);

	String unpacker = m_pProjectFileItem->GetUnpacker();
	ASSERT_TRUE(unpacker.empty());
}

/**
 * @brief Make sure prediffer is not get.
 */
TEST_F(SimpleLeftTest, GetPrediffer)
{
	// We don't have a prediffer
	bool bHasPrediffer = m_pProjectFileItem->HasPrediffer();
	ASSERT_TRUE(bHasPrediffer == false);

	String prediffer = m_pProjectFileItem->GetPrediffer();
	ASSERT_TRUE(prediffer.empty());
}

/**
 * @brief Make sure aligner is not get.
 */
TEST_F(SimpleLeftTest, GetAligner)
{
	// We don't have a aligner
	bool bHasAligner = m_pProjectFileItem->HasAligner();
	ASSERT_TRUE(bHasAligner == false);

	String aligner = m_pProjectFileItem->GetAligner();
	ASSERT_TRUE(aligner.empty());
}

/**
 * @brief Hidden item names survive a save/load round trip.
 *
 * The list is large enough for the parser to split some names into several
 * characters() calls.
 */
TEST_F(SimpleLeftTest, HiddenItemsRoundTrip)
{
	const String path = _T("..\\TestData\\HiddenItems.WinMerge");
	std::vector<String> hiddenItems;
	for (int i = 0; i < 500; ++i)
		hiddenItems.push_back(_T("example_file_") + strutils::to_str(i) + _T(".tab"));

	ProjectFile project;
	project.Items().push_back(ProjectFileItem{});
	project.Items().back().SetLeft(LeftPath);
	project.Items().back().SetHiddenItems(hiddenItems);
	ASSERT_TRUE(project.Save(path));

	ProjectFile loaded;
	ASSERT_TRUE(loaded.Read(path));
	_tremove(path.c_str());
	EXPECT_TRUE(loaded.Items().front().GetHiddenItems() == hiddenItems);
}

}
