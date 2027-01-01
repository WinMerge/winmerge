# WinMerge 2.16.61 Beta Release Notes

* [About This Release](#about-this-release)
* [What Is New in 2.16.61 Beta?](#what-is-new-in-21661-beta)
* [Known issues](#known-issues)

January 2027

## About This Release

This is a WinMerge beta release which is meant for preview the current state of
WinMerge development. This release is not recommended for the production.

Please submit bug reports to our bug-tracker.

## What Is New in 2.16.61 Beta?

### General

* BugFix: Fix settings INI file corruption when it is read while being written
  (#2685, PR #3859)

* BugFix: Do not overwrite a compared file with the backup file
  (#2846, PR #3864)

* Use architecture-specific binaries for external commands to improve
  compatibility with environments where x86 applications cannot run. (PR #3805)

### Appearance

* Add an option to draw a hatch pattern on deleted (ghost) lines, also
  reflected in HTML reports. To hide the hatch pattern, clear the "Hatch
  deleted lines" checkbox on the Colors/Differences page in the Options
  window (PR #3810)

* Replace several selection combo boxes with segmented controls in the Select
  Files or Folders view and the Options dialog (PR #3867)

### File compare

* BugFix: Use the encoding declared in an XML or HTML file only when it fits
  the bytes of the file (PR #3800)

* BugFix: Fix comment filtering when lines have trailing whitespace
  (#3817, PR #3822)

* BugFix: Fix handling of "Don't ask again" when cancelling close (PR #3824)

* BugFix: Fix the last line of Mine being lost when opening a conflict file
  without EOL at the end (PR #3855)

* BugFix: Do not show the EOL style warning when one side is empty, and use the
  EOL style of the loaded file for the empty pane (#1702, PR #3856)

* BugFix: Fix the Replace button not updating when the "Replace in" scope
  changes (#2445, PR #3815)

* BugFix: Fix a temporary file rename error when unpacking URLs (PR #3869)

* BugFix: Fix binary comparison of files specified by URL (PR #3870)

* BugFix: Preserve changes when cancelling a hex edit save after a plugin
  failure, and remove temporary files when the save fails (PR #3879, PR #3883)

* Highlight the double-clicked word, and add a Mark All split button to the
  Find dialog (PR #3706, PR #3826)

* Scroll to the first pending merge difference in the Merge Result pane
  (PR #3773)

* Show the inline difference position in the status bar, and skip ignored
  differences when navigating with F4/Shift+F4 (PR #3835)

### Syntax highlighting

* Allow selecting the syntax highlighting directly from the status bar, per
  pane and in the Merge Result pane (PR #3674, PR #3755)

* Add SQL dialect support for SQL syntax highlighting (PR #3675, PR #3770)

* Add COBOL (free format) syntax highlighting (PR #3787)

* Improve F# syntax highlighting without Tree-sitter (PR #3803)

### Table compare

* BugFix: Preserve the current table properties when changing a file in Table
  mode, so that the Table dialog does not appear again (PR #3858)

### Image compare

* BugFix: Keep delete and paste operations within the displayed image when it
  is rotated (winmerge/winimerge PR #45)

* BugFix: Fix copying image differences in three-way comparisons with inserted
  or deleted lines (winmerge/winimerge PR #46)

* BugFix: Fix a crash when closing the image compare window (PR #3880)

* Add options to match image sizes using nearest-neighbor or smooth
  interpolation (winmerge/winimerge PR #49, PR #50)

* Improve the performance of refreshing and drawing image differences
  (winmerge/winimerge PR #47)

* Move the active image pane with the arrow keys (winmerge/winimerge PR #51)

### Folder compare

* BugFix: Fix the selection not following items when changing the sort order
  (#2625, PR #3807)

### Select files or folders dialog

* BugFix: Fix an issue where the whitespace and line break ignore options did
  not work as expected (#3860)

* Add tabs to select the comparison type (PR #3862)

* Simplify window sizing of the Open view (PR #3861)

### Header bar

* BugFix: Copy Full Path and Copy Filename now use the real path instead of the
  custom caption (#3757, PR #3791, PR #3795)

* BugFix: "Select File/Folder..." now starts in the folder of the real path
  instead of the caption (PR #3806)

### Filter expressions

* BugFix: Treat "$1" and similar as plain text in the replacement string of
  replace() and replaceWithList() (PR #3857)

### Status bar

* BugFix: Fix the status bar height on high-DPI displays (PR #3769)

* Adjust the pane widths automatically (PR #3753)

* Show "UTF-16LE" instead of "ISO-10646-UCS-2" for codepage 1200 (PR #3801)

### Command line

* Add the `-displayfilter` (`-fd`) option to specify a display filter
  (PR #3764)

* Add the `-log` and `-loglevel` options to configure file logging (PR #3854)

### Patch generator

* Preserve the Prediffer and Aligner settings used in file comparisons when
  generating patch files (PR #3839)

* Save the "Append to existing file" setting (PR #3802)

### Project files

* BugFix: Fix hidden item names being split into multiple items when loading
  project files (#3816, PR #3818)

### Plugins

* BugFix: Fix a selected plugin replacing the last item of an existing pipeline
  instead of being appended (PR #3804)

* Add the Aligner plugin type (line-matching preprocessor) (PR #3777)

* Add the Ignore Accents, Ignore All Whitespace, Ignore Case, Ignore Numbers,
  and Avoid Matching Blank Lines plugins (PR #3777)

* Add MiniMax M4 effort settings to the AI editor plugin (PR #3808)

* Improve error handling and resource cleanup in the Microsoft Office unpacker
  plugins (PR #3863, PR #3875)

### Translations

* Translation updates:
  * Arabic (PR #3851)
  * Brazilian (PR #3766, PR #3809, PR #3830, PR #3836, PR #3874, PR #3884)
  * Chinese Simplified (PR #3765, PR #3838, PR #3868)
  * Chinese Traditional (PR #3772, PR #3844)
  * Dutch (PR #3812)
  * French (PR #3767, PR #3833, PR #3842, PR #3872)
  * German (PR #3763, PR #3811, PR #3840, PR #3866, PR #3871)
  * Hungarian (PR #3828)
  * Italian (PR #3759, PR #3832, PR #3848)
  * Japanese
  * Korean (PR #3768, PR #3831, PR #3849)
  * Lithuanian (PR #3758)
  * Portuguese (PR #3845)
  * Russian (PR #3846, PR #3847)
  * Spanish (PR #3843)
  * Turkish (PR #3761, PR #3827, PR #3829, PR #3837, PR #3865, PR #3873)

### Manual

* Report the translation status for localized ReadMe files (PR #3785)

### Internals

* Move Merge7z and ShellExtension to Git submodules (PR #3774, PR #3775)

* Refactor diff result handling for patch generation (PR #3850)

* Build WinMerge with a read-only GitHub token and fixed action versions
  (PR #3876)


## Known issues

* Suggestion to make the result of image comparison more reliable (#1391)
* Crashes when comparing large files (#325)
* Very slow to compare significantly different directories (#322)
* Vertical scrollbar breaks after pasting text (#296)