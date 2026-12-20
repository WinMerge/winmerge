// SPDX-License-Identifier: GPL-2.0-or-later
/** 
 * @file  PatchTool.h
 *
 * @brief Declaration file for PatchTool class
 */
#pragma once

#include "DiffWrapper.h"
#include "DiffItem.h"
#include "TableProps.h"

class CPatchDlg;

/** 
 * @brief Files used for patch creating.
 * Stores paths of two files used to create a patch. Left side file
 * is considered as "original" file and right side file as "changed" file.
 * Times are for printing filetimes to patch file.
 */
struct PATCHFILES
{
	String title; /**< Title of the patch item */
	String lfile; /**< Left file */
	String pathLeft; /**< Left path added to patch file */
	String rfile; /**< Right file */
	String pathRight; /**< Right path added to patch file */
	time_t ltime; /**< Left time */
	time_t rtime; /**< Right time */
	bool checked; /**< Is this item checked to be included in patch? */
	int diffStatus; /**< Icon index representing diff status (DIFFIMG_*) */
	std::shared_ptr<PackingInfo> pUnpacker;
	std::shared_ptr<PrediffingInfo> pPrediffer;
	std::shared_ptr<AligningInfo> pAligner;
	TableProps tablePropsLeft;
	TableProps tablePropsRight;
	PATCHFILES() : ltime(0), rtime(0), checked(true), diffStatus(-1) {};
	/**
	 * @brief Swap diff sides.
	 */
	void swap_sides()
	{
		std::swap(lfile, rfile);
		std::swap(pathLeft, pathRight);
		std::swap(ltime, rtime);
		std::swap(tablePropsLeft, tablePropsRight);
		if (pUnpacker)
			pUnpacker->SwapPanes(0, 1);
		if (pPrediffer)
			pPrediffer->SwapPanes(0, 1);
		if (pAligner)
			pAligner->SwapPanes(0, 1);
	}
};

/** 
 * @brief A class which creates patch files.
 * This class is used to create patch files. The files to patch can be added
 * to list before calling CreatePatch(). Or user can select files in the
 * the dialog that CreatePatch() shows.
 */
class CPatchTool
{
public:
	CPatchTool();
	~CPatchTool();

	void AddFiles(const String &file1, const String &file2, const String& title, bool checked);
	void AddFiles(const String &file1, const String &altPath1,
		const String &file2, const String &altPath2, const String& title, bool checked, int diffStatus,
		const PackingInfo* pUnpacker = nullptr, const PrediffingInfo* pPrediffer = nullptr, const AligningInfo* pAligner = nullptr,
		const TableProps* pTableProps1 = nullptr, const TableProps* pTableProps2 = nullptr);
	int CreatePatch();
	bool CreatePatchFile(const String& outputFile);
	const std::vector<PATCHFILES>& GetFileList() const { return m_fileList; }

protected:
	bool ShowDialog(CPatchDlg *pDlgPatch);

private:
	struct PatchWriteResult
	{
		int writeFileCount = 0;
		bool diffFailed = false;
		bool patchFileFailed = false;
		bool binaryFound = false;
	};

	PatchWriteResult WritePatchFile(const std::vector<PATCHFILES>& files,
		enum output_style outputStyle, bool appendHeader);
	void AddFilesToList(const String& sDir1, const String& sDir2, const DirItem* ent1, const DirItem* ent2, std::vector<PATCHFILES>* fileList);
	int GetItemsForPatchList(const PathContext& paths, const String subdir[], std::vector<PATCHFILES>* fileList);

private:
    std::vector<PATCHFILES> m_fileList; /**< List of files to patch. */
	CDiffWrapper m_diffWrapper; /**< DiffWrapper instance we use to create patch. */
	String m_sPatchFile; /**< Patch file path and filename. */
	bool m_bOpenToEditor; /**< Is patch file opened to external editor? */
	bool m_bCopyToClipbard; /**< Is patch file copied to clipboard? */
};
