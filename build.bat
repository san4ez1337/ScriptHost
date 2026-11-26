@echo off
setlocal

set "VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat"
set "CLANG=C:\Program Files\LLVM\bin\clang-cl.exe"

if not exist "%VSDEVCMD%" (
    echo [ERROR] Visual Studio Build Tools not found.
    exit /b 1
)

if not exist "%CLANG%" (
    echo [ERROR] Clang not found.
    exit /b 1
)

call "%VSDEVCMD%" -arch=x64

if errorlevel 1 exit /b 1

set "PROJECT=%~dp0"

if not exist "%PROJECT%build" mkdir "%PROJECT%build"

"%CLANG%" ^
    /nologo ^
    /TC ^
    /W4 ^
    /DCOBJMACROS ^
    /I"%PROJECT%include" ^
    /Fe:"%PROJECT%build\ScriptHost.exe" ^
    "%PROJECT%src\main.c" ^
    "%PROJECT%src\script_site.c" ^
    "%PROJECT%src\script_runner.c" ^
    /link Ole32.lib OleAut32.lib

if errorlevel 1 (
    echo [ERROR] Build failed.
    exit /b 1
)

echo [SUCCESS] Build completed.

endlocal