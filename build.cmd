@echo off
rem Builds build\S4Rebuild.exe (32-bit) with zig's clang.
rem The sources are C++ compiled for the MSVC ABI (i686-pc-windows-msvc), like the game,
rem then linked with zig's MinGW tools (no Visual Studio or Windows SDK needed).
rem Needs "zig" on PATH, or the "ziglang" Python package (pip install ziglang).
rem Overrides: ZIG (command that runs zig), ZIGLIB (zig's lib folder), PYTHON (python with ziglang).
rem build.cmd        the product (main\src only)
rem build.cmd test   the same plus the tests in main\test (S4R_TESTS, added per file by tools\compile.ps1; the main\src objects are shared with the product): the tests run from the game when
rem                  their env var is set (S4REBUILD_ENCTEST=1, ...); see tools\test\ for the scripts that run them
rem
rem Sections: :findTools, :setFlags, :compileGame, :compileDependencies, :linkGame (run in this order by :main).
setlocal
cd /d "%~dp0"
set TESTS=0
if /i "%~1"=="test" set TESTS=1

:main
call :findTools || exit /b 1
call :setFlags
call :compileGame || exit /b 1
call :compileDependencies || exit /b 1
call :linkGame || exit /b 1
del /q build\*.lib 2>nul
if "%TESTS%"=="1" (echo Built build\S4Rebuild.exe with the tests) else (echo Built build\S4Rebuild.exe)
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
rem The vendored Lua library (C): its own flags, warnings off (README.S4R.md)
set LUADIR=dependencies\lua-3.2.1
set CXXFLAGS=%CXXFLAGS% -I %LUADIR%\include -I %LUADIR%\src
set CFLAGS=--target=i686-pc-windows-msvc -O2 -g0 -w -fno-ms-compatibility -fms-extensions -D_X86_ -I %LUADIR%\include -I %LUADIR%\src ^
 -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"
rem win7: without a version zig builds libc++ for Windows 10, which imports functions Windows 7 lacks (GetSystemTimePreciseAsFileTime)
set LDFLAGS=-target x86-windows.win7-gnu
set XMLDIR=dependencies\advxmlparser-1.1.4
set XMLFLAGS=-target x86-windows.win7-gnu -std=c++11 -O2 -g0 -w -I %XMLDIR%\src -I main\src
set XMLOBJECTS=build\xml\Elements.o build\xml\Reader.o build\xml\Utils.o build\xml\Writer.o build\xml\AdvXmlBridge.o
rem miniaudio (engine\audio\Mixer.c), built for the GNU ABI as well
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
rem S4Rebuild.exe, the game's process; linked as C++ so libc++ (for the XML parser) comes along.
rem Its base 0x10000000 is below the fixed bases of the engine DLLs and above the addresses of S4_Main.exe.
rem The icon and version resource (launcher\launcher.rc) holds the commit; build\generated is written by tools\compile.ps1
:linkGame
rem the program's own imports from MSVCRT and MSVCP60 (main\imports\*.def, src\msvc6_imports.h)
%ZIG% dlltool -m i386 -d main\imports\msvcrt.def -l build\obj\msvcrt_game.lib || exit /b 1
%ZIG% dlltool -m i386 -d main\imports\msvcp60.def -l build\obj\msvcp60_game.lib || exit /b 1
rem and from the game's DLLs (SoundEngine.dll is not one: it must not be loaded, engine\audio\SoundImports)
%ZIG% dlltool -m i386 -d main\imports\gfxengine.def -l build\obj\gfxengine_game.lib || exit /b 1
%ZIG% dlltool -m i386 -d main\imports\economyai.def -l build\obj\economyai_game.lib || exit /b 1
%ZIG% dlltool -m i386 -d main\imports\s4_bbgcclient.def -l build\obj\s4_bbgcclient_game.lib || exit /b 1
rem LineDDA is not in Zig's gdi32 import library
%ZIG% dlltool -m i386 -d main\imports\gdi32.def -l build\obj\gdi32_game.lib || exit /b 1
%ZIG% rc /:auto-includes none /i build\generated /fo build\obj\launcher.res launcher\launcher.rc || exit /b 1
%ZIG% c++ %LDFLAGS% -Wl,--subsystem,windows -Wl,--image-base=0x10000000 -o build\S4Rebuild.exe @build\objs.rsp %XMLOBJECTS% %AUDIOOBJECTS% build\obj\launcher.res build\obj\msvcrt_game.lib build\obj\msvcp60_game.lib ^
    build\obj\gfxengine_game.lib build\obj\economyai_game.lib build\obj\s4_bbgcclient_game.lib build\obj\gdi32_game.lib ^
    -lversion -lwinmm -ladvapi32 -luser32 -lkernel32 -lgdi32 -lopengl32 -loleaut32 -lole32 -lshell32 || exit /b 1
rem the header fields of S4_Main.exe that the linker does not set (no DEP, 1 MB stack, not large-address-aware)
powershell -NoProfile -ExecutionPolicy Bypass -File tools\patch_pe.ps1 -Path build\S4Rebuild.exe || exit /b 1
exit /b 0
