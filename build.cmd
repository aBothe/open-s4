@echo off
rem Builds build\S4Rebuild.dll and build\S4Rebuild.exe (32-bit) with zig's clang.
rem The sources are C++ compiled for the MSVC ABI (i686-pc-windows-msvc), like the game,
rem then linked with zig's MinGW tools (no Visual Studio or Windows SDK needed).
rem Needs "zig" on PATH, or the "ziglang" Python package (pip install ziglang).
rem Overrides: ZIG (command that runs zig), ZIGLIB (zig's lib folder), PYTHON (python with ziglang).
rem build.cmd        the product DLL (main\src only)
rem build.cmd test   the same plus the test switches (main\test, S4R_TESTS): the tests run from the game when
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

set CXXFLAGS=--target=i686-pc-windows-msvc -std=c++17 -O2 -g0 -Wall -Wextra -Wno-unused-parameter ^
 -fno-exceptions -fno-rtti -nostdinc++ -fno-ms-compatibility -fms-extensions -D_X86_ -I main\src ^
 -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"
if "%TESTS%"=="1" set CXXFLAGS=%CXXFLAGS% -DS4R_TESTS
set LDFLAGS=-target x86-windows-gnu

set OBJS=
rem every .cpp under main\src (any subfolder); the object of each is named after its file, so file names stay unique
for /r main\src %%F in (*.cpp) do (
    %ZIG% clang %CXXFLAGS% -c "%%F" -o build\main\obj\%%~nF.o || exit /b 1
    call set OBJS=%%OBJS%% build\main\obj\%%~nF.o
)
rem the test switches: main\test mirrors main\src (only with "build.cmd test")
if "%TESTS%"=="1" (
    for /r main\test %%F in (*.cpp) do (
        %ZIG% clang %CXXFLAGS% -c "%%F" -o build\main\obj\%%~nF.o || exit /b 1
        call set OBJS=%%OBJS%% build\main\obj\%%~nF.o
    )
)
%ZIG% cc %LDFLAGS% -shared -o build\S4Rebuild.dll %OBJS% ^
    -lversion -lwinmm -ladvapi32 -luser32 -lkernel32 || exit /b 1

%ZIG% clang %CXXFLAGS% -c launcher\launcher.cpp -o build\obj\launcher.o || exit /b 1
%ZIG% cc %LDFLAGS% -Wl,--subsystem,windows -o build\S4Rebuild.exe build\obj\launcher.o -luser32 -lkernel32 || exit /b 1

del /q build\*.pdb build\*.lib 2>nul
if "%TESTS%"=="1" (echo Built build\S4Rebuild.dll with the tests and build\S4Rebuild.exe) else (echo Built build\S4Rebuild.dll and build\S4Rebuild.exe)
