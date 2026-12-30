/*
 * EntryPoint.cpp - WinMain of S4Rebuild.exe, the game's process.
 *
 * Put S4Rebuild.exe next to S4_Main.exe (or next to the exe S4REBUILD_EXE names, in the same folder). The game's exe is only
 * read as data and never runs; it is not modified. WinMain checks the files, then starts the game
 * (GameStart.cpp), which parses the command line and ends the process when the game ends.
 *
 * The exe is linked like S4_Main.exe (tools\patch_pe.ps1): no DEP, no dynamic base, 1 MB stack, not large-address-aware. Its
 * base is 0x10000000: above the addresses of S4_Main.exe, so that a stray one of those does not hit this program.
 *
 * The sound engine is main/src/engine/audio, on miniaudio: SoundEngine.dll and mss32.dll are not loaded. The graphics
 * engine is main/src/engine/gfxengine: GfxEngine.dll is not loaded, but its cursors and bitmaps are read from the file.
 */
#include <windows.h>

#include "GameStart.hpp"

void S4R_Log(const char *fmt, ...); /* GameStart.cpp */

namespace {

/* S4REBUILD_QUIET (tools\test): no message box that a test would have to confirm */
void Fail(const char *what, DWORD error)
{
    char quiet[8];
    if (GetEnvironmentVariableA("S4REBUILD_QUIET", quiet, sizeof quiet) > 0)
        return;
    char message[2 * MAX_PATH];
    if (error != 0)
        wsprintfA(message, "%s (error %lu)", what, error);
    else
        wsprintfA(message, "%s", what);
    MessageBoxA(nullptr, message, "S4Rebuild", MB_ICONERROR);
}

bool Flag(const char *name, char value)
{
    char text[4] = "";
    return GetEnvironmentVariableA(name, text, sizeof text) == 1 && text[0] == value;
}

} // namespace

extern "C" int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    S4R_OpenLog();
    SetProcessDPIAware();

    /* the folder of this exe is the game's Exe folder */
    static char directory[MAX_PATH], gameExe[MAX_PATH + 64];
    DWORD n = GetModuleFileNameA(nullptr, directory, MAX_PATH);
    while (n > 0 && directory[n - 1] != '\\')
        n--;
    directory[n] = '\0';
    /* S4REBUILD_EXE names another exe of the game in the same folder */
    char name[64] = "";
    const DWORD length = GetEnvironmentVariableA("S4REBUILD_EXE", name, sizeof name);
    wsprintfA(gameExe, "%s%s", directory, length > 0 && length < sizeof name ? name : "S4_Main.exe");
    if (GetFileAttributesA(gameExe) == INVALID_FILE_ATTRIBUTES) {
        Fail("S4Rebuild.exe must be in the folder of S4_Main.exe.", 0);
        return 1;
    }
    SetCurrentDirectoryA(directory);

    /* the cursors and bitmaps are read from it (engine/gfxengine/GfxResources) */
    if (GetFileAttributesA("GfxEngine.dll") == INVALID_FILE_ATTRIBUTES) {
        Fail("GfxEngine.dll is missing in the game's Exe folder.", 0);
        return 1;
    }
    /* before anything opens a sound device: an audio component may load DbgHelp.dll */
    S4R_PreloadSystemDbgHelp();

    const int result = S4R_RunGame(gameExe); /* returns only when the game cannot run */
    if (result != 0) {
        char text[MAX_PATH + 128];
        wsprintfA(text, "%s is not version 2.50.1516 of the game, or could not be read.", gameExe);
        Fail(text, 0);
    }
    return result;
}
