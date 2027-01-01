/* S4EditorStandalone.cpp - the entry point of build\editor\S4EditorStandalone.exe: the rebuilt editor without S4Editor.exe.
 *
 * The exe's own start-up is replayed here, in its order (see EditorStaticInitialisers.cpp for the table and the exit list):
 *   1. the editor's folder is the working directory, and the DLL search includes it (the original was started there, by
 *      CreateProcess with lpCurrentDirectory = the folder); the folder is that of the file named by S4REBUILD_EDITOR, else
 *      the current directory. Only the folder is taken from that file; S4Editor.exe is not loaded;
 *   2. the heap is the UCRT's: no engine DLL shares blocks with the editor, so EditorHeap.cpp (the DLL's rule) is left out;
 *   3. the moved data (data/MovedData.hpp) is the copy from the start, with no bytes copied from an exe;
 *   4. the static initialisers (modes, then the table's bodies), then EditorWinMain, then the atexit destructors.
 *
 * The exit code is the result of WinMain; the C runtime (UCRT) runs its own exit handlers after it.
 *
 * The log is S4EditorStandalone.log next to this exe. */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "data/MovedData.hpp"
#include "startup/EditorStartup.hpp"
#include "startup/EditorStaticInitialisers.hpp"
#include "engine/gfxengine/GfxStaticInit.hpp"
#include "util/BoundedText.hpp"

namespace {

/* the log next to this exe, its name with "log" for "exe"; false when the exe's path cannot be had */
bool LogPath(char (&path)[MAX_PATH])
{
    const DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH - 4);
    if (length < 4)
        return false;
    util::CopyText(path + length - 3, "log", 4); /* over "exe" */
    return true;
}

/* each start of the editor has its own log: empty the one of the last start */
void EmptyLog()
{
    char path[MAX_PATH];
    if (!LogPath(path))
        return;
    if (FILE *file = fopen(path, "w"))
        fclose(file);
}

} // namespace

/* the logger of the sources (MovedData.cpp, VisualStyles.cpp, ...): writes to the log next to this exe */
void S4R_Log(const char *format, ...)
{
    char path[MAX_PATH];
    if (!LogPath(path))
        return;
    if (FILE *file = fopen(path, "a")) {
        va_list arguments;
        va_start(arguments, format);
        vfprintf(file, format, arguments);
        va_end(arguments);
        fputc('\n', file);
        fclose(file);
    }
}

namespace {

/* the folder of the game's Editor: the folder of the file named by S4REBUILD_EDITOR, else the current directory. Returns
 * false when that folder has no GfxEngine.dll (the engine the editor cannot start without). */
/* the current directory, with a backslash at its end */
void CurrentDirectoryWithSeparator(char (&folder)[MAX_PATH])
{
    GetCurrentDirectoryA(MAX_PATH, folder);
    const size_t length = strlen(folder);
    if (length == 0 || folder[length - 1] != '\\')
        util::AppendText(folder, "\\");
}

bool UseEditorFolder()
{
    char named[MAX_PATH] = {};
    char folder[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableA("S4REBUILD_EDITOR", named, MAX_PATH);
    if (length == 0 || length >= MAX_PATH || GetFileAttributesA(named) == INVALID_FILE_ATTRIBUTES) {
        CurrentDirectoryWithSeparator(folder);
    } else {
        util::CopyText(folder, named);
        char *lastSeparator = strrchr(folder, '\\');
        if (lastSeparator != nullptr)
            lastSeparator[1] = '\0';
        else
            CurrentDirectoryWithSeparator(folder);
    }
    char engine[MAX_PATH + sizeof "GfxEngine.dll"];
    util::CopyText(engine, folder);
    util::AppendText(engine, "GfxEngine.dll");
    if (GetFileAttributesA(engine) == INVALID_FILE_ATTRIBUTES)
        return false;
    /* the engine DLLs, ddraw.dll and dxwrapper.dll of the folder are found before the system's copies */
    SetDllDirectoryA(folder);
    SetCurrentDirectoryA(folder);
    return true;
}

/* what the start-up does before WinMain: the folder */
bool PrepareProcess()
{
    if (!UseEditorFolder()) {
        MessageBoxA(nullptr, "GfxEngine.dll not found: start S4EditorStandalone.exe from the game's Editor folder, or name "
                             "S4Editor.exe in S4REBUILD_EDITOR", "S4EditorStandalone", MB_ICONERROR);
        return false;
    }
    return true;
}

} // namespace

extern "C" int WINAPI WinMain(HINSTANCE instance, HINSTANCE previousInstance, LPSTR commandLine, int showCommand)
{
    EmptyLog();
    if (!PrepareProcess())
        return 1;
    /* what loading GfxEngine.dll ran: the editor calls the engine before it makes the engine object */
    engine::gfxengine::GfxStaticInit::RunOnce();
    editor::data::MovedData::ActivateOwnStorage();
    editor::startup::RunStaticInitialisers();
    /* the menus, dialogs, strings and accelerators come from this exe (editor\resources\LngSat00.rc, English) */
    editor::startup::OwnResourceModule() = true;
    const int32_t result = editor::startup::EditorWinMain(instance, previousInstance, commandLine, showCommand);
    editor::startup::RunAtexitDestructors();
    return result;
}
