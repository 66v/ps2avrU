@echo off
rem Build both ps2avrGB firmware variants (split and normal) with WinAVR-20100110.
rem
rem Usage:  build.cmd                 (output goes to <repo>\dist\ps2avrGB-<version>)
rem         build.cmd D:\out\fw       (output goes to the given folder)
rem
rem Output (the version is read from version.h):
rem   dist\ps2avrGB-2.0.0\ps2avrGB_split_NKRO_2.0.0.hex   split keyboards
rem   dist\ps2avrGB-2.0.0\ps2avrGB_NKRO_2.0.0.hex         normal boards (numpad, etc.)
rem   dist\ps2avrGB-2.0.0.zip                             the same two files
rem   dist\logs\build_split.log, build_normal.log         compiler output of the last build
rem
rem WinAVR is looked up in this order:
rem   1. the WINAVR environment variable    (set WINAVR=D:\tools\WinAVR-20100110)
rem   2. C:\WinAVR-20100110                 (the installer's default folder)
rem Your own PATH is not changed; WinAVR is put in front of PATH only while this
rem script runs.
rem
rem Only the .hex target is built. "make clean" and the default target are not
rem used, because "make clean" deletes ps2avrGB.eep, which is tracked by git.
rem
rem Each build is checked against the flash limit: application code must end
rem below the dual action area at 0x6580 (25984 bytes).

setlocal EnableDelayedExpansion
set "LIMIT=25984"
set "HERE=%~dp0"
for %%I in ("%~dp0..\..") do set "TOP=%%~fI"
rem Call system tools by full path: WinAVR's utils\bin has Unix tools with the
rem same names (find, sort, tar) that come first on PATH while this script runs.
set "FINDSTR=%SystemRoot%\System32\findstr.exe"
set "FIND=%SystemRoot%\System32\find.exe"
set "TAR=%SystemRoot%\System32\tar.exe"

rem Version from version.h, e.g. "#define VERSION_MAJOR   1"
set "V_MAJOR=" & set "V_MINOR=" & set "V_PATCH="
for /f "tokens=3" %%v in ('%FINDSTR% /b /c:"#define VERSION_MAJOR" "%HERE%version.h"') do set "V_MAJOR=%%v"
for /f "tokens=3" %%v in ('%FINDSTR% /b /c:"#define VERSION_MINOR" "%HERE%version.h"') do set "V_MINOR=%%v"
for /f "tokens=3" %%v in ('%FINDSTR% /b /c:"#define VERSION_PATCH" "%HERE%version.h"') do set "V_PATCH=%%v"
if "%V_MAJOR%"=="" goto :noversion
if "%V_MINOR%"=="" goto :noversion
if "%V_PATCH%"=="" goto :noversion
set "VERSION=%V_MAJOR%.%V_MINOR%.%V_PATCH%"

if "%WINAVR%"=="" set "WINAVR=C:\WinAVR-20100110"
if not exist "%WINAVR%\bin\avr-gcc.exe" (
    echo WinAVR not found: "%WINAVR%\bin\avr-gcc.exe"
    echo Install WinAVR-20100110, or set WINAVR to its folder.
    exit /b 1
)
set "PATH=%WINAVR%\bin;%WINAVR%\utils\bin;%PATH%"

set "NAME=ps2avrGB-%VERSION%"
set "OUT=%~1"
set "ZIP="
if "%OUT%"=="" (
    set "OUT=%TOP%\dist\%NAME%"
    set "ZIP=%TOP%\dist\%NAME%.zip"
)
set "LOGS=%TOP%\dist\logs"
if not "%~1"=="" set "LOGS=%OUT%"

rem Start from an empty output folder so files of an earlier build do not stay behind.
if exist "%OUT%\*.hex" del /q "%OUT%\*.hex"
if defined ZIP if exist "%ZIP%" del /q "%ZIP%"
if not exist "%OUT%" mkdir "%OUT%" || exit /b 1
if not exist "%LOGS%" mkdir "%LOGS%" || exit /b 1

cd /d "%HERE%" || exit /b 1
echo Building ps2avrGB %VERSION%

call :build split "SPLIT=1" ps2avrGB_split_NKRO_%VERSION% || goto :failed
call :build normal "" ps2avrGB_NKRO_%VERSION% || goto :failed
call :clean

if defined ZIP (
    "%TAR%" -a -c -f "%ZIP%" -C "%TOP%\dist" "%NAME%" || goto :failed
)

echo.
echo Built ps2avrGB %VERSION%:
echo   %OUT%\ps2avrGB_split_NKRO_%VERSION%.hex  (split keyboards)
echo   %OUT%\ps2avrGB_NKRO_%VERSION%.hex        (normal boards: numpad, etc.)
if defined ZIP echo   %ZIP%
exit /b 0

:noversion
echo Could not read VERSION_MAJOR, VERSION_MINOR and VERSION_PATCH from "%HERE%version.h".
exit /b 1

:failed
call :clean
exit /b 1

rem ---------------------------------------------------------------------------
rem :build <name> <make arguments> <output file name without .hex>
:build
call :clean
make %~2 ps2avrGB.hex > "%LOGS%\build_%~1.log" 2>&1
if errorlevel 1 (
    echo [%~1] BUILD FAILED. See "%LOGS%\build_%~1.log"
    exit /b 1
)
if not exist ps2avrGB.hex (
    echo [%~1] BUILD FAILED: ps2avrGB.hex was not made. See "%LOGS%\build_%~1.log"
    exit /b 1
)
copy /y ps2avrGB.hex "%OUT%\%~3.hex" >nul || exit /b 1

rem avr-size prints a header line, then "text data bss dec hex filename".
set "FLASH="
for /f "skip=1 tokens=1,2" %%a in ('avr-size ps2avrGB.elf') do set /a FLASH=%%a+%%b
if "%FLASH%"=="" (
    echo [%~1] could not read the size of ps2avrGB.elf
    exit /b 1
)
set /a FREE=LIMIT-FLASH
set "WARN=0"
for /f %%w in ('%FINDSTR% /c:"warning:" "%LOGS%\build_%~1.log" ^| %FIND% /c /v ""') do set "WARN=%%w"
echo [%~1] ok  flash=%FLASH% bytes  (limit %LIMIT%, free %FREE%)  warnings=%WARN%
if %FLASH% GEQ %LIMIT% (
    echo [%~1] FLASH LIMIT EXCEEDED
    exit /b 1
)
exit /b 0

rem ---------------------------------------------------------------------------
rem Remove object files and build outputs, but keep ps2avrGB.eep.
:clean
del /s /q "%TOP%\source\*.o" "%TOP%\source\*.lst" >nul 2>nul
del /s /q "%HERE%*.o" "%HERE%*.lst" >nul 2>nul
del /q ps2avrGB.elf ps2avrGB.hex ps2avrGB.map ps2avrGB.bin ps2avrGB.cof >nul 2>nul
exit /b 0
