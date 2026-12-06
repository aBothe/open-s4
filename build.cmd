@echo off
rem Builds build\S4Rebuild.dll and build\S4Rebuild.exe (32-bit) with zig's clang.
rem Needs "zig" on PATH, or the "ziglang" Python package (pip install ziglang).
setlocal
cd /d "%~dp0"
set ZIG=zig
where zig >nul 2>nul || set ZIG=python -m ziglang
if not exist build mkdir build
set CFLAGS=-target x86-windows-gnu -O2 -g0 -Wall -Wextra -Wno-unused-parameter

%ZIG% cc %CFLAGS% -shared -o build\S4Rebuild.dll ^
    src\dllmain.c src\winmain.c src\startup.c src\gamestate.c src\addons.c src\mainmenu.c src\menustate.c src\config.c ^
    -lversion -lwinmm -ladvapi32 -luser32 -lkernel32 || exit /b 1

%ZIG% cc %CFLAGS% -Wl,--subsystem,windows -o build\S4Rebuild.exe launcher\launcher.c -luser32 -lkernel32 || exit /b 1

del /q build\*.pdb build\*.lib 2>nul
echo Built build\S4Rebuild.dll and build\S4Rebuild.exe
