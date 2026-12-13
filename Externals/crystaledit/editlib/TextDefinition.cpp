#include "pch.h"
#include "TextDefinition.h"
#include "utils/fpattern.h"
#include <string>
#include <algorithm>

namespace LangServices
{

std::array<TextDefinition, static_cast<size_t>(SRC_MAX_ENTRY)> m_SourceDefs =
{
	SRC_PLAIN, _T("Plain"), _T("txt;doc;diz"), false, SRCOPT_AUTOINDENT, /*4,*/ _T(""), _T(""), _T(""), (unsigned)-1,
	SRC_ABAP, _T("ABAP"), _T("abap"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI , /*2,*/ _T(""), _T(""), _T("'"), (unsigned)-1,
	SRC_ADA, _T("Ada"), _T("ads;adb"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*3,*/ _T(""), _T(""), _T("'"), (unsigned)-1,
	SRC_ASP, _T("ASP"), _T("asp;ascx"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T(""), _T(""), _T("'"), (unsigned)-1,
	SRC_AUTOIT, _T("AutoIt"), _T("au3"), false, SRCOPT_AUTOINDENT, /*4,*/ _T(""), _T(""), _T(";"), (unsigned)-1,
	SRC_BASIC, _T("Basic"), _T("bas;vb;vbs;frm;dsm;cls;ctl;pag;dsr"), false, SRCOPT_AUTOINDENT, /*4,*/ _T(""), _T(""), _T("\'"), (unsigned)-1,
	SRC_BATCH, _T("Batch"), _T("bat;btm;cmd"), false, SRCOPT_INSERTTABS | SRCOPT_AUTOINDENT, /*4,*/ _T(""), _T(""), _T("rem "), (unsigned)-1,
	SRC_C, _T("C"), _T("c;cc;cpp;cppm;ixx;cxx;h;hpp;hxx;hm;inl;rh;tlh;tli;xs"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_COBOL, _T("COBOL"), _T("cbl;cob;cpy;cpb;cobol"), false, SRCOPT_AUTOINDENT, /*4,*/ _T(""), _T(""), _T("*>"), (unsigned)-1,
	SRC_CSHARP, _T("C#"), _T("cs"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_CSS, _T("CSS"), _T("css"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T(""), (unsigned)-1,
	SRC_DCL, _T("DCL"), _T("dcl;dcc"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEGNU, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_DLANG, _T("D"), _T("d;di"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_FORTRAN, _T("Fortran"), _T("f;f90;f9p;fpp;for;f77"), false, SRCOPT_INSERTTABS | SRCOPT_AUTOINDENT, /*8,*/ _T(""), _T(""), _T("!"), (unsigned)-1,
	SRC_FSHARP, _T("F#"), _T("fs;fsx"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_FSHARP_SIGNATURE, _T("F#Signature"), _T("fsi"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_GO, _T("Go"), _T("go"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_HTML, _T("HTML"), _T("html;htm;shtml;ihtml;ssi;stm;stml;jsp"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("<!--"), _T("-->"), _T(""), (unsigned)-1,
	SRC_INI, _T("INI"), _T("ini;reg;vbp;isl"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEGNU | SRCOPT_EOLNUNIX, /*2,*/ _T(""), _T(""), _T(";"), (unsigned)-1,
	SRC_INNOSETUP, _T("InnoSetup"), _T("iss"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("{"), _T("}"), _T(";"), (unsigned)-1,
	SRC_INSTALLSHIELD, _T("InstallShield"), _T("rul"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_JAVA, _T("Java"), _T("java;jav"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_JAVASCRIPT, _T("JavaScript"), _T("js"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_JSON, _T("JSON"), _T("json"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_LISP, _T("AutoLISP"), _T("lsp;dsl"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T(";|"), _T("|;"), _T(";"), (unsigned)-1,
	SRC_LUA, _T("Lua"), _T("lua"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("--[["), _T("]]"), _T("--"), (unsigned)-1,
	SRC_MARKDOWN, _T("Markdown"), _T("md;markdown;mdown;mkd;mkdn"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("<!--"), _T("-->"), _T(""), (unsigned)-1,
	SRC_MATLAB, _T("MATLAB"), _T("m"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("%{"), _T("%}"), _T("%"), (unsigned)-1,
	SRC_NSIS, _T("NSIS"), _T("nsi;nsh"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T(";"), (unsigned)-1,
	SRC_PASCAL, _T("Pascal"), _T("pas"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("{"), _T("}"), _T(""), (unsigned)-1,
	SRC_PERL, _T("Perl"), _T("pl;pm;plx"), false, SRCOPT_AUTOINDENT | SRCOPT_EOLNUNIX, /*4,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
	SRC_PHP, _T("PHP"), _T("php;php3;php4;php5;phtml"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEGNU, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_PO, _T("PO"), _T("po;pot"), false, SRCOPT_AUTOINDENT | SRCOPT_EOLNUNIX, /*4,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
	SRC_POWERSHELL, _T("PowerShell"), _T("ps1;psm1;psd1"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
	SRC_PROPERTIES, _T("Properties"), _T("properties"), false, SRCOPT_AUTOINDENT | SRCOPT_EOLNUNIX, /*4,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
	SRC_PYTHON, _T("Python"), _T("py"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEGNU, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_REXX, _T("REXX"), _T("rex;rexx"), false, SRCOPT_AUTOINDENT, /*4,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_RSRC, _T("Resources"), _T("rc;dlg;r16;r32;rc2"), false, SRCOPT_AUTOINDENT, /*4,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_RTF, _T("RTF"), _T("rtf"), false, SRCOPT_AUTOINDENT, /*2,*/ _T(""), _T(""), _T(""), (unsigned)-1,
	SRC_RUBY, _T("Ruby"), _T("rb;rbw;rake;gemspec"), false, SRCOPT_AUTOINDENT | SRCOPT_EOLNUNIX, /*4,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
	SRC_RUST, _T("Rust"), _T("rs"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_SGML, _T("Sgml"), _T("sgml"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("<!--"), _T("-->"), _T(""), (unsigned)-1,
	SRC_SH, _T("Shell"), _T("sh;conf"), false, SRCOPT_INSERTTABS | SRCOPT_AUTOINDENT | SRCOPT_EOLNUNIX, /*4,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
	SRC_SIOD, _T("SIOD"), _T("scm"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEGNU, /*2,*/ _T(";|"), _T("|;"), _T(";"), (unsigned)-1,
	SRC_SMARTY, _T("Smarty"), _T("tpl"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEGNU, /*2,*/ _T("{*"), _T("*}"), _T(""), (unsigned)-1,
	SRC_SQL, _T("SQL"), _T("sql"), false, SRCOPT_AUTOINDENT, /*4,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_SQL_POSTGRESQL, _T("PostgreSQL"), _T(""), false, SRCOPT_AUTOINDENT, /*4,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_SQL_MYSQL, _T("MySQL"), _T(""), false, SRCOPT_AUTOINDENT, /*4,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_TCL, _T("TCL"), _T("tcl"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEGNU | SRCOPT_EOLNUNIX, /*2,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
	SRC_TEX, _T("TEX"), _T("tex;sty;clo;ltx;fd;dtx"), false, SRCOPT_AUTOINDENT, /*4,*/ _T(""), _T(""), _T("%"), (unsigned)-1,
	SRC_TOML, _T("TOML"), _T("toml"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
	SRC_TSX, _T("TypeScriptJSX"), _T("tsx"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_TYPESCRIPT, _T("TypeScript"), _T("ts"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_VERILOG, _T("Verilog"), _T("v;vh"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("/*"), _T("*/"), _T("//"), (unsigned)-1,
	SRC_VHDL, _T("VHDL"), _T("vhd;vhdl;vho"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T(""), _T(""), _T("--"), (unsigned)-1,
	SRC_XML, _T("XML"), _T("xml"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T("<!--"), _T("-->"), _T(""), (unsigned)-1,
	SRC_YAML, _T("YAML"), _T("yaml;yml"), false, SRCOPT_AUTOINDENT | SRCOPT_BRACEANSI, /*2,*/ _T(""), _T(""), _T("#"), (unsigned)-1,
};

//  Syntax type variations: types that share the extensions of their base type. A file the base type's
//  extensions match gets the variation chosen last (SetTextTypeVariation). Add rows to give a type variations.
static const struct
{
  LanguageId variation;
  LanguageId base;
} s_TextTypeVariations[] =
{
  { SRC_SQL_POSTGRESQL, SRC_SQL },
  { SRC_SQL_MYSQL, SRC_SQL },
};

//  Variation chosen last per base type, index of m_SourceDefs; -1 for none: the files get the base type itself
//  ("Auto Syntax"), see SetTextTypeVariation and ResetTextTypeVariation
static std::array<int, static_cast<size_t>(SRC_MAX_ENTRY)> s_nChosenVariation = []
{
  std::array<int, static_cast<size_t>(SRC_MAX_ENTRY)> chosen;
  chosen.fill(-1);
  return chosen;
}();

static int GetChosenTextTypeVariation(int index);

static bool
MatchType(const std::basic_string<tchar_t>& pattern, const tchar_t* lpszExt)
{
  std::basic_string<tchar_t> pattern2(pattern);
  std::basic_string<tchar_t> part;
  size_t pos, len = pattern2.length();

  while ((pos = pattern2.find(_T(';'))) != -1)
	{
	  part = pattern2.substr(0, pos);
	  if (!part.empty() && fpattern_isvalid(part.c_str()))
		{
		  if (fpattern_matchn(part.c_str(), lpszExt))
			{
			  return true;
			}
		}
	  len -= pos + 1;
	  pattern2 = pattern2.substr(pattern2.length() - len, len);
	}
  if (!pattern2.empty() && fpattern_isvalid(pattern2.c_str()))
	{
	  if (fpattern_matchn(pattern2.c_str(), lpszExt))
		{
		  return true;
		}
	}
  return false;
}

/**
 * @brief Get the text type for a file extension: the type whose extensions match, or the variation of it chosen
 * last (see SetTextTypeVariation).
 */
TextDefinition*
GetTextType(const tchar_t* pszExt)
{
  TextDefinition* def = GetBaseTextType(pszExt);
  return def ? &m_SourceDefs[GetChosenTextTypeVariation(static_cast<int>(def->type))] : nullptr;
}

/**
 * @brief Get the text type whose extensions match a file extension, before a variation is chosen (see GetTextType).
 */
TextDefinition*
GetBaseTextType(const tchar_t* pszExt)
{
  TextDefinition* def;
  std::basic_string<tchar_t> sExt = pszExt;

  def = &m_SourceDefs[1];
  std::transform(sExt.begin(), sExt.end(), sExt.begin(), tc::totlower);
  for (size_t i = 1; i < m_SourceDefs.size(); i++, def++)
	if (IsTextTypeAvailable(static_cast<int>(i)) && MatchType(def->exts, sExt.c_str()))
	  return def;

  // Check if the extension matches the text type "Plain" at the end.
  def = &m_SourceDefs[0];
  if (MatchType(def->exts, sExt.c_str()))
	return def;

  return nullptr;
}

/**
 * @brief Get the text type of the specified index.
 * @param [in] index Index of m_SourceDefs
 * @return the text type of the specified index.
 */
TextDefinition*
GetTextType(int index)
{
  if (index < 0 || index >= SRC_MAX_ENTRY)
	return nullptr;
  return &m_SourceDefs[index];
}

TextDefinition*
GetTextType(LanguageId type)
{
  int index = static_cast<int>(type);
  if (index < 0 || index >= SRC_MAX_ENTRY)
	return nullptr;
  return &m_SourceDefs[index];
}

/**
 * @brief Whether the text type of the specified index is offered in the syntax menu, the syntax options
 * and the extension lookup. The SQL dialect types exist only with USE_SQL_HASH_LINE_COMMENT.
 * @param [in] index Index of m_SourceDefs
 */
bool
IsTextTypeAvailable(int index)
{
  if (index < 0 || index >= SRC_MAX_ENTRY)
	return false;
#ifndef USE_SQL_HASH_LINE_COMMENT
  if (index == SRC_SQL_POSTGRESQL || index == SRC_SQL_MYSQL)
	return false;
#endif
  return true;
}

/**
 * @brief Base type of the variation group of a text type (s_TextTypeVariations): the base type for itself and for
 * its variations, -1 for a type without available variations (e.g. SQL without USE_SQL_HASH_LINE_COMMENT).
 * @param [in] index Index of m_SourceDefs
 */
int
GetTextTypeVariationBase(int index)
{
  if (!IsTextTypeAvailable(index))
	return -1;
  for (const auto& v : s_TextTypeVariations)
	if ((index == v.variation || index == v.base) && IsTextTypeAvailable(v.variation))
	  return v.base;
  return -1;
}

/**
 * @brief Use a text type variation for the files the extensions of its base type match.
 * Types without a variation group are ignored.
 * @param [in] index Index of m_SourceDefs
 */
void
SetTextTypeVariation(int index)
{
  const int base = GetTextTypeVariationBase(index);
  if (base >= 0)
	s_nChosenVariation[base] = index;
}

/**
 * @brief Forget the variation chosen for a base type: the files its extensions match get the base type again.
 * @param [in] base Index of m_SourceDefs
 */
void
ResetTextTypeVariation(int base)
{
  if (base >= 0 && base < SRC_MAX_ENTRY)
	s_nChosenVariation[base] = -1;
}

/**
 * @brief Whether a text type is the variation chosen for its base type (see SetTextTypeVariation).
 * @param [in] index Index of m_SourceDefs
 */
bool
IsChosenTextTypeVariation(int index)
{
  const int base = GetTextTypeVariationBase(index);
  return base >= 0 && s_nChosenVariation[base] == index;
}

/**
 * @brief The variation chosen last for a base type, otherwise the type itself.
 * @param [in] index Index of m_SourceDefs
 */
static int
GetChosenTextTypeVariation(int index)
{
  if (index < 0 || index >= SRC_MAX_ENTRY)
	return index;
  const int chosen = s_nChosenVariation[index];
  return (chosen >= 0 && GetTextTypeVariationBase(chosen) == index) ? chosen : index;
}

/**
 * @brief Set the extension settings for the specified index.
 * @param [in] index Index of m_SourceDefs
 * @param [in] exts Extension setting
 */
void
SetExtension(int index, const tchar_t* pszExts)
{
  if (index < 0 || index >= SRC_MAX_ENTRY)
	return;

  auto& def = m_SourceDefs[index];
  if (tc::tcscmp(def.exts, pszExts) == 0)
	return;
  if (def.extsIsDynamic)
	delete[] def.exts;
  const size_t size = tc::tcslen(pszExts) + 1;
  def.exts = new tchar_t[size];
  tc::tcslcpy(def.exts, size, pszExts);
  def.extsIsDynamic = true;
}

}
