@echo off
setlocal

echo ========================================
echo          Building ScriptHost
echo ========================================
echo.

REM ------------------------------------------------
REM 1. Project paths
REM ------------------------------------------------

set "PROJECT=%~dp0"
set "BUILD_DIR=%PROJECT%build"

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

REM ------------------------------------------------
REM 2. Locate Visual Studio Installer (vswhere)
REM ------------------------------------------------

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

if not exist "%VSWHERE%" (
    echo [ERROR] vswhere.exe not found.
    echo Install Visual Studio Build Tools.
    exit /b 1
)

REM ------------------------------------------------
REM 3. Locate Visual Studio Build Tools
REM ------------------------------------------------

set "VS_PATH="

for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "VS_PATH=%%I"
)

if not defined VS_PATH (
    echo [ERROR] Visual Studio C++ Build Tools not found.
    exit /b 1
)

set "VSDEVCMD=%VS_PATH%\Common7\Tools\VsDevCmd.bat"

if not exist "%VSDEVCMD%" (
    echo [ERROR] VsDevCmd.bat not found.
    exit /b 1
)

echo [OK] Visual Studio: %VS_PATH%

REM ------------------------------------------------
REM 4. Locate LLVM Clang
REM ------------------------------------------------

set "CLANG="

REM First, check PATH
for /f "delims=" %%I in ('where clang-cl.exe 2^>nul') do (
    if not defined CLANG set "CLANG=%%I"
)

REM Then, check standard installation directories
if not defined CLANG (
    if exist "%ProgramFiles%\LLVM\bin\clang-cl.exe" (
        set "CLANG=%ProgramFiles%\LLVM\bin\clang-cl.exe"
    )
)

if not defined CLANG (
    if exist "%ProgramFiles(x86)%\LLVM\bin\clang-cl.exe" (
        set "CLANG=%ProgramFiles(x86)%\LLVM\bin\clang-cl.exe"
    )
)

if not defined CLANG (
    echo [ERROR] LLVM clang-cl.exe not found.
    echo Install LLVM or add clang-cl.exe to PATH.
    exit /b 1
)

echo [OK] Clang: %CLANG%

REM ------------------------------------------------
REM 5. Initialize MSVC environment
REM ------------------------------------------------

echo.
echo [INFO] Initializing x64 build environment...

call "%VSDEVCMD%" -arch=x64

if errorlevel 1 (
    echo [ERROR] Failed to initialize Visual Studio environment.
    exit /b 1
)

REM ------------------------------------------------
REM 6. Check Windows SDK
REM ------------------------------------------------

if not defined WindowsSdkDir (
    echo [ERROR] WindowsSdkDir is not defined.
    exit /b 1
)

if not defined WindowsSDKVersion (
    echo [ERROR] WindowsSDKVersion is not defined.
    exit /b 1
)

if not exist "%WindowsSdkDir%Include\%WindowsSDKVersion%um\activscp.h" (
    echo [ERROR] Active Scripting SDK headers not found.
    exit /b 1
)

if not exist "%WindowsSdkDir%Lib\%WindowsSDKVersion%um\x64\Ole32.lib" (
    echo [ERROR] Windows SDK x64 libraries not found.
    exit /b 1
)

echo [OK] Windows SDK: %WindowsSDKVersion%

REM ------------------------------------------------
REM 7. Check linker
REM ------------------------------------------------

where link.exe >nul 2>&1

if errorlevel 1 (
    echo [ERROR] MSVC linker not found.
    exit /b 1
)

echo [OK] MSVC linker found.

REM ------------------------------------------------
REM 8. Compile project
REM ------------------------------------------------

echo.
echo [INFO] Compiling ScriptHost...

"%CLANG%" ^
    /nologo ^
    /TC ^
    /W4 ^
    /DCOBJMACROS ^
    /I"%PROJECT%include" ^
    /Fe:"%BUILD_DIR%\ScriptHost.exe" ^
    "%PROJECT%src\main.c" ^
    "%PROJECT%src\script_site.c" ^
    "%PROJECT%src\app_object.c" ^
    "%PROJECT%src\script_runner.c" ^
    /link Ole32.lib OleAut32.lib

if errorlevel 1 (
    echo.
    echo [ERROR] Build failed.
    exit /b 1
)

REM ------------------------------------------------
REM 9. Build completed
REM ------------------------------------------------

echo.
echo ========================================
echo [SUCCESS] ScriptHost built successfully!
echo Output: %BUILD_DIR%\ScriptHost.exe
echo ========================================

endlocal
exit /b 0
