// SPDX-License-Identifier: GPL-2.0-or-later
/** 
 * @file  DiffWrapper.h
 *
 * @brief Declaration file for CDiffWrapper.
 *
 * @date  Created: 2003-08-22
 */
#pragma once

#include <memory>
#include <array>
#include <vector>
#include "diff.h"
#include "FileLocation.h"
#include "PathContext.h"
#include "CompareOptions.h"
#include "DiffList.h"
#include "UnicodeString.h"
#include "FileTransform.h"
#include "TextDefinition.h"
#include "TempFile.h"
#include "ITextBuffer.h"
#include "ISyntaxParser.h"
#include "TableProps.h"

class CDiffContext;
class PrediffingInfo;
class AligningInfo;
struct DiffFileData;
class PathContext;
struct file_data;
class MovedLines;
class FilterList;
class SubstitutionList;

/** @enum COMPARE_TYPE
 * @brief Different foldercompare methods.
 * These values are the foldercompare methods WinMerge supports.
 */

/** @var CMP_CONTENT
 * @brief Normal by content compare.
 * This compare type is first, default and all-seeing compare type.
 * diffutils is used for producing compare results. So all limitations
 * of diffutils (like buffering) apply to this compare method. But this
 * is also currently only compare method that produces difference lists
 * we can use in file compare.
 */

/** @var CMP_QUICK_CONTENT
 * @brief Faster byte per byte -compare.
 * This type of compare was a response for needing faster compare results
 * in folder compare. It independent from diffutils, and fully customised
 * for WinMerge. It basically does byte-per-byte compare, still implementing
 * different whitespace ignore options.
 *
 * Optionally this compare type can be stopped when first difference is found.
 * Which gets compare as fast as possible. But misses sometimes binary files
 * if zero bytes aren't found before first difference. Also difference counts
 * are not useful with that option.
 */

/** @var CMP_DATE
 * @brief Compare by modified date.
 * This compare type was added after requests and realization that in some
 * situations difference in file's timestamps is enough to judge them
 * different. E.g. when modifying files in local machine, file timestamps
 * are certainly different after modifying them. This method doesn't even
 * open files for reading them. It only reads file's infos for timestamps
 * and compares them.
 *
 * This is no doubt fastest way to compare files.
 */

/** @var CMP_DATE_SIZE
 * @brief Compare by date and then by size.
 * This method is basically same than CMP_DATE, but it adds check for file
 * sizes if timestamps are identical. This is because there are situations
 * timestamps can't be trusted alone, especially with network shares. Adding
 * checking for file sizes adds some more reliability for results with
 * minimal increase in compare time.
 */

/** @var CMP_SIZE
 * @brief Compare by file size.
 * This compare method compares file sizes. This isn't quite accurate method,
 * other than it can detect files that certainly differ. But it can show lot of
 * different files as identical too. Advantage is in some use cases where different
 * size always means files are different. E.g. automatically created logs - when
 * more data is added size increases.
 */

 /** @var CMP_EXISTENCE
  * @brief Compare only by file existence.
  * This compare type considers files identical if both left and right
  * files exist, without checking their contents, size, or timestamps.
  */
enum COMPARE_TYPE
{
	CMP_CONTENT = 0,
	CMP_QUICK_CONTENT,
	CMP_BINARY_CONTENT,
	CMP_DATE,
	CMP_DATE_SIZE,
	CMP_SIZE,
	CMP_EXISTENCE,
	CMP_IMAGE_CONTENT,
};

/**
 * @brief Additional options for creating patch files
 */
struct PATCHOPTIONS
{
	enum output_style outputStyle; /**< Patch file style. */
	int nContext; /**< Number of context lines. */
	bool bAddCommandline; /**< Add diff-style commandline to patch file. */
};

enum class IDENTLEVEL {
	ALL,
	NONE,
	EXCEPTLEFT,
	EXCEPTMIDDLE,
	EXCEPTRIGHT,
};
/**
 * @brief Diffutils returns this statusdata about files compared
 */
struct DIFFSTATUS
{
	bool bMissingNL[3] {}; /**< file is missing EOL before EOF */
	bool bBinaries = false; /**< Files are binaries */
	IDENTLEVEL Identical = IDENTLEVEL::NONE; /**< diffutils said files are identical */
	bool bPatchFileFailed = false; /**< Creating patch file failed */

	DIFFSTATUS() = default;
	void MergeStatus(const DIFFSTATUS& other)
	{
		if (Identical == IDENTLEVEL::ALL)
			Identical = other.Identical;
		else if (
			 (Identical == IDENTLEVEL::EXCEPTLEFT   && other.Identical != IDENTLEVEL::EXCEPTLEFT) ||
			 (Identical == IDENTLEVEL::EXCEPTRIGHT  && other.Identical != IDENTLEVEL::EXCEPTRIGHT) ||
			 (Identical == IDENTLEVEL::EXCEPTMIDDLE && other.Identical != IDENTLEVEL::EXCEPTMIDDLE))
			Identical = IDENTLEVEL::NONE;
		if (other.bPatchFileFailed)
			bPatchFileFailed = true;
		if (other.bBinaries)
			bBinaries = true;
		std::copy_n(other.bMissingNL, 3, bMissingNL);
	}
};

class DiffResult
{
public:
	DiffResult();
	DiffResult(DiffResult&& other) noexcept;
	DiffResult& operator=(DiffResult&& other) noexcept;
	~DiffResult();
	DiffResult(const DiffResult&) = delete;
	DiffResult& operator=(const DiffResult&) = delete;

	bool Succeeded() const { return m_succeeded; }
	const DIFFSTATUS& Status() const { return m_status; }
	void SetPatchFileFailed() { m_status.bPatchFileFailed = true; }
	const DiffList& Diffs() const { return m_diffList; }
	DiffList& Diffs() { return m_diffList; }
	const struct change* Script(size_t index) const;
	const struct file_data* FileData(size_t index) const;

private:
	friend class CDiffWrapper;
	bool m_succeeded = false;
	DIFFSTATUS m_status;
	DiffList m_diffList;
	std::array<struct change*, 3> m_scripts{};
	std::array<std::unique_ptr<DiffFileData>, 3> m_fileData;
	bool m_predifferApplied = false;
	std::vector<TempFile> m_tempFiles;
};

struct PostFilterContext
{
	std::shared_ptr<LangServices::ISyntaxParser> m_pSyntaxParser[3];
	bool m_bSyntaxParserInitialized[3] = { false, false, false };
	std::unique_ptr<LangServices::ITextBuffer> m_pTextBuffer[3]; /**< Text buffer for parser access */
};

struct AlignedCopies
{
	TempFile temp[3];
	String path[3];
	int failedIndex = -1;   // set when PrepareAlignedCopies() fails
};

/**
 * @brief Wrapper class for diffengine (diffutils and ByteComparator).
 * Diffwappre class is used to run selected diffengine. For folder compare
 * there are several methods (COMPARE_TYPE), but for file compare diffutils
 * is used always. For file compare diffutils can output results to external
 * DiffList or to patch file. Output type must be selected with member
 * functions SetCreatePatchFile() and SetCreateDiffList().
 */
class CDiffWrapper
{
public:
	CDiffWrapper();
	~CDiffWrapper();
	void SetCreatePatchFile(const String &filename);
	void SetCreateDiffList(bool createDiffList);
	void GetOptions(DIFFOPTIONS *options) const;
	const DiffutilsOptions& GetOptions() const { return m_options; }
	void SetOptions(const DIFFOPTIONS *options, bool setToDiffutils = false);
	void SetTextForAutomaticPrediff(const String &text);
	void SetPrediffer(const PrediffingInfo * prediffer = nullptr);
	void GetPrediffer(PrediffingInfo * prediffer) const;
	void SetAligner(const AligningInfo * aligner = nullptr);
	void GetAligner(AligningInfo * aligner) const;
	void SetTableProps(int pane, const TableProps& tableProps) { m_tableProps[pane] = tableProps; };
	void SetPatchOptions(const PATCHOPTIONS *options);
	void SetDetectMovedBlocks(bool bDetectMovedBlocks);
	bool GetDetectMovedBlocks() const { return (m_pMovedLines[0] != nullptr); }
	void SetAppendFiles(bool bAppendFiles);
	void SetPaths(const PathContext &files, bool tempPaths);
	void SetAlternativePaths(const PathContext &altPaths);
	DiffResult RunFileDiff();
	void WritePatchFile(DiffResult& result);
	void AddDiffRange(DiffList *pDiffList, unsigned begin0, unsigned end0, unsigned begin1, unsigned end1, OP_TYPE op);
	void AddDiffRange(DiffList *pDiffList, DIFFRANGE &dr);
	void FixLastDiffRange(DiffList& diffList, int nFiles, int bufferLines[], bool bMissingNL[], bool bIgnoreBlankLines);
	MovedLines * GetMovedLines(int index) { return m_pMovedLines[index].get(); }
	void SetCompareFiles(const PathContext &originalFile);
	bool WritePatchFileHeader(enum output_style output_style, bool bAppendFiles);
	bool WritePatchFileTerminator(enum output_style output_style);
	const FilterList* GetFilterList() const;
	void SetFilterList(std::shared_ptr<FilterList> pFilterList);
	const SubstitutionList* GetSubstitutionList() const;
	void SetSubstitutionList(std::shared_ptr<SubstitutionList> pSubstitutionFiltersList);
	void SetFilterCommentsSourceDef(LangServices::TextDefinition *def) { m_pFilterCommentsDef = def; };
	void SetFilterCommentsSourceDef(const String& ext);
	void SetCodepage(int codepage) { m_codepage = codepage; }
	void EnablePlugins(bool enable);
	static bool PrepareAlignedCopies(AligningInfo& info, const std::array<String, 3>& transformed, int nFiles,
		const String& filteredFilenames, const std::optional<TableProps>* tableProps /*[3] or nullptr*/,
		AlignedCopies& out);
	bool BuildAlignedScript(const String& file1, const String& file2, const String& displayFile1, const String& displayFile2,
		const DiffFileData& diffData, const struct change* pScript, struct change*& converted);
	int PostFilter(PostFilterContext& ctxt, change* thisob, const file_data* file_data_ary) const;
	bool Diff2Files(struct change ** diffs, DiffFileData *diffData,
		int * bin_status, int * bin_file, bool detect_moved_block) const;
	void LoadWinMergeDiffsFromDiffUtilsScript(DiffList& diffList, struct change * script, const file_data * inf);
	void LoadWinMergeDiffsFromDiffUtilsScript3(
		DiffList& diffList,
		struct change * script10, struct change * script12, struct change * script02,
		const file_data * inf10, const file_data * inf12, const file_data * inf02);

protected:
	String FormatSwitchString() const;
	struct change* BuildScriptFromAlignedScript(struct change* alignScript, const file_data* alignInf, const file_data* prediffInf);
	std::vector<DiffRangeInfo> InsertMovedBlocks3Way(DiffList& diffList);
public:
	static bool IsIdenticalOrIgnorable(struct change* script);
	static void FreeDiffUtilsScript(struct change * & script);
	bool RegExpFilter(std::string& lines) const;

private:
	DiffutilsOptions m_options;
	int m_xdlFlags;
	std::shared_ptr<FilterList> m_pFilterList; /**< List of linefilters. */
	std::shared_ptr<SubstitutionList> m_pSubstitutionList;

	PathContext m_files; /**< Full path to diff'ed file. */
	PathContext m_alternativePaths; /**< file's alternative path (may be relative). */
	PathContext m_originalFile; /**< file's original (NON-TEMP) path. */

	String m_sPatchFile; /**< Full path to created patch file. */
	bool m_bPathsAreTemp; /**< Are compared paths temporary? */
	/// prediffer info are stored only for MergeDoc
	std::unique_ptr<PrediffingInfo> m_infoPrediffer;
	std::unique_ptr<AligningInfo> m_infoAligner;
	std::optional<TableProps> m_tableProps[3]; /**< Table properties for table compare */
	/// prediffer info are stored only for MergeDoc
	String m_sToFindPrediffer;
	bool m_bUseDiffList; /**< Are results returned in difflist? */
	bool m_bAddCmdLine; /**< Do we add commandline to patch file? */
	bool m_bAppendFiles; /**< Do we append to existing patch file? */
	std::unique_ptr<MovedLines> m_pMovedLines[3];
	LangServices::TextDefinition *m_pFilterCommentsDef; /**< Text definition for Comments filter  */
	bool m_bPluginsEnabled; /**< Are plugins enabled? */
	int m_codepage; /**< Codepage used in line filter */
};

/**
 * @brief Set text tested to find the prediffer automatically.
 * Most probably a concatenated string of both filenames.
 */
inline void CDiffWrapper::SetTextForAutomaticPrediff(const String &text)
{
	m_sToFindPrediffer = text;
}

inline void CDiffWrapper::GetPrediffer(PrediffingInfo * prediffer) const
{
	*prediffer = *m_infoPrediffer;
}

/**
 * @brief Set plugins enabled/disabled.
 * @param [in] enable if true plugins are enabled.
 */
inline void CDiffWrapper::EnablePlugins(bool enable)
{
	m_bPluginsEnabled = enable;
}

/**
 * @brief Set source paths for original (NON-TEMP) diffing two files.
 * Sets full paths to two (NON-TEMP) files we are diffing.
 * @param [in] OriginalFile1 First file to compare "(NON-TEMP) file".
 * @param [in] OriginalFile2 Second file to compare "(NON-TEMP) file".
 */
inline void CDiffWrapper::SetCompareFiles(const PathContext &originalFile)
{
	m_originalFile = originalFile;
}

/**
 * @brief Set alternative paths for compared files.
 * Sets alternative paths for diff'ed files. These alternative paths might not
 * be real paths. For example when creating a patch file from folder compare
 * we want to use relative paths.
 * @param [in] altPaths Alternative file paths.
 */
inline void CDiffWrapper::SetAlternativePaths(const PathContext &altPaths)
{
	m_alternativePaths = altPaths;
}

