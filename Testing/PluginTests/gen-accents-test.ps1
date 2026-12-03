# gen-accents-test.ps1  (works with Windows PowerShell 5.1 and PowerShell 7)
#
# Generates test files for the IgnoreAccents plugin, whose pipeline is:
#   normalizeUnicode(
#     regexReplace(normalizeUnicode(Line, "NFD"), "(\p{Latin}|\p{Greek})\K\p{M}+", ""),
#     "NFC")
# That is: decompose, remove combining marks ONLY when they follow a Latin or
# Greek letter, then recompose.
#
# For every pair, "=" means the line must be identical after IgnoreAccents,
# and "!=" means it must still be reported as a difference.
# expected_*.txt lists "<line number in file>, <expected>, <note>" for each pair.
$ErrorActionPreference = 'Stop'
try { [Text.Encoding]::RegisterProvider([Text.CodePagesEncodingProvider]::Instance) } catch {}

# Expand "{E9}" -> U+00E9, "{1F600}" -> U+1F600 (keeps this script ASCII-only)
function U([string]$s) {
    [regex]::Replace($s, '\{([0-9A-Fa-f]{2,6})\}', { param($m)
        [char]::ConvertFromUtf32([Convert]::ToInt32($m.Groups[1].Value, 16)) })
}

# Left, Right, Expected, Note
$pairs = @(
  # --- Latin: accents are removed -------------------------------------------
  @('caf{E9}',               'cafe',              '=',  'precomposed'),
  @('cafe{301}',             'cafe',              '=',  'decomposed combining mark'),
  @('caf{E9}',               'cafe{301}',         '=',  'precomposed vs decomposed'),
  @('S{E3}o Tom{E9}',        'Sao Tome',          '=',  'multiple accents'),
  @('{C5}ngstr{F6}m',        'Angstrom',          '=',  'multiple accents'),
  @('Vi{1EC7}t Nam',         'Viet Nam',          '=',  'two marks on one letter'),
  @('a{301}{323}',           'a',                 '=',  'two combining marks in a row'),
  @('{1F600}{E9}',           '{1F600}e',          '=',  'surrogate pair before the letter'),
  # --- Greek: accents are removed -------------------------------------------
  @('{3AC}',                 '{3B1}',             '=',  'Greek small alpha with tonos'),
  @('{3A9}{301}',            '{3A9}',             '=',  'Greek capital omega with combining acute'),
  # --- Ordinary differences must remain ---------------------------------------
  @('Caf{E9}',               'cafe',              '!=', 'case is preserved'),
  @('cafe',                  'cafes',             '!=', 'ordinary difference'),
  @('{F8}',                  'o',                 '!=', 'o-slash has no decomposition'),
  @('{142}',                 'l',                 '!=', 'l-stroke has no decomposition'),
  # --- Marks after non-Latin/Greek characters are NOT removed -----------------
  @('{439}',                 '{438}',             '!=', 'Cyrillic (not Latin/Greek): breve is kept'),
  @('{304C}',                '{304B}',            '!=', 'Hiragana dakuten is kept'),
  @('{30D1}',                '{30CF}',            '!=', 'Katakana handakuten is kept'),
  @('{928}{93F}',            '{928}',             '!=', 'Devanagari vowel sign is kept'),
  @('{5D0}{5B0}',            '{5D0}',             '!=', 'Hebrew point is kept'),
  @('1{301}',                '1',                 '!=', 'mark after a digit is kept'),
  @('a {301}',               'a ',                '!=', 'mark after a space is kept'),
  @('{301}abc',              'abc',               '!=', 'lone combining mark at line start is kept'),
  # --- Hangul: unchanged by the pipeline --------------------------------------
  @('{D55C}{AE00}',          '{D55C}{AE00}',      '=',  'identical Hangul'),
  @('{D55C}{AE00}',          '{D558}{AE00}',      '!=', 'real Hangul difference'),
  @('{1112}{1161}{11AB}',    '{D55C}',            '=',  'jamo vs syllable (final NFC recomposes)')
)

# Pair i is written to line 2*i+1 of each file (a separator line follows it
# so that difference blocks do not merge).
function Build([int]$idx, $set) {
    $lines = foreach ($p in $set) { (U $p[$idx]); '-----' }
    ($lines -join "`r`n") + "`r`n"
}

function WriteExpected([string]$path, $set) {
    $out = New-Object 'Collections.Generic.List[string]'
    $n = 0
    foreach ($p in $set) {
        $out.Add(("{0}`t{1}`t{2}" -f (2 * $n + 1), $p[2], $p[3]))
        $n++
    }
    [IO.File]::WriteAllLines($path, $out, (New-Object Text.UTF8Encoding($false)))
}

# True if both texts of the pair survive a round trip in the given legacy encoding
function CanEncode($enc, $pair) {
    try {
        foreach ($i in 0, 1) {
            $t = U $pair[$i]
            if ($enc.GetString($enc.GetBytes($t)) -ne $t) { return $false }
        }
        return $true
    } catch { return $false }
}

$strict1252 = [Text.Encoding]::GetEncoding(1252, (New-Object Text.EncoderExceptionFallback), (New-Object Text.DecoderExceptionFallback))
$strict932  = [Text.Encoding]::GetEncoding(932,  (New-Object Text.EncoderExceptionFallback), (New-Object Text.DecoderExceptionFallback))

$all   = @($pairs)
$latin = @($pairs | Where-Object { CanEncode $strict1252 $_ })   # representable in CP1252
$sjis  = @($pairs | Where-Object { CanEncode $strict932  $_ })   # representable in Shift-JIS

$encs = [ordered]@{
  'utf8'    = New-Object Text.UTF8Encoding($false)
  'utf8bom' = New-Object Text.UTF8Encoding($true)
  'utf16le' = New-Object Text.UnicodeEncoding($false, $true)
  'utf16be' = New-Object Text.UnicodeEncoding($true,  $true)
}
$dir = Join-Path $PSScriptRoot 'accents-test'
New-Item -ItemType Directory -Force $dir | Out-Null

# Unicode encodings
foreach ($name in $encs.Keys) {
  [IO.File]::WriteAllText("$dir\left_$name.txt",  (Build 0 $all), $encs[$name])
  [IO.File]::WriteAllText("$dir\right_$name.txt", (Build 1 $all), $encs[$name])
}
WriteExpected "$dir\expected_all.txt" $all

# Legacy code pages (subsets that the code page can represent)
$cp1252 = [Text.Encoding]::GetEncoding(1252)
$cp932  = [Text.Encoding]::GetEncoding(932)
[IO.File]::WriteAllText("$dir\left_cp1252.txt",  (Build 0 $latin), $cp1252)
[IO.File]::WriteAllText("$dir\right_cp1252.txt", (Build 1 $latin), $cp1252)
WriteExpected "$dir\expected_cp1252.txt" $latin
[IO.File]::WriteAllText("$dir\left_sjis.txt",    (Build 0 $sjis),  $cp932)
[IO.File]::WriteAllText("$dir\right_sjis.txt",   (Build 1 $sjis),  $cp932)
WriteExpected "$dir\expected_sjis.txt" $sjis

# Edge cases: no trailing EOL (expected "="), empty file
[IO.File]::WriteAllText("$dir\left_noeol.txt",  (U 'caf{E9}'), $encs['utf8'])
[IO.File]::WriteAllText("$dir\right_noeol.txt", 'cafe',        $encs['utf8'])
[IO.File]::WriteAllText("$dir\empty.txt", '', $encs['utf8'])

# Performance test: repeat all pairs many times (adjust the count to change the size)
$chunkL = (Build 0 $all); $chunkR = (Build 1 $all)
$sbL = New-Object Text.StringBuilder; $sbR = New-Object Text.StringBuilder
1..20000 | ForEach-Object { [void]$sbL.Append($chunkL); [void]$sbR.Append($chunkR) }
[IO.File]::WriteAllText("$dir\left_big.txt",  $sbL.ToString(), $encs['utf8'])
[IO.File]::WriteAllText("$dir\right_big.txt", $sbR.ToString(), $encs['utf8'])

"Done: $dir  (all=$($all.Count), cp1252=$($latin.Count), sjis=$($sjis.Count))"