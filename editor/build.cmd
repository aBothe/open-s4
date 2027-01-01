@echo off
rem Builds build\editor\S4EditorStandalone.exe, the rebuilt map editor, with zig's clang. It needs no file of the game.
rem Overrides as in ..\build.cmd: ZIG, ZIGLIB, PYTHON.
setlocal
cd /d "%~dp0.."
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
if not exist build\editor\obj mkdir build\editor\obj

set FLAGS=--target=i686-pc-windows-msvc -std=c++17 -O2 -g0 -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -Wno-microsoft-exception-spec -Wno-unnecessary-virtual-specifier -fexceptions -fcxx-exceptions -fno-rtti -nostdinc++ -fno-ms-compatibility -fms-extensions -D_X86_ -DXML_STATIC -I common -I dependencies\expat-2.11.0\lib -I editor\src -I build\editor -include common\util\BannedFunctions.hpp -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"

rem expat, a C library (dependencies\expat-2.11.0)
set EXPATFLAGS=--target=i686-pc-windows-msvc -O2 -g0 -ffunction-sections -fdata-sections -w -DXML_STATIC -fno-ms-compatibility -fms-extensions -D_X86_ -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"

rem every .cpp under editor\src is linked in; common\ becomes a static library, of which the linker takes what is used.
rem Only what changed is compiled.
powershell -NoProfile -ExecutionPolicy Bypass -File editor\tools\compile.ps1 -Zig "%ZIG%" || goto :failed
del /q build\editor\common.lib 2>nul
%ZIG% ar rcs build\editor\common.lib @build\editor\common.rsp || goto :failed
del /q build\editor\expat.lib 2>nul
%ZIG% ar rcs build\editor\expat.lib @build\editor\expat.rsp || goto :failed

rem the objects of editor\src, and editor\standalone with WinMain and the engine's imports
if not exist build\editor\standalone mkdir build\editor\standalone
%ZIG% clang %FLAGS% -c editor\standalone\S4EditorStandalone.cpp -o build\editor\standalone\S4EditorStandalone.o || goto :failed
rem GfxEngine and BB_Support are inside the standalone (common\engine\gfxengine): its own versions of the two import files
for %%f in (GfxEngineImportsStandalone BBSupportImportsStandalone) do (
    %ZIG% clang %FLAGS% -c editor\standalone\%%f.cpp -o build\editor\standalone\%%f.o || goto :failed
)
%ZIG% rc /:auto-includes none /fo build\editor\standalone.res editor\standalone\S4EditorStandalone.rc || goto :failed
rem --image-base: the standalone's sections are not at the addresses of S4Editor.exe (0x400000..0x4AB18C), so a reference
rem to an exe address that was not moved faults instead of reading the standalone's own code
%ZIG% c++ -target x86-windows.win7-gnu -O2 -g0 -s -Wl,--gc-sections -Wl,--subsystem,windows -Wl,--image-base,0x10000000 -o build\editor\S4EditorStandalone.exe build\editor\standalone\S4EditorStandalone.o build\editor\standalone\GfxEngineImportsStandalone.o build\editor\standalone\BBSupportImportsStandalone.o @build\editor\objs.rsp build\editor\common.lib build\editor\expat.lib build\editor\standalone.res -luser32 -lkernel32 -lgdi32 -ladvapi32 -lversion -lcomctl32 -lshell32 -lcomdlg32 -lopengl32 || goto :failed
rem the header fields of S4Editor.exe (a newer subsystem version changes the window border metrics)
powershell -NoProfile -ExecutionPolicy Bypass -File tools\patch_pe.ps1 -Path build\editor\S4EditorStandalone.exe || goto :failed
echo Built build\editor\S4EditorStandalone.exe
exit /b 0

:failed
exit /b 1
