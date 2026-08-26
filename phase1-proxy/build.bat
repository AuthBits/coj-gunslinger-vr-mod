@echo off
rem build.bat — build the Phase 1 winmm proxy (32-bit) on Windows.
rem NOTE: this file MUST have CRLF line endings (cmd.exe corrupts LF-only bats).
rem
rem Toolchain options (pick ONE, both supported):
rem   A) MinGW-w64 i686 gcc — e.g. via MSYS2:
rem        winget install MSYS2.MSYS2
rem        (in the MSYS2 shell)  pacman -S mingw-w64-i686-gcc
rem        then add C:\msys64\mingw32\bin to your PATH
rem   B) MSVC — Visual Studio Build Tools with the C++ workload,
rem        run this script from the "x86 Native Tools Command Prompt"
rem        (a 64-bit prompt builds the wrong bitness).
setlocal

set OUTDIR=%~dp0build
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

rem keep winmm.def in sync with export_list.inc when python is available
where python >nul 2>nul
if %errorlevel%==0 (
    python "%~dp0src\tools\gen_def.py" || exit /b 1
)
if not exist "%~dp0winmm.def" (
    echo [build] ERROR: no winmm.def and no python to generate it
    exit /b 1
)

where i686-w64-mingw32-gcc >nul 2>nul
if %errorlevel%==0 goto :mingw

where cl >nul 2>nul
if %errorlevel%==0 goto :msvc

echo [build] ERROR: no C compiler found.
echo [build]   neither i686-w64-mingw32-gcc nor cl is on PATH.
echo [build]   Install one (see the top of this file):
echo [build]     A) MSYS2 + mingw-w64-i686-gcc, add C:\msys64\mingw32\bin to PATH
echo [build]     B) VS Build Tools, then run this from the x86 Native Tools prompt
exit /b 1

:mingw
echo [build] using i686-w64-mingw32-gcc
i686-w64-mingw32-gcc -shared -O2 -Wall -Wextra -s -static ^
    -o "%OUTDIR%\winmm.dll" ^
    "%~dp0src\main.c" "%~dp0src\logger.c" "%~dp0src\config.c" "%~dp0winmm.def" ^
    -I"%~dp0src"
if %errorlevel% neq 0 goto :fail

:done
echo [build] OK: %OUTDIR%\winmm.dll
echo [build] verify 32-bit:  dumpbin /headers "%OUTDIR%\winmm.dll" | findstr machine
echo [build] (expect: machine 0x014c i386)
endlocal
exit /b 0

:msvc
echo [build] using cl (MSVC — must be an x86 Native Tools prompt for 32-bit)
cl /LD /O2 /W3 ^
    "%~dp0src\main.c" "%~dp0src\logger.c" "%~dp0src\config.c" "%~dp0winmm.def" ^
    /link /OUT:"%OUTDIR%\winmm.dll"
if %errorlevel% neq 0 goto :fail
goto :done

:fail
echo [build] FAILED
endlocal
exit /b 1
