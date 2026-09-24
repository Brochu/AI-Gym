@echo off
setlocal

rem Usage: build.bat [debug|release]   (defaults to debug)

set "ROOT=%~dp0"
set "SDL_DIR=%ROOT%libs\SDL3-3.4.0"
set "IMGUI_DIR=%ROOT%libs\imgui-1.92.5"

set "CONFIG=debug"
if /I "%~1"=="release" set "CONFIG=release"
set "OUT_DIR=%ROOT%build\%CONFIG%"

where cl >nul 2>nul
if not errorlevel 1 goto compiler_ready
rem vcvars64.bat also calls vswhere by name, so it has to be on PATH.
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
for /f "usebackq delims=" %%i in (`vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_DIR=%%i"
if not defined VS_DIR (
    echo Could not find a Visual Studio install with the C++ x64 tools.
    exit /b 1
)
call "%VS_DIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
:compiler_ready

set COMPILE_FLAGS=/nologo /std:c++17 /W4 /EHsc /GR- /FC /Zi /I"%SDL_DIR%" /I"%IMGUI_DIR%"
set LINK_FLAGS=/INCREMENTAL:NO /DEBUG /LIBPATH:"%SDL_DIR%" SDL3.lib imgui.lib
if "%CONFIG%"=="release" (
    set COMPILE_FLAGS=%COMPILE_FLAGS% /O2 /MT /DNDEBUG
    set LINK_FLAGS=%LINK_FLAGS% /SUBSYSTEM:WINDOWS /OPT:REF
) else (
    set COMPILE_FLAGS=%COMPILE_FLAGS% /Od /MTd
    set LINK_FLAGS=%LINK_FLAGS% /SUBSYSTEM:CONSOLE
)

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"
pushd "%OUT_DIR%"

rem imgui only changes when the library is updated: delete build\ to rebuild it.
if exist imgui.lib goto imgui_ready
cl %COMPILE_FLAGS% /c "%ROOT%src\unity_build_imgui.cpp" /Fo:imgui.obj || goto build_failed
lib /nologo /OUT:imgui.lib imgui.obj || goto build_failed
:imgui_ready

cl %COMPILE_FLAGS% "%ROOT%src\unity_build.cpp" /Fe:boids.exe /link %LINK_FLAGS% || goto build_failed
popd

copy /Y "%SDL_DIR%\SDL3.dll" "%OUT_DIR%" >nul
echo Built %OUT_DIR%\boids.exe
exit /b 0

:build_failed
popd
exit /b 1
