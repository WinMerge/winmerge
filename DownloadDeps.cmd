@echo off
setlocal
set path="%ProgramFiles%\7-zip";"%ProgramFiles(x86)%\7-zip";%path%
7z > NUL
if not %ERRORLEVEL% == 0 (
  echo 7-Zip is not installed
  goto :eof
)
@echo on

set downloadsdir=%~dp0\build\WinMergeDownloadDeps
set urls_destdirs=^
https://github.com/WinMerge/winmerge-manual/releases/latest/download/winmerge-manual.zip!Build\Manual\htmlhelp ^
https://github.com/WinMerge/winmerge/releases/download/ShellExtension-1.18.8.0/ShellExtension-1.18.8.0.zip!Build ^
https://github.com/WinMerge/winmerge/releases/download/Merge7z/Merge7z2605.0-x86.zip!Build\x86\Release ^
https://github.com/WinMerge/winmerge/releases/download/Merge7z/Merge7z2605.0-x64.zip!Build\X64\Release ^
https://github.com/WinMerge/winmerge/releases/download/Merge7z/Merge7z2605.0-ARM.zip!Build\ARM\Release ^
https://github.com/WinMerge/winmerge/releases/download/Merge7z/Merge7z2605.0-ARM64.zip!Build\ARM64\Release ^
https://github.com/WinMerge/frhed/releases/download/0.10904.2017/frhed-0.10904.2017.22-x86.zip!Build\x86\Release ^
https://github.com/WinMerge/frhed/releases/download/0.10904.2017/frhed-0.10904.2017.22-x64.zip!Build\x64\Release ^
https://github.com/WinMerge/frhed/releases/download/0.10904.2017/frhed-0.10904.2017.22-ARM.zip!Build\ARM\Release ^
https://github.com/WinMerge/frhed/releases/download/0.10904.2017/frhed-0.10904.2017.22-ARM64.zip!Build\ARM64\Release ^
https://github.com/WinMerge/winimerge/releases/download/v1.0.60/winimerge-1.0.60-x86.zip!Build\x86\Release ^
https://github.com/WinMerge/winimerge/releases/download/v1.0.60/winimerge-1.0.60-x64.zip!Build\x64\Release ^
https://github.com/WinMerge/winimerge/releases/download/v1.0.60/winimerge-1.0.60-ARM.zip!Build\ARM\Release ^
https://github.com/WinMerge/winimerge/releases/download/v1.0.60/winimerge-1.0.60-ARM64.zip!Build\ARM64\Release ^
https://github.com/WinMerge/winwebdiff/releases/download/v1.0.21/winwebdiff-1.0.21-x86.zip!Build\x86\Release ^
https://github.com/WinMerge/winwebdiff/releases/download/v1.0.21/winwebdiff-1.0.21-x64.zip!Build\x64\Release ^
https://github.com/WinMerge/winwebdiff/releases/download/v1.0.21/winwebdiff-1.0.21-ARM64.zip!Build\ARM64\Release ^
https://github.com/WinMerge/darkmodelib/releases/download/v0.77.1/darkmodelib-0.77.1-x86.zip!Build\x86\Release ^
https://github.com/WinMerge/darkmodelib/releases/download/v0.77.1/darkmodelib-0.77.1-x64.zip!Build\x64\Release ^
https://github.com/WinMerge/darkmodelib/releases/download/v0.77.1/darkmodelib-0.77.1-ARM64.zip!Build\ARM64\Release ^
https://github.com/WinMerge/tree-sitter-grammars/releases/download/v0.2.1/tree-sitter-grammars-0.2.1-x86.zip!Build\x86\Release ^
https://github.com/WinMerge/tree-sitter-grammars/releases/download/v0.2.1/tree-sitter-grammars-0.2.1-x64.zip!Build\X64\Release ^
https://github.com/WinMerge/tree-sitter-grammars/releases/download/v0.2.1/tree-sitter-grammars-0.2.1-ARM.zip!Build\ARM\Release ^
https://github.com/WinMerge/tree-sitter-grammars/releases/download/v0.2.1/tree-sitter-grammars-0.2.1-ARM64.zip!Build\ARM64\Release ^
https://github.com/htacg/tidy-html5/releases/download/5.4.0/tidy-5.4.0-w32-mt-XP.zip!Build\tidy-html5 ^
https://github.com/htacg/tidy-html5/releases/download/5.4.0/tidy-5.4.0-win64.zip!Build\tidy-html5 ^
https://github.com/htacg/tidy-html5/archive/refs/tags/5.4.0.zip!Build\tidy-html5 ^
https://github.com/jqlang/jq/releases/download/jq-1.8.1/jq-windows-i386.exe!Build\jq ^
https://github.com/jqlang/jq/releases/download/jq-1.8.1/jq-windows-amd64.exe!Build\jq ^
https://github.com/jqlang/jq/archive/refs/tags/jq-1.8.1.zip!Build\jq ^
https://github.com/WinMerge/cliphcat/releases/download/v0.3.0/cliphcat-0.3.0-exe.zip!Build\cliphcat_x86 ^
https://github.com/WinMerge/cliphcat/releases/download/v0.3.0/cliphcat-0.3.0-x64-exe.zip!Build\cliphcat_x64 ^
https://github.com/facebook/zstd/releases/download/v1.5.2/zstd-v1.5.2-win64.zip!Build\zstd ^
https://repo.msys2.org/mingw/mingw32/mingw-w64-i686-md4c-0.5.2-1-any.pkg.tar.zst!Build\md4c ^
https://repo.msys2.org/mingw/mingw64/mingw-w64-x86_64-md4c-0.5.2-1-any.pkg.tar.zst!Build\md4c ^
https://repo.msys2.org/msys/i686/msys2-runtime-3.3.6-16-i686.pkg.tar.zst!Build\msys2_x86 ^
https://repo.msys2.org/msys/i686/patch-2.7.6-3-i686.pkg.tar.zst!Build\msys2_x86 ^
https://repo.msys2.org/msys/i686/gcc-libs-13.3.0-1-i686.pkg.tar.zst!Build\msys2_x86 ^
https://repo.msys2.org/msys/x86_64/msys2-runtime-3.3-3.3.6-16-x86_64.pkg.tar.zst!Build\msys2_x64 ^
https://repo.msys2.org/msys/x86_64/patch-2.7.6-3-x86_64.pkg.tar.zst!Build\msys2_x64 ^
https://repo.msys2.org/msys/x86_64/lemon-3.46.1-1-x86_64.pkg.tar.zst!Build\msys2_x64 ^
https://repo.msys2.org/msys/x86_64/re2c-3.1-2-x86_64.pkg.tar.zst!Build\msys2_x64 ^
https://repo.msys2.org/msys/x86_64/gcc-libs-13.3.0-1-x86_64.pkg.tar.zst!Build\msys2_x64
pushd "%~dp0"
mkdir "%downloadsdir%" 2> NUL

for %%p in (%urls_destdirs%) do (
  for /F "tokens=1,2 delims=!" %%u in ("%%p") do (
    if not exist "%downloadsdir%\%%~nxu" (
      powershell -command "[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; Invoke-WebRequest %%u -Outfile '%downloadsdir%\%%~nxu'"
    )
    if "%%~xu" == ".zip" (
      7z x "%downloadsdir%\%%~nxu" -aoa -o%%v
    ) else (
      if "%%~xu" == ".xz" (
        7z x "%downloadsdir%\%%~nxu" -so | 7z x -aoa -si -ttar -o%%v
      ) else (
        mkdir %%v > NUL
        if "%%~xu" == ".zst" (
          Build\zstd\zstd-v1.5.2-win64\zstd.exe -dc "%downloadsdir%\%%~nxu" | tar xf - -C %%v
        ) else (
          copy "%downloadsdir%\%%~nxu" %%v
        )
      )
    )
  )
)

echo Copy msys2 files
mkdir Build\msys2\usr\bin 2> NUL
mkdir Build\msys2\usr\share 2> NUL
copy "Build\msys2_x64\usr\bin\re2c.exe" Build\msys2\usr\bin\
copy "Build\msys2_x64\usr\bin\lemon.exe" Build\msys2\usr\bin\
copy "Build\msys2_x64\usr\bin\msys-2.0.dll" Build\msys2\usr\bin\
copy "Build\msys2_x64\usr\bin\msys-gcc_s-seh-1.dll" Build\msys2\usr\bin\
copy "Build\msys2_x64\usr\bin\msys-stdc++-6.dll" Build\msys2\usr\bin\
xcopy /s /y Build\msys2_x64\usr\share\*.* Build\msys2\usr\share\

for %%i in (x86 x64 ARM ARM64) do (
  for %%j in (Release Debug Test) do (
    echo **** %%i %%j ****
    mkdir Build\%%i\%%j\Merge7z 2> NUL
    mkdir Build\%%i\%%j\WinIMerge 2> NUL
    mkdir Build\%%i\%%j\WinWebDiff 2> NUL
    mkdir Build\%%i\%%j\Frhed 2> NUL
    mkdir Build\%%i\%%j\darkmodelib 2> NUL
    mkdir Build\%%i\%%j\TreeSitterGrammars 2> NUL
    mkdir Build\%%i\%%j\Filters 2> NUL
    mkdir Build\%%i\%%j\ColorSchemes 2> NUL
    mkdir Build\%%i\%%j\MergePlugins 2> NUL
    mkdir Build\%%i\%%j\Commands\jq 2> NUL
    mkdir Build\%%i\%%j\Commands\cliphcat 2> NUL
    mkdir Build\%%i\%%j\Commands\tidy-html5 2> NUL
    mkdir Build\%%i\%%j\Commands\msys2\usr\bin 2> NUL
    mkdir Build\%%i\%%j\Commands\md4c 2> NUL
    mkdir Build\%%i\%%j\Resources 2> NUL
    if not "Build\%%i\Release" == "Build\%%i\%%j" (
      echo ** Merge7z
      xcopy /s/y Build\%%i\Release\Merge7z Build\%%i\%%j\Merge7z\
      echo ** Frhed
      xcopy /s/y Build\%%i\Release\Frhed Build\%%i\%%j\Frhed\
      echo ** WinIMerge
      copy Build\%%i\Release\WinIMerge\WinIMergeLib.dll Build\%%i\%%j\WinIMerge\ 2> NUL
      copy Build\%%i\Release\WinWebDiff\WinWebDiffLib.dll Build\%%i\%%j\WinWebDiff\ 2> NUL
      copy Build\%%i\Release\darkmodelib\darkmode.dll Build\%%i\%%j\darkmodelib\ 2> NUL
      copy Build\%%i\Release\TreeSitterGrammars\*.dll Build\%%i\%%j\TreeSitterGrammars\ 2> NUL
      copy Build\%%i\Release\TreeSitterGrammars\*.scm Build\%%i\%%j\TreeSitterGrammars\ 2> NUL
    )
    echo ** jq
    if "%%i" == "x64" (
      copy Build\jq\jq-windows-amd64.exe Build\%%i\%%j\Commands\jq\jq.exe
    ) else (
      copy Build\jq\jq-windows-i386.exe Build\%%i\%%j\Commands\jq\jq.exe
    )
    copy Build\jq\jq-jq-1.8.1\COPYING Build\%%i\%%j\Commands\jq\
    echo ** tidy-html5
    if "%%i" == "x64" (
      copy Build\tidy-html5\bin\tidy.* Build\%%i\%%j\Commands\tidy-html5\
    ) else (
      copy Build\tidy-html5\tidy-5.4.0-w32-mt-XP\bin\tidy.* Build\%%i\%%j\Commands\tidy-html5\
    )
    copy Build\tidy-html5\tidy-html5-5.4.0\README\LICENSE.md Build\%%i\%%j\Commands\tidy-html5\
    echo ** md4c
    if "%%i" == "x64" (
      copy Build\md4c\mingw64\bin\*.exe Build\%%i\%%j\Commands\md4c\
      copy Build\md4c\mingw64\bin\*.dll Build\%%i\%%j\Commands\md4c\
      copy Build\md4c\mingw64\share\licenses\md4c\LICENSE.md Build\%%i\%%j\Commands\md4c\
    ) else (
      copy Build\md4c\mingw32\bin\*.exe Build\%%i\%%j\Commands\md4c\
      copy Build\md4c\mingw32\bin\*.dll Build\%%i\%%j\Commands\md4c\
      copy Build\md4c\mingw32\share\licenses\md4c\LICENSE.md Build\%%i\%%j\Commands\md4c\
    )
    echo ** msys2
    if "%%i" == "x64" (
      copy "Build\msys2_x64\usr\bin\patch.exe" Build\%%i\%%j\Commands\msys2\usr\bin\
      copy "Build\msys2_x64\usr\bin\msys-2.0.dll" Build\%%i\%%j\Commands\msys2\usr\bin\
      copy "Build\msys2_x64\usr\bin\msys-gcc_s-1.dll" Build\%%i\%%j\Commands\msys2\usr\bin\
      xcopy /s /y Build\msys2_x64\usr\share\*.* Build\%%i\%%j\Commands\msys2\usr\share\
    ) else (
      copy "Build\msys2_x86\usr\bin\patch.exe" Build\%%i\%%j\Commands\msys2\usr\bin\
      copy "Build\msys2_x86\usr\bin\msys-2.0.dll" Build\%%i\%%j\Commands\msys2\usr\bin\
      copy "Build\msys2_x86\usr\bin\msys-gcc_s-1.dll" Build\%%i\%%j\Commands\msys2\usr\bin\
      xcopy /s /y Build\msys2_x86\usr\share\*.* Build\%%i\%%j\Commands\msys2\usr\share\
    )
    echo ** cliphcat
    if "%%i" == "x64" (
      copy Build\cliphcat_x64\cliphcat\cliphcat.exe Build\%%i\%%j\Commands\cliphcat\cliphcat.exe
      copy Build\cliphcat_x64\cliphcat\LICENSE Build\%%i\%%j\Commands\cliphcat\
    ) else (
      copy Build\cliphcat_x86\cliphcat\cliphcat.exe Build\%%i\%%j\Commands\cliphcat\cliphcat.exe
      copy Build\cliphcat_x86\cliphcat\LICENSE Build\%%i\%%j\Commands\cliphcat\
    )
    echo ** Commands
    xcopy /s/y Plugins\Commands Build\%%i\%%j\Commands
    echo ** Filters
    xcopy /s/y Filters Build\%%i\%%j\Filters\
    echo ** ColorSchemes
    xcopy /s/y ColorSchemes Build\%%i\%%j\ColorSchemes\
    echo ** Plugins
    xcopy /s/y Plugins\dlls\*.sct Build\%%i\%%j\MergePlugins\
    xcopy /s/y Plugins\Plugins.xml Build\%%i\%%j\MergePlugins\
    copy Plugins\dlls\%%i\*.dll Build\%%i\%%j\MergePlugins\
    echo ** ShellExtension
    xcopy /s/y Build\ShellExtension\WinMergeContextMenuPackage.msix Build\%%i\%%j
    echo ** Resources
    copy Src\res\splash.png Build\%%i\%%j\Resources\
  )
)

popd
