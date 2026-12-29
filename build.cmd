@echo off
rem Builds build\S4Rebuild.dll and build\S4Rebuild.exe (32-bit) with zig's clang.
rem The sources are C++ compiled for the MSVC ABI (i686-pc-windows-msvc), like the game,
rem then linked with zig's MinGW tools (no Visual Studio or Windows SDK needed).
rem Needs "zig" on PATH, or the "ziglang" Python package (pip install ziglang).
rem Overrides: ZIG (command that runs zig), ZIGLIB (zig's lib folder), PYTHON (python with ziglang).
rem build.cmd        the product DLL (main\src only)
rem build.cmd test   the same plus the tests in main\test (S4R_TESTS, added per file by tools\compile.ps1; the main\src objects are shared with the product): the tests run from the game when
rem                  their env var is set (S4REBUILD_ENCTEST=1, ...); see tools\test\ for the scripts that run them
rem
rem Sections: :findTools, :setFlags, :compileGame, :compileDependencies, :linkDll, :buildLauncher (run in this order by :main).
setlocal
cd /d "%~dp0"
set TESTS=0
if /i "%~1"=="test" set TESTS=1

:main
call :findTools || exit /b 1
call :setFlags
call :compileGame || exit /b 1
call :compileDependencies || exit /b 1
call :linkDll || exit /b 1
call :buildLauncher || exit /b 1
del /q build\*.lib 2>nul
if "%TESTS%"=="0" call :keepSymbols
if "%TESTS%"=="1" (echo Built build\S4Rebuild.dll with the tests and build\S4Rebuild.exe) else (echo Built build\S4Rebuild.dll and build\S4Rebuild.exe)
exit /b 0

rem ---------------------------------------------------------------------------------------------------------------------
rem The DLL and its PDB of each commit are kept in build\symbols\<commit>, to resolve the addresses of a crash log later
rem (the log names the commit). A later build of the same commit replaces them.
:keepSymbols
for /f "tokens=3" %%H in ('findstr /c:"define S4R_COMMIT_HASH" build\generated\BuildInfo.generated.hpp') do set HASH=%%~H
if "%HASH%"=="" exit /b 0
if not exist build\symbols\%HASH% mkdir build\symbols\%HASH%
copy /y build\S4Rebuild.dll build\symbols\%HASH% >nul
copy /y build\*.pdb build\symbols\%HASH% >nul
exit /b 0

rem ---------------------------------------------------------------------------------------------------------------------
rem Python, zig and zig's lib folder (each can be preset in the environment)
:findTools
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
if not exist build\xml mkdir build\xml
exit /b 0

rem ---------------------------------------------------------------------------------------------------------------------
rem Compiler and linker flags
:setFlags
rem -Wno-unnecessary-virtual-specifier: a final class that introduces the slots of an original vtable declares them virtual
rem -Wno-invalid-offsetof: the layout asserts use offsetof on classes with virtual functions (not standard-layout);
rem the offsets are what the game uses, and the asserts still fail the build when they move.
set CXXFLAGS=--target=i686-pc-windows-msvc -std=c++17 -O2 -g0 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -Wno-microsoft-exception-spec -Wno-unnecessary-virtual-specifier ^
 -fexceptions -fcxx-exceptions -fno-rtti -nostdinc++ -fno-ms-compatibility -fms-extensions -D_X86_ -I main\src ^
 %S4R_DEFINES% -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"
rem The vendored Lua library (C): its own flags, warnings off; LUA_STATE_AT = the game's lua_state (README.S4R.md)
set LUADIR=dependencies\lua-3.2.1
set CXXFLAGS=%CXXFLAGS% -I %LUADIR%\include -I %LUADIR%\src
set CFLAGS=--target=i686-pc-windows-msvc -O2 -g0 -w -fno-ms-compatibility -fms-extensions -D_X86_ -DLUA_STATE_AT=0x00A340E4 -I %LUADIR%\include -I %LUADIR%\src ^
 -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"
rem win7: without a version zig builds libc++ for Windows 10, which imports functions Windows 7 lacks (GetSystemTimePreciseAsFileTime)
set LDFLAGS=-target x86-windows.win7-gnu
set XMLDIR=dependencies\advxmlparser-1.1.4
set XMLFLAGS=-target x86-windows.win7-gnu -std=c++11 -O2 -g0 -w -I %XMLDIR%\src -I main\src
set XMLOBJECTS=build\xml\Elements.o build\xml\Reader.o build\xml\Utils.o build\xml\Writer.o build\xml\AdvXmlBridge.o
rem miniaudio (engine\audio\Mixer.c), built for the GNU ABI as well; the launcher links it too (it tries the sound device)
set AUDIOOBJECTS=build\audio\Mixer.o
exit /b 0

rem ---------------------------------------------------------------------------------------------------------------------
rem The game code and Lua
:compileGame
rem every .cpp under main\src (and main\test with "build.cmd test"), several at a time: tools\compile.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File tools\compile.ps1 -Zig "%ZIG%" -Tests %TESTS% || exit /b 1
exit /b 0

rem ---------------------------------------------------------------------------------------------------------------------
rem The vendored AdvXMLParser with its C interface (main\src\io\xml\AdvXmlBridge.h; built for the GNU ABI with libc++) and
rem the sound output: tools\compile_dependencies.ps1, which keeps their objects outside the working tree
:compileDependencies
powershell -NoProfile -ExecutionPolicy Bypass -File tools\compile_dependencies.ps1 -Zig "%ZIG%" || exit /b 1
exit /b 0

rem ---------------------------------------------------------------------------------------------------------------------
rem S4Rebuild.dll; linked as C++ so libc++ (for the XML parser) comes along
rem its version resource (launcher\dll.rc) holds the commit; build\generated is written by tools\compile.ps1
:linkDll
rem the DLL's own imports from MSVCRT and MSVCP60 (main\imports\*.def, src\msvc6_imports.h)
%ZIG% dlltool -m i386 -d main\imports\msvcrt.def -l build\obj\msvcrt_game.lib || exit /b 1
%ZIG% dlltool -m i386 -d main\imports\msvcp60.def -l build\obj\msvcp60_game.lib || exit /b 1
%ZIG% rc /:auto-includes none /i build\generated /fo build\obj\dll.res launcher\dll.rc || exit /b 1
%ZIG% c++ %LDFLAGS% -shared -o build\S4Rebuild.dll @build\objs.rsp %XMLOBJECTS% %AUDIOOBJECTS% build\obj\dll.res build\obj\msvcrt_game.lib build\obj\msvcp60_game.lib ^
    -lversion -lwinmm -ladvapi32 -luser32 -lkernel32 -lgdi32 -lopengl32 -loleaut32 -lole32 || exit /b 1
exit /b %ERRORLEVEL%

rem ---------------------------------------------------------------------------------------------------------------------
rem S4Rebuild.exe, the launcher that injects the DLL
:buildLauncher
%ZIG% clang %CXXFLAGS% -c launcher\launcher.cpp -o build\obj\launcher.o || exit /b 1
rem the icon and version resource of S4Rebuild.exe (launcher\launcher.rc)
%ZIG% rc /:auto-includes none /i build\generated /fo build\obj\launcher.res launcher\launcher.rc || exit /b 1
%ZIG% cc %LDFLAGS% -Wl,--subsystem,windows -o build\S4Rebuild.exe build\obj\launcher.o build\obj\launcher.res %AUDIOOBJECTS% -luser32 -lkernel32 -lole32 || exit /b 1
exit /b 0
