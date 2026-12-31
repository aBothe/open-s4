@echo off
rem Builds build\editor\S4EditorRebuild.exe (the launcher) and S4EditorRebuild.dll (the rebuilt functions) with zig's clang.
rem "build.cmd standalone" builds only build\editor\S4EditorStandalone.exe, which needs no file of the game (the nightly).
rem Overrides as in ..\build.cmd: ZIG, ZIGLIB, PYTHON. S4REBUILD_EDITOR names S4Editor.exe (default ..\..\..\Editor).
setlocal
cd /d "%~dp0.."
set STANDALONE=
if /i "%~1"=="standalone" set STANDALONE=1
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
set EDITOREXE=%S4REBUILD_EDITOR%
if "%EDITOREXE%"=="" set EDITOREXE=..\..\..\Editor\S4Editor.exe
if not exist build\editor\obj mkdir build\editor\obj

if not defined STANDALONE %PYTHON% -I editor\tools\gen_hooks.py "%EDITOREXE%" editor\hooks build\editor\HookTable.inc build\editor\HookIncludes.inc || goto :failed

set FLAGS=--target=i686-pc-windows-msvc -std=c++17 -O2 -g0 -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -Wno-microsoft-exception-spec -Wno-unnecessary-virtual-specifier -fexceptions -fcxx-exceptions -fno-rtti -nostdinc++ -fno-ms-compatibility -fms-extensions -D_X86_ -DXML_STATIC -I common -I dependencies\expat-2.11.0\lib -I editor\src -I build\editor -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"

rem expat, a C library (dependencies\expat-2.11.0)
set EXPATFLAGS=--target=i686-pc-windows-msvc -O2 -g0 -ffunction-sections -fdata-sections -w -DXML_STATIC -fno-ms-compatibility -fms-extensions -D_X86_ -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"

rem every .cpp under editor\src goes into the DLL; common\ becomes a static library, of which the linker takes what is used.
rem Only what changed is compiled.
powershell -NoProfile -ExecutionPolicy Bypass -File editor\tools\compile.ps1 -Zig "%ZIG%" -Standalone "%STANDALONE%" || goto :failed
del /q build\editor\common.lib 2>nul
%ZIG% ar rcs build\editor\common.lib @build\editor\common.rsp || goto :failed
del /q build\editor\expat.lib 2>nul
%ZIG% ar rcs build\editor\expat.lib @build\editor\expat.rsp || goto :failed

if defined STANDALONE goto :standalone
%ZIG% rc /:auto-includes none /fo build\editor\editor.res editor\resources\editor.rc || goto :failed
%ZIG% c++ -target x86-windows.win7-gnu -shared -s -Wl,--gc-sections -o build\editor\S4EditorRebuild.dll @build\editor\objs.rsp build\editor\common.lib build\editor\expat.lib build\editor\editor.res -luser32 -lkernel32 -lgdi32 -ladvapi32 -lversion -lcomctl32 -lshell32 -lcomdlg32 -lopengl32 || goto :failed
%ZIG% rc /:auto-includes none /fo build\editor\launcher.res editor\launcher\launcher.rc || goto :failed
%ZIG% c++ -target x86-windows.win7-gnu -O2 -g0 -s -Wl,--subsystem,windows --target=x86-windows.win7-gnu -o build\editor\S4EditorRebuild.exe editor\launcher\launcher.cpp build\editor\launcher.res -luser32 -lkernel32 || goto :failed
echo Built build\editor\S4EditorRebuild.exe

:standalone

rem the standalone exe: the same objects as the DLL without its DllMain (EditorDllMain.cpp: the hooks), with its own WinMain
rem (editor\standalone), no S4Editor.exe. Same UCRT link as the DLL. The objects are the DLL's list, filtered.
if not exist build\editor\standalone mkdir build\editor\standalone
%ZIG% clang %FLAGS% -c editor\standalone\S4EditorStandalone.cpp -o build\editor\standalone\S4EditorStandalone.o || goto :failed
rem GfxEngine and BB_Support are inside the standalone (common\engine\gfxengine): its own versions of the two import files
for %%f in (GfxEngineImportsStandalone BBSupportImportsStandalone) do (
    %ZIG% clang %FLAGS% -c editor\standalone\%%f.cpp -o build\editor\standalone\%%f.o || goto :failed
)
findstr /v /c:"EditorDllMain" /c:"EditorHeap" /c:"GfxEngineImports" /c:"BBSupportImports" build\editor\objs.rsp > build\editor\standalone.rsp
%ZIG% rc /:auto-includes none /fo build\editor\standalone.res editor\standalone\S4EditorStandalone.rc || goto :failed
rem --image-base: the standalone's sections are not at the addresses of S4Editor.exe (0x400000..0x4AB18C), so a reference
rem to an exe address that was not moved faults instead of reading the standalone's own code
%ZIG% c++ -target x86-windows.win7-gnu -O2 -g0 -s -Wl,--gc-sections -Wl,--subsystem,windows -Wl,--image-base,0x10000000 -o build\editor\S4EditorStandalone.exe build\editor\standalone\S4EditorStandalone.o build\editor\standalone\GfxEngineImportsStandalone.o build\editor\standalone\BBSupportImportsStandalone.o @build\editor\standalone.rsp build\editor\common.lib build\editor\expat.lib build\editor\standalone.res -luser32 -lkernel32 -lgdi32 -ladvapi32 -lversion -lcomctl32 -lshell32 -lcomdlg32 -lopengl32 || goto :failed
rem the header fields of S4Editor.exe: with subsystem 4.0 Windows gives the program the 16 bit colour the engine needs
powershell -NoProfile -ExecutionPolicy Bypass -File tools\patch_pe.ps1 -Path build\editor\S4EditorStandalone.exe || goto :failed
echo Built build\editor\S4EditorStandalone.exe
rem in a checkout inside the game folder the new exe goes to the game's Editor folder, from where it is started
if not exist ..\..\..\Editor\GfxEngine.dll exit /b 0
copy /y build\editor\S4EditorStandalone.exe ..\..\..\Editor\S4EditorStandalone.exe >nul || goto :copyfailed
echo Copied it to the game's Editor folder
exit /b 0

:copyfailed
echo error: S4EditorStandalone.exe could not be copied to the game's Editor folder (is it running?)
exit /b 1

:failed
exit /b 1
