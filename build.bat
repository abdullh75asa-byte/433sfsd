@echo off
setlocal enabledelayedexpansion
title Arya Native - Build
cd /d "%~dp0"

set "LOG=%~dp0build.log"
set "FAILED=0"

if exist "%LOG%" del /q "%LOG%"
call :log "=================================================="
call :log " Arya Native - Release Build"
call :log " %DATE% %TIME%"
call :log "=================================================="

echo ==================================================
echo   Arya Native  ^|  Release Build
echo ==================================================
echo.

rem ---------------- locate toolchain ----------------
call :find_cmake
if not defined CMAKE (
    echo [!] CMake was not found.
    call :log "[!] CMake not found on PATH or in common locations"
    call :try_install_cmake
    call :find_cmake
)

if not defined CMAKE goto fail

call :find_git
if not defined GIT (
    echo [!] Git was not found.
    call :log "[!] Git not found on PATH or in common locations"
    call :try_install_git
    call :find_git
)

if not defined GIT goto fail

call :find_msvc
if not defined VSDIR (
    where cl >nul 2>&1
    if errorlevel 1 (
        echo [!] No MSVC toolchain detected.
        call :log "[!] No MSVC toolchain detected"
        goto fail
    )
)

call :log "[i] cmake: %CMAKE%"
call :log "[i] git  : %GIT%"

rem ---------------- configure ----------------
echo [1/3] Fetching dependencies and configuring...
call :run "%CMAKE%" -B build -A x64 -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    call :log "[x] configure failed"
    goto fail
)

rem ---------------- build ----------------
echo.
echo [2/3] Compiling Release...
call :run "%CMAKE%" --build build --config Release --parallel
if errorlevel 1 (
    call :log "[x] compile failed"
    goto fail
)

rem ---------------- stage ----------------
echo.
echo [3/3] Staging output...

if not exist "dist" mkdir "dist"
if not exist "dist\natives" mkdir "dist\natives"

set "OK=0"
if exist "build\Release\arya.dll" (
    copy /y "build\Release\arya.dll" "dist\arya.dll" >nul
    set "OK=1"
) else if exist "build\arya.dll" (
    copy /y "build\arya.dll" "dist\arya.dll" >nul
    set "OK=1"
)

if exist "build\Release\AryaLauncher.exe" (
    copy /y "build\Release\AryaLauncher.exe" "dist\AryaLauncher.exe" >nul
) else if exist "build\AryaLauncher.exe" (
    copy /y "build\AryaLauncher.exe" "dist\AryaLauncher.exe" >nul
)

if "%OK%"=="0" (
    call :log "[x] build finished but arya.dll was not produced"
    goto fail
)

if not exist "dist\natives\README.txt" (
    echo Drop the FiveM natives *.json dumps in this folder.> "dist\natives\README.txt"
    echo The invoker resolves every native by name from these files.>> "dist\natives\README.txt"
)

call :log "[ok] staged into dist\"
echo.
echo ==================================================
echo   BUILD OK   -^>   dist\
echo.
echo   1. put the natives *.json dumps into dist\natives\
echo   2. run dist\AryaLauncher.exe
echo   3. start FiveM, press INSERT in game
echo.
echo   log: build.log
echo ==================================================
echo.
pause
exit /b 0

rem =================== helpers ===================

:find_cmake
set "CMAKE="
where cmake >nul 2>&1
if not errorlevel 1 (
    set "CMAKE=cmake"
    exit /b 0
)
for %%p in (
    "%ProgramFiles%\CMake\bin\cmake.exe"
    "%ProgramFiles(x86)%\CMake\bin\cmake.exe"
    "%LOCALAPPDATA%\Programs\CMake\bin\cmake.exe"
    "%ProgramData%\chocolatey\bin\cmake.exe"
) do if exist "%%~p" (
    set "CMAKE=%%~p"
    exit /b 0
)
exit /b 1

:find_git
set "GIT="
where git >nul 2>&1
if not errorlevel 1 (
    set "GIT=git"
    exit /b 0
)
for %%p in (
    "%ProgramFiles%\Git\cmd\git.exe"
    "%ProgramFiles(x86)%\Git\cmd\git.exe"
    "%LOCALAPPDATA%\Programs\Git\cmd\git.exe"
) do if exist "%%~p" (
    set "GIT=%%~p"
    exit /b 0
)
exit /b 1

:find_msvc
set "VSDIR="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 1
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
exit /b 0

:try_install_cmake
where winget >nul 2>&1
if errorlevel 1 (
    echo     CMake missing and winget unavailable.
    echo     Install manually: https://cmake.org/download/
    call :log "[!] winget unavailable - manual install required"
    exit /b 1
)
set /p "ANS=     Install CMake automatically via winget? [Y/N] "
if /i not "%ANS%"=="Y" exit /b 1
echo     installing CMake...
call :log "[i] winget install Kitware.CMake"
winget install --id Kitware.CMake -e --accept-source-agreements --accept-package-agreements >>"%LOG%" 2>&1
exit /b 0

:try_install_git
where winget >nul 2>&1
if errorlevel 1 exit /b 1
set /p "ANS2=     Install Git automatically via winget? [Y/N] "
if /i not "%ANS2%"=="Y" exit /b 1
echo     installing Git...
call :log "[i] winget install Git.Git"
winget install --id Git.Git -e --accept-source-agreements --accept-package-agreements >>"%LOG%" 2>&1
exit /b 0

:run
call :log "> %~1"
call %~1 >>"%LOG%" 2>&1
exit /b %errorlevel%

:log
echo %~1
echo %~1>>"%LOG%"
exit /b 0

:diag
call :log ""
call :log "----------- diagnostics -----------"
call :log "date       : %DATE% %TIME%"
call :log "user       : %USERNAME%"
call :log "cwd        : %CD%"
call :log "cmake      : %CMAKE%"
call :log "git        : %GIT%"
call :log "vsdir      : %VSDIR%"
call :log "arch       : %PROCESSOR_ARCHITECTURE%"
ver >>"%LOG%" 2>&1
call :log "PATH:"
echo %PATH%>>"%LOG%"
call :log ""
call :log "last 60 log lines:"
powershell -NoProfile -Command "Get-Content -LiteralPath '%LOG%' -Tail 60" >>"%LOG%" 2>&1
call :log "-----------------------------------"
exit /b 0

:fail
echo.
echo [x] Build failed. Opening build.log ...
call :diag
if exist "%LOG%" start "" notepad "%LOG%"
echo.
pause
exit /b 1