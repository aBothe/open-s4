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
 * Before all that the program starts itself again with Windows' compatibility setting 16BITCOLOR: GfxEngine.dll needs a 16 bit
 * primary surface, and Windows gives S4Editor.exe one by its file name, not this program.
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

/* the logger of the sources (MovedData.cpp, VisualStyles.cpp, ...): writes to the log next to this exe */
void S4R_Log(const char *format, ...)
{
    char path[MAX_PATH];
    const DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH - 4);
    if (length < 4)
        return;
    strcpy(path + length - 3, "log");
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
void CurrentDirectoryWithSeparator(char *folder)
{
    GetCurrentDirectoryA(MAX_PATH, folder);
    const size_t length = strlen(folder);
    if (length == 0 || folder[length - 1] != '\\')
        strcat(folder, "\\");
}

bool UseEditorFolder()
{
    char named[MAX_PATH] = {};
    char folder[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableA("S4REBUILD_EDITOR", named, MAX_PATH);
    if (length == 0 || length >= MAX_PATH || GetFileAttributesA(named) == INVALID_FILE_ATTRIBUTES) {
        CurrentDirectoryWithSeparator(folder);
    } else {
        strcpy(folder, named);
        char *lastSeparator = strrchr(folder, '\\');
        if (lastSeparator != nullptr)
            lastSeparator[1] = '\0';
        else
            CurrentDirectoryWithSeparator(folder);
    }
    char engine[MAX_PATH + sizeof "GfxEngine.dll"];
    strcpy(engine, folder);
    strcat(engine, "GfxEngine.dll");
    if (GetFileAttributesA(engine) == INVALID_FILE_ATTRIBUTES)
        return false;
    /* the engine DLLs, ddraw.dll and dxwrapper.dll of the folder are found before the system's copies */
    SetDllDirectoryA(folder);
    SetCurrentDirectoryA(folder);
    return true;
}

/* Starts this program again with the compatibility layer 16BITCOLOR and waits for it. Windows applies a layer only when a
 * process is created, so the running one cannot take it on. kStartedVariable marks the second start. Returns false in the
 * second start, and when the program could not be started (it then goes on as it is). */
bool RunWithSixteenBitColor(DWORD *exitCode)
{
    constexpr char kStartedVariable[] = "S4REBUILD_EDITOR_16BIT";
    if (GetEnvironmentVariableA(kStartedVariable, nullptr, 0) != 0) {
        SetEnvironmentVariableA(kStartedVariable, nullptr);
        return false;
    }
    char path[MAX_PATH];
    const DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        return false;
    SetEnvironmentVariableA(kStartedVariable, "1");
    SetEnvironmentVariableA("__COMPAT_LAYER", "16BITCOLOR");
    /* Windows shows the "starting" cursor until a started program reads a message. This one only waits for the second
     * start, so it reads one message of its own; without it the cursor stays busy for some seconds over the second's window. */
    PostMessageA(nullptr, WM_NULL, 0, 0);
    MSG message;
    GetMessageA(&message, nullptr, 0, 0);
    STARTUPINFOA startup;
    GetStartupInfoA(&startup);
    PROCESS_INFORMATION process = {};
    if (!CreateProcessA(path, GetCommandLineA(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process))
        return false;
    WaitForSingleObject(process.hProcess, INFINITE);
    if (!GetExitCodeProcess(process.hProcess, exitCode))
        *exitCode = 1;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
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
    DWORD exitCode = 0;
    if (RunWithSixteenBitColor(&exitCode))
        return static_cast<int>(exitCode);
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
