@echo off
rem Builds build\editor\S4EditorRebuild.exe (the launcher) and S4EditorRebuild.dll (the rebuilt functions) with zig's clang.
rem Overrides as in ..\build.cmd: ZIG, ZIGLIB, PYTHON. S4REBUILD_EDITOR names S4Editor.exe (default ..\..\..\Editor).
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
set EDITOREXE=%S4REBUILD_EDITOR%
if "%EDITOREXE%"=="" set EDITOREXE=..\..\..\Editor\S4Editor.exe
if not exist build\editor\obj mkdir build\editor\obj

%PYTHON% -I editor\tools\gen_hooks.py "%EDITOREXE%" editor\hooks build\editor\HookTable.inc build\editor\HookIncludes.inc || goto :failed

set FLAGS=--target=i686-pc-windows-msvc -std=c++17 -O2 -g0 -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -Wno-microsoft-exception-spec -Wno-unnecessary-virtual-specifier -fexceptions -fcxx-exceptions -fno-rtti -nostdinc++ -fno-ms-compatibility -fms-extensions -D_X86_ -DXML_STATIC -I common -I main\src -I dependencies\expat-2.11.0\lib -I editor\src -I build\editor -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"

rem expat, a C library (dependencies\expat-2.11.0)
set EXPATFLAGS=--target=i686-pc-windows-msvc -O2 -g0 -ffunction-sections -fdata-sections -w -DXML_STATIC -fno-ms-compatibility -fms-extensions -D_X86_ -resource-dir "%ZIGLIB%" -isystem "%ZIGLIB%\libc\include\any-windows-any" -isystem "%ZIGLIB%\libc\include\generic-mingw"

rem every .cpp under editor\src goes into the DLL; common\ becomes a static library, of which the linker takes what is used.
rem Only what changed is compiled.
powershell -NoProfile -ExecutionPolicy Bypass -File editor\tools\compile.ps1 -Zig "%ZIG%" || goto :failed
del /q build\editor\common.lib 2>nul
%ZIG% ar rcs build\editor\common.lib @build\editor\common.rsp || goto :failed
del /q build\editor\expat.lib 2>nul
%ZIG% ar rcs build\editor\expat.lib @build\editor\expat.rsp || goto :failed

%ZIG% rc /:auto-includes none /fo build\editor\editor.res editor\resources\editor.rc || goto :failed
%ZIG% c++ -target x86-windows.win7-gnu -shared -s -Wl,--gc-sections -o build\editor\S4EditorRebuild.dll @build\editor\objs.rsp build\editor\common.lib build\editor\expat.lib build\editor\editor.res -luser32 -lkernel32 -lgdi32 -ladvapi32 -lversion -lcomctl32 -lshell32 -lcomdlg32 || goto :failed
%ZIG% rc /:auto-includes none /fo build\editor\launcher.res editor\launcher\launcher.rc || goto :failed
%ZIG% c++ -target x86-windows.win7-gnu -O2 -g0 -s -Wl,--subsystem,windows --target=x86-windows.win7-gnu -o build\editor\S4EditorRebuild.exe editor\launcher\launcher.cpp build\editor\launcher.res -luser32 -lkernel32 || goto :failed
echo Built build\editor\S4EditorRebuild.exe
exit /b 0

:failed
exit /b 1
