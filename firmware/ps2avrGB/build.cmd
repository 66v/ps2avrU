@echo off
rem Build both ps2avrGB firmware variants (split and normal) with WinAVR-20100110.
rem
rem Usage:  build.cmd                 (hex files go to firmware\ps2avrGB\bin)
rem         build.cmd D:\out\fw       (hex files go to the given folder)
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
set "TOP=%~dp0..\.."

if "%WINAVR%"=="" set "WINAVR=C:\WinAVR-20100110"
if not exist "%WINAVR%\bin\avr-gcc.exe" (
    echo WinAVR not found: "%WINAVR%\bin\avr-gcc.exe"
    echo Install WinAVR-20100110, or set WINAVR to its folder.
    exit /b 1
)
set "PATH=%WINAVR%\bin;%WINAVR%\utils\bin;%PATH%"

set "OUT=%~1"
if "%OUT%"=="" set "OUT=%HERE%bin"
if not exist "%OUT%" mkdir "%OUT%" || exit /b 1

cd /d "%HERE%" || exit /b 1

call :build split "SPLIT=1" ps2avrGB_split_NKRO || goto :failed
call :build normal "" ps2avrGB_NKRO || goto :failed
call :clean
echo.
echo Built:
echo   %OUT%\ps2avrGB_split_NKRO.hex  (split keyboards)
echo   %OUT%\ps2avrGB_NKRO.hex        (normal boards: numpad, etc.)
exit /b 0

:failed
call :clean
exit /b 1

rem ---------------------------------------------------------------------------
rem :build <name> <make arguments> <output file name without .hex>
:build
call :clean
make %~2 ps2avrGB.hex > "%OUT%\build_%~1.log" 2>&1
if errorlevel 1 (
    echo [%~1] BUILD FAILED. See "%OUT%\build_%~1.log"
    exit /b 1
)
if not exist ps2avrGB.hex (
    echo [%~1] BUILD FAILED: ps2avrGB.hex was not made. See "%OUT%\build_%~1.log"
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
rem Call find/findstr by full path: WinAVR's utils\bin has a Unix "find" that comes first on PATH.
for /f %%w in ('%SystemRoot%\System32\findstr.exe /c:"warning:" "%OUT%\build_%~1.log" ^| %SystemRoot%\System32\find.exe /c /v ""') do set "WARN=%%w"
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
