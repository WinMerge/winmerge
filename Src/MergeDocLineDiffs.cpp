/** 
 * @file  MergeDocLineDiffs.cpp
 *
 * @brief Implementation file for word diff highlighting (F4) for merge edit & detail views
 *
 */

#include "StdAfx.h"
#include "MergeDoc.h"
#include <vector>
#include <memory>
#include "MergeEditView.h"
#include "stringdiffs.h"
#include "UnicodeString.h"
#include "SubstitutionFiltersList.h"
#include "Merge.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

using std::vector;

/**
 * @brief Display the line/word difference highlight in edit view
 */
static void
HighlightDiffRect(CMergeEditView * pView, const std::pair<CEPoint, CEPoint> & rc)
{
	if (rc.first.y == -1)
	{
		// Should we remove existing selection ?
	}
	else
	{
		// select the area
		// with anchor at left and caret at right
		// this seems to be conventional behavior in Windows editors
		pView->SelectArea(rc.first, rc.second);
		pView->SetCursorPos(rc.second);
		pView->SetNewAnchor(rc.first);
		// try to ensure that selected area is visible
		pView->EnsureVisible(rc.first, rc.second);
	}
}

/**
 * @brief Highlight difference in current line (left & right panes)
 */
void CMergeDoc::Showlinediff(CMergeEditView *pView, bool bReversed)
{
	std::pair<CEPoint, CEPoint> rc[3];

	const auto& newWordDiff = Computelinediff(pView, rc, bReversed);

	if (std::all_of(rc, rc + m_nBuffers, [](auto& rc) { return rc.first.y == -1; }))
	{
		m_CurWordDiff = newWordDiff;
		String caption = _("Line difference");
		String msg = _("No differences found to select");
		MessageBox(pView->GetSafeHwnd(), msg.c_str(), caption.c_str(), MB_OK);
		return;
	}

	const int nNewDiff = newWordDiff.nDiff;
	if (nNewDiff != -1 && nNewDiff != GetCurrentDiff())
		pView->SelectDiff(nNewDiff, true, false);

	m_CurWordDiff = newWordDiff;

	// Actually display selection areas on screen in both edit panels
	for (int nBuffer = 0; nBuffer < m_nBuffers; nBuffer++)
		HighlightDiffRect(m_pView[pView->m_nThisGroup][nBuffer], rc[nBuffer]);
}

void CMergeDoc::AddToSubstitutionFilters(CMergeEditView* pView, bool bReversed)
{
	if (m_nBuffers != 2)
		return; /// Not clear what to do for a 3-way merge

	std::pair<CEPoint, CEPoint> rc[3];

	Computelinediff(pView, rc, bReversed);

	if (std::all_of(rc, rc + m_nBuffers, [](auto& rc) { return rc.first.y == -1; }))
	{
		String caption = _("Line difference");
		String msg = _("No differences found to add as substitution filter");
		MessageBox(pView->GetSafeHwnd(), msg.c_str(), caption.c_str(), MB_OK);
		return;
	}

	// Actually display selection areas on screen in both edit panels
	String selectedText[3];
	for (int nBuffer = 0; nBuffer < m_nBuffers; nBuffer++)
	{
		HighlightDiffRect(m_pView[pView->m_nThisGroup][nBuffer], rc[nBuffer]);
		selectedText[nBuffer] = String(m_pView[pView->m_nThisGroup][nBuffer]->GetSelectedText());
	}

	if (selectedText[0].empty())
	{
		return;
	}


	/// Check whether the pair is already registered with Substitution Filters
	SubstitutionFiltersList &SubstitutionFiltersList = *theApp.m_pSubstitutionFiltersList.get();
	for (int f = 0; f < SubstitutionFiltersList.GetCount(); f++)
	{
		String str0 = SubstitutionFiltersList.GetAt(f).pattern;
		String str1 = SubstitutionFiltersList.GetAt(f).replacement;
		if ( str0 == selectedText[0] && str1 == selectedText[1])
		{
			String caption = _("The pair is already in the Substitution Filters list");
			String msg = strutils::format(_T("\"%s\" <-> \"%s\""), selectedText[0], selectedText[1]);
			MessageBox(pView->GetSafeHwnd(), msg.c_str(), caption.c_str(), MB_OK);
			return; /// The substitution pair is already registered
		}
	}

	String caption = _("Add this change to Substitution Filters?");
	String msg = strutils::format(_T("\"%s\" <-> \"%s\""), selectedText[0], selectedText[1]);
	if (MessageBox(pView->GetSafeHwnd(), msg.c_str(), caption.c_str(), MB_YESNO) == IDYES)
	{
		SubstitutionFiltersList.Add(selectedText[0], selectedText[1], false, true, false, true);
		SubstitutionFiltersList.SetEnabled(true);
		SubstitutionFiltersList.SaveFilters();
		FlushAndRescan(true);
		//Rescan();
	}
	return;
}

static inline bool IsDiffPerLine(bool bTableEditing, const DIFFRANGE& cd)
{
	const int LineLimit = 20;
	return (bTableEditing || (cd.dend - cd.dbegin > LineLimit)) ? true : false;
}

/**
 * @brief Returns rectangles to highlight in both views (to show differences in line specified)
 */
CurrentWordDiff CMergeDoc::Computelinediff(CMergeEditView *pView, std::pair<CEPoint, CEPoint> rc[], bool bReversed)
{
	/*
	 * Algorithm overview:
	 * 1) Initialize output rectangles to "not found" for every buffer.
	 * 2) Validate prerequisites (diff list exists and document is in a comparable state).
	 * 3) Resolve the active selection line and map it to a diff range.
	 * 4) Build/locate word-level differences for the relevant line(s).
	 * 5) Convert the selected word-diff into highlight rectangles per visible buffer.
	 * 6) Return CurrentWordDiff metadata so callers can keep navigation state in sync.
	 *
	 * Notes:
	 * - rc[file].first.y == -1 is the sentinel for "no highlight in this pane".
	 * - Early returns intentionally preserve that sentinel state.
	 * - bReversed controls navigation direction when selecting the next/previous word diff.
	 */
	CurrentWordDiff result{ -1, static_cast<size_t>(-1), -1 };

	// Phase 1: initialize all output highlight rectangles to "not selected".
	int file;
	for (file = 0; file < m_nBuffers; file++)
		rc[file].first.y = -1;

	// Phase 2: guard conditions where line/word diff computation is not valid.
	const int nActivePane = pView->m_nThisPane;
	if (m_diffList.GetSize() == 0 || IsEditedAfterRescan())
		return result;

	// Phase 3: capture current selection and initialize working state.
	auto [ptStart, ptEnd] = pView->GetSelection();

	const int nLineCount = m_ptBuf[nActivePane]->GetLineCount();
	size_t nWordDiff = 0;
	DIFFRANGE di;
	vector<WordDiff> worddiffs;
	int nDiff = m_diffList.LineToDiff(ptStart.y);
	if (nDiff != -1 && !m_diffList.IsDiffSignificant(nDiff))
		nDiff = -1;
	if (nDiff != -1)
		worddiffs = GetWordDiffArrayInDiffBlock(nDiff);

	if (!worddiffs.empty())
	{
		bool bGoToNextWordDiff = true;
		if (EqualCurrentWordDiff(nActivePane, ptStart, ptEnd))
		{
			nWordDiff = m_CurWordDiff.nWordDiff;
		}
		else
		{
			if (!bReversed)
			{
				for (nWordDiff = 0; nWordDiff < worddiffs.size(); ++nWordDiff)
				{
					auto& worddiff = worddiffs[nWordDiff];
					if (worddiff.beginline[nActivePane] <= ptStart.y && ptStart.y <= worddiff.endline[nActivePane])
					{
						int begin = (worddiff.beginline[nActivePane] < ptStart.y) ? 0 : worddiff.begin[nActivePane];
						int end = (worddiff.endline[nActivePane] > ptStart.y) ? m_ptBuf[nActivePane]->GetLineLength(ptStart.y) : worddiff.end[nActivePane];
						if (ptStart.x <= begin || (begin <= ptStart.x && ptStart.x <= end))
						{
							bGoToNextWordDiff = false;
							break;
						}
					}
				}
			}
			else
			{
				for (nWordDiff = worddiffs.size() - 1; nWordDiff != static_cast<size_t>(-1); --nWordDiff)
				{
					auto& worddiff = worddiffs[nWordDiff];
					if (worddiff.beginline[nActivePane] <= ptStart.y && ptStart.y <= worddiff.endline[nActivePane])
					{
						int begin = (worddiff.beginline[nActivePane] < ptStart.y) ? 0 : worddiff.begin[nActivePane];
						int end = (worddiff.endline[nActivePane] > ptStart.y) ? m_ptBuf[nActivePane]->GetLineLength(ptStart.y) : worddiff.end[nActivePane];
						if (ptStart.x >= end || (begin <= ptStart.x && ptStart.x <= end))
						{
							bGoToNextWordDiff = false;
							break;
						}
					}
				}
			}
		}
		if (bGoToNextWordDiff)
		{
			if (!bReversed)
			{
				if (nWordDiff < worddiffs.size())
					++nWordDiff;

				if (nWordDiff == worddiffs.size())
				{
					m_diffList.GetDiff(nDiff, di);
					ptStart.y = di.dend;
					worddiffs.clear();
				}
			}
			else
			{
				if (nWordDiff == 0 || nWordDiff == static_cast<size_t>(-1))
				{
					m_diffList.GetDiff(nDiff, di);
					ptStart.y = di.dbegin;
					worddiffs.clear();
				}
				else
					--nWordDiff;
			}
		}
	}
	if (worddiffs.empty())
	{
		if (!bReversed)
		{
			nDiff = m_diffList.LineToDiff(ptStart.y);
			if (nDiff == -1 || !m_diffList.IsDiffSignificant(nDiff))
				nDiff = m_diffList.NextSignificantDiffFromLine(ptStart.y);
			else
				nDiff = m_diffList.NextSignificantDiff(nDiff);
			if (nDiff == -1)
				nDiff = m_diffList.FirstSignificantDiff();
			if (nDiff == -1)
				return result;
			m_diffList.GetDiff(nDiff, di);
			worddiffs = GetWordDiffArrayInDiffBlock(nDiff);
			nWordDiff = 0;
		}
		else
		{
			nDiff = m_diffList.LineToDiff(ptStart.y);
			if (nDiff == -1 || !m_diffList.IsDiffSignificant(nDiff))
				nDiff = m_diffList.PrevSignificantDiffFromLine(ptStart.y);
			else
				nDiff = m_diffList.PrevSignificantDiff(nDiff);
			if (nDiff == -1)
				nDiff = m_diffList.LastSignificantDiff();
			if (nDiff == -1)
				return result;
			m_diffList.GetDiff(nDiff, di);
			worddiffs = GetWordDiffArrayInDiffBlock(nDiff);
			nWordDiff = worddiffs.size() - 1;
		}
		if (worddiffs.empty())
		{
			for (file = 0; file < m_nBuffers; file++)
			{
				rc[file].first.x = 0;
				rc[file].first.y = di.dbegin;
				rc[file].second.x = 0;
				if (di.dbegin < nLineCount - 1)
					rc[file].second.y = di.dbegin + 1;
				else
					rc[file].second.y = di.dbegin;
			}
			nWordDiff = static_cast<size_t>(-1);
		}
	}

	if (nWordDiff != static_cast<size_t>(-1))
	{
		auto& worddiff = worddiffs[nWordDiff];
		for (file = 0; file < m_nBuffers; file++)
		{
			rc[file].first.x = worddiff.begin[file];
			rc[file].first.y = worddiff.beginline[file];
			rc[file].second.x = worddiff.end[file];
			rc[file].second.y = worddiff.endline[file];
		}
	}

	result.nPane = nActivePane;
	result.ptStart = rc[nActivePane].first;
	result.ptEnd = rc[nActivePane].second;
	result.nDiff = nDiff;
	result.nWordDiff = nWordDiff;
	result.nWordDiffCount = worddiffs.size();
	return result;
}

void CMergeDoc::ClearWordDiffCache(int nDiff/* = -1 */)
{
	if (nDiff == -1)
	{
		m_cacheWordDiffs.clear();
	}
	else
	{
		std::map<int, std::vector<WordDiff> >::iterator it = m_cacheWordDiffs.find(nDiff);
		if (it != m_cacheWordDiffs.end())
			m_cacheWordDiffs.erase(it);
	}
}

std::vector<WordDiff> CMergeDoc::GetWordDiffArrayInDiffBlock(int nDiff, bool ignoreDiffOptions/*=false*/)
{
	DIFFRANGE cd;
	m_diffList.GetDiff(nDiff, cd);

	bool diffPerLine = IsDiffPerLine(m_ptBuf[0]->GetTableEditing(), cd);
	if (!diffPerLine)
		return GetWordDiffArray(cd.dbegin, ignoreDiffOptions);

	std::vector<WordDiff> worddiffs;
	for (int nLine = cd.dbegin; nLine <= cd.dend; ++nLine)
	{
		std::vector<WordDiff> worddiffsPerLine = GetWordDiffArray(nLine, ignoreDiffOptions);
		worddiffs.insert(worddiffs.end(), worddiffsPerLine.begin(), worddiffsPerLine.end());
	}
	return worddiffs;
}

std::vector<WordDiff>
CMergeDoc::GetWordDiffArrayInRange(const int begin[3], const int end[3], bool ignoreDiffOptions/*=false*/, int pane1/*=-1*/, int pane2/*=-1*/)
{
	DIFFOPTIONS diffOptions = {0};
	m_diffWrapper.GetOptions(&diffOptions);
	String str[3];
	std::unique_ptr<int[]> nOffsets[3];
	std::vector<WordDiff> worddiffs;
	std::vector<int> panes;
	if (pane1 == -1 && pane2 == -1)
		panes = (m_nBuffers == 2) ? std::vector<int>{0, 1} : std::vector<int>{ 0, 1, 2 };
	else
		panes = std::vector<int>{ pane1, pane2 };
	for (size_t i = 0; i < panes.size(); ++i)
	{
		int file = panes[i];
		int nLineBegin = begin[file];
		int nLineEnd = end[file];
		if (nLineEnd >= m_ptBuf[file]->GetLineCount())
			return worddiffs;
		nOffsets[file].reset(new int[nLineEnd - nLineBegin + 1]);
		String strText;
		if (nLineBegin <= nLineEnd)
		{
			if (nLineBegin != nLineEnd || m_ptBuf[file]->GetLineLength(nLineEnd) > 0)
				m_ptBuf[file]->GetTextWithoutEmptys(nLineBegin, 0, nLineEnd, m_ptBuf[file]->GetLineLength(nLineEnd), strText, CRLFSTYLE::AUTOMATIC, false);
			strText += m_ptBuf[file]->GetLineEol(nLineEnd);
			nOffsets[file][0] = 0;
		}
		str[i] = std::move(strText);
		for (int nLine = nLineBegin; nLine < nLineEnd; nLine++)
			nOffsets[file][nLine-nLineBegin+1] = nOffsets[file][nLine-nLineBegin] + m_ptBuf[file]->GetFullLineLength(nLine);
	}

	// Options that affect comparison
	bool casitive = ignoreDiffOptions ? false : !diffOptions.bIgnoreCase;
	strdiff::EolCompareMode eolMode = diffOptions.bIgnoreLineBreaks ? strdiff::EOL_AS_SPACE :
		diffOptions.bIgnoreEol ? strdiff::EOL_IGNORE : strdiff::EOL_STRICT;
	bool eolSensitive = ignoreDiffOptions ? true : !diffOptions.bIgnoreEol;
	int xwhite = ignoreDiffOptions ? 0 : diffOptions.nIgnoreWhitespace;
	int breakType = GetBreakType(); // whitespace only or include punctuation
	bool byteColoring = GetByteColoringOption();

	// Make the call to stringdiffs, which does all the hard & tedious computations
	std::vector<strdiff::wdiff> wdiffs =
		strdiff::ComputeWordDiffs(static_cast<int>(panes.size()), str, casitive, eolMode, xwhite, diffOptions.bIgnoreNumbers, breakType, byteColoring);

	std::vector<strdiff::wdiff>::iterator it;
	for (it = wdiffs.begin(); it != wdiffs.end(); ++it)
	{
		WordDiff wd;
		for (size_t i = 0; i < panes.size(); ++i)
		{
			int file = panes[i];
			int nLineBegin = begin[file];
			int nLineEnd = end[file];
			int nLine;
			for (nLine = nLineBegin; nLine < nLineEnd; nLine++)
			{
				if (it->begin[i] == nOffsets[file][nLine-nLineBegin] || it->begin[i] < nOffsets[file][nLine-nLineBegin+1])
					break;
			}
			wd.beginline[i] = nLine;
			wd.begin[i] = it->begin[i] - nOffsets[file][nLine-nLineBegin];
			const int nLineCount = m_ptBuf[file]->GetLineCount();
			const int nLineLength1 = nLine < nLineCount ? m_ptBuf[file]->GetLineLength(nLine) : 0;
			if (nLineLength1 < wd.begin[i])
			{
				if (wd.beginline[i] < nLineCount - 1)
				{
					wd.begin[i] = 0;
					wd.beginline[i]++;
				}
				else
				{
					wd.begin[i] = nLineLength1;
				}
			}

			for (; nLine < nLineEnd; nLine++)
			{
				if (it->end[i] + 1 == nOffsets[file][nLine-nLineBegin] || it->end[i] + 1 < nOffsets[file][nLine-nLineBegin+1])
					break;
			}
			wd.endline[i] = nLine;
			wd.end[i] = it->end[i]  + 1 - nOffsets[file][nLine-nLineBegin];
			const int nLineLength2 = nLine < nLineCount ? m_ptBuf[file]->GetLineLength(nLine) : 0;
			if (nLineLength2 < wd.end[i])
			{
				if (wd.endline[i] < nLineCount - 1)
				{
					wd.end[i] = 0;
					wd.endline[i]++;
				}
				else
				{
					wd.end[i] = nLineLength2;
				}
			}
		}
		wd.op = it->op;

		worddiffs.push_back(wd);
	}
	return worddiffs;
}

/**
 * @brief Return array of differences in specified line
 * This is used by algorithm for line diff coloring
 * (Line diff coloring is distinct from the selection highlight code)
 */
std::vector<WordDiff> CMergeDoc::GetWordDiffArray(int nLineIndex, bool ignoreDiffOptions/*=false*/)
{
	int file;
	DIFFRANGE cd;
	std::vector<WordDiff> worddiffs;

	for (file = 0; file < m_nBuffers; file++)
	{
		if (nLineIndex >= m_ptBuf[file]->GetLineCount())
			return worddiffs;
	}

	int nDiff = m_diffList.LineToDiff(nLineIndex);
	if (nDiff == -1)
		return worddiffs;
	if (!ignoreDiffOptions)
	{
		std::map<int, std::vector<WordDiff> >::iterator itmap = m_cacheWordDiffs.find(nDiff);
		if (itmap != m_cacheWordDiffs.end())
		{
			worddiffs.resize((*itmap).second.size());
			std::copy((*itmap).second.begin(), (*itmap).second.end(), worddiffs.begin());
			return worddiffs;
		}
	}

	m_diffList.GetDiff(nDiff, cd);

	bool diffPerLine = IsDiffPerLine(m_ptBuf[0]->GetTableEditing(), cd);

	int nLineBegin[3]{}, nLineEnd[3]{};
	if (!diffPerLine)
	{
		for (int pane = 0; pane < m_nBuffers; ++pane)
		{
			nLineBegin[pane] = cd.dbegin;
			nLineEnd[pane] = cd.dend;
		}
	}
	else
	{
		for (int pane = 0; pane < m_nBuffers; ++pane)
		{
			nLineBegin[pane] = nLineEnd[pane] = nLineIndex;
		}
	}

	worddiffs = GetWordDiffArrayInRange(nLineBegin, nLineEnd, ignoreDiffOptions);

	if (!diffPerLine && !ignoreDiffOptions)
	{
		m_cacheWordDiffs[nDiff].resize(worddiffs.size());
		std::copy(worddiffs.begin(), worddiffs.end(), m_cacheWordDiffs[nDiff].begin());
	}

	return worddiffs;
}

