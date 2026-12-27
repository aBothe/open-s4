@echo off
rem Builds build\S4Rebuild.dll and build\S4Rebuild.exe (32-bit) with zig's clang.
rem The sources are C++ compiled for the MSVC ABI (i686-pc-windows-msvc), like the game,
rem then linked with zig's MinGW tools (no Visual Studio or Windows SDK needed).
rem Needs "zig" on PATH, or the "ziglang" Python package (pip install ziglang).
rem Overrides: ZIG (command that runs zig), ZIGLIB (zig's lib folder), PYTHON (python with ziglang).
rem build.cmd        the product DLL (main\src only)
rem build.cmd test   the same plus the tests in main\test (S4R_TESTS, added per file by tools\compile.ps1; the main\src objects are shared with the product): the tests run from the game when
rem                  their env var is set (S4REBUILD_ENCTEST=1, ...); see tools\test\ for the scripts that run them
setlocal
cd /d "%~dp0"
set TESTS=0
if /i "%~1"=="test" set TESTS=1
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

rem -Wno-invalid-offsetof: the layout asserts use offsetof on classes with virtual functions (not standard-layout);
rem the offsets are what the game uses, and the asserts still fail the build when they move.
set CXXFLAGS=--target=i686-pc-windows-msvc -std=c++17 -O2 -g0 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -Wno-microsoft-exception-spec ^
 -fexceptions -fcxx-exceptions -fno-rtti -nostdinc++ -fno-ms-compatibility -fms-extensions -D_X86_ -I main\src ^
 %S4R_DEFINES% -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"
rem The vendored Lua library (C): its own flags, warnings off; LUA_STATE_AT = the game's lua_state (README.S4R.md)
set LUADIR=dependencies\lua-3.2.1
set CXXFLAGS=%CXXFLAGS% -I %LUADIR%\include -I %LUADIR%\src
set CFLAGS=--target=i686-pc-windows-msvc -O2 -g0 -w -fno-ms-compatibility -fms-extensions -D_X86_ -DLUA_STATE_AT=0x00A340E4 -I %LUADIR%\include -I %LUADIR%\src ^
 -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"
set LDFLAGS=-target x86-windows-gnu

rem every .cpp under main\src (and main\test with "build.cmd test"), several at a time: tools\compile.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\compile.ps1" -Zig "%ZIG%" -Tests %TESTS% || exit /b 1
%ZIG% cc %LDFLAGS% -shared -o build\S4Rebuild.dll @build\objs.rsp ^
    -lversion -lwinmm -ladvapi32 -luser32 -lkernel32 -lgdi32 -lopengl32 -loleaut32 || exit /b 1

%ZIG% clang %CXXFLAGS% -c launcher\launcher.cpp -o build\obj\launcher.o || exit /b 1
rem the icon of S4Rebuild.exe (launcher\launcher.rc, s4rebuild.ico)
%ZIG% rc /:auto-includes none /fo build\obj\launcher.res launcher\launcher.rc || exit /b 1
%ZIG% cc %LDFLAGS% -Wl,--subsystem,windows -o build\S4Rebuild.exe build\obj\launcher.o build\obj\launcher.res -luser32 -lkernel32 || exit /b 1

del /q build\*.pdb build\*.lib 2>nul
if "%TESTS%"=="1" (echo Built build\S4Rebuild.dll with the tests and build\S4Rebuild.exe) else (echo Built build\S4Rebuild.dll and build\S4Rebuild.exe)
