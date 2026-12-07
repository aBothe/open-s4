@echo off
rem Builds build\S4Rebuild.dll and build\S4Rebuild.exe (32-bit) with zig's clang.
rem The sources are C++ compiled for the MSVC ABI (i686-pc-windows-msvc), like the game,
rem then linked with zig's MinGW tools (no Visual Studio or Windows SDK needed).
rem Needs "zig" on PATH, or the "ziglang" Python package (pip install ziglang).
rem Overrides: ZIG (command that runs zig), ZIGLIB (zig's lib folder), PYTHON (python with ziglang).
setlocal
cd /d "%~dp0"
if "%PYTHON%"=="" set PYTHON=python
if "%ZIG%"=="" (
    where zig >nul 2>nul && (set ZIG=zig) || (set ZIG=%PYTHON% -m ziglang)
)
if "%ZIGLIB%"=="" (
    if "%ZIG%"=="zig" (
        for %%Z in (zig.exe) do set ZIGLIB=%%~dp$PATH:Zlib
    ) else (
        for /f "delims=" %%D in ('%PYTHON% -c "import ziglang,os;print(os.path.dirname(ziglang.__file__))"') do set ZIGLIB=%%D\lib
    )
)
if not exist "%ZIGLIB%\libc\include\any-windows-any" (
    echo Cannot find zig's lib folder; set ZIGLIB. & exit /b 1
)
if not exist build\main\obj mkdir build\main\obj
if not exist build\obj mkdir build\obj

set CXXFLAGS=--target=i686-pc-windows-msvc -std=c++17 -O2 -g0 -Wall -Wextra -Wno-unused-parameter ^
 -fno-exceptions -fno-rtti -nostdinc++ -fno-ms-compatibility -fms-extensions -D_X86_ -I main\src ^
 -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"
set LDFLAGS=-target x86-windows-gnu

set OBJS=
rem sources by their path under main\src; the object of each is named after its file, so file names stay unique
for %%F in (dllmain winmain startup game\gamestate addons\addons game\states\mainmenu game\states\menustate ^
            game\states\singleplayer game\states\loadgame game\states\ingame game\states\gameinput game\gamerun game\ecosector game\textmsg game\endstatistic game\guiscreens game\gametype game\hjbmgr game\gamehost game\tracering game\objectlists game\states\gameview game\states\gameoptions game\logic resources\sound ^
            engine\render resources\gfxmanager game\gamesettings io\file io\mapfile game\savegame config\config runtime) do (
    %ZIG% clang %CXXFLAGS% -c main\src\%%F.cpp -o build\main\obj\%%~nF.o || exit /b 1
    call set OBJS=%%OBJS%% build\main\obj\%%~nF.o
)
%ZIG% cc %LDFLAGS% -shared -o build\S4Rebuild.dll %OBJS% ^
    -lversion -lwinmm -ladvapi32 -luser32 -lkernel32 || exit /b 1

%ZIG% clang %CXXFLAGS% -c launcher\launcher.cpp -o build\obj\launcher.o || exit /b 1
%ZIG% cc %LDFLAGS% -Wl,--subsystem,windows -o build\S4Rebuild.exe build\obj\launcher.o -luser32 -lkernel32 || exit /b 1

del /q build\*.pdb build\*.lib 2>nul
echo Built build\S4Rebuild.dll and build\S4Rebuild.exe
