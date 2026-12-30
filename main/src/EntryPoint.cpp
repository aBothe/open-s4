/*
 * EntryPoint.cpp - WinMain of S4Rebuild.exe, the game's process.
 *
 * Put S4Rebuild.exe next to S4_Main.exe (or next to the exe S4REBUILD_EXE names, in the same folder). The game's exe is only
 * read as data and never runs; it is not modified. WinMain checks the files and the engine DLLs, then starts the game
 * (GameStart.cpp), which parses the command line and ends the process when the game ends.
 *
 * The exe is linked like S4_Main.exe (tools\patch_pe.ps1): no DEP, no dynamic base, 1 MB stack, not large-address-aware. Its
 * base is 0x10000000: below the fixed bases of the engine DLLs, and above the addresses of S4_Main.exe, so that a stray one
 * of those does not hit this program.
 *
 * SoundEngine.dll (and with it mss32.dll) is not loaded: the sound engine is main/src/engine/audio, on miniaudio. The
 * original one is loaded instead when no sound device can be opened, and with S4MILES=1.
 */
#include <windows.h>

#include "GameStart.hpp"
#include "engine/audio/Mixer.h"

void S4R_Log(const char *fmt, ...); /* GameStart.cpp */

namespace {

/* the bases the engine DLLs need: the rebuild reaches them by address */
constexpr ULONG_PTR kGfxEngineBase = 0x18C00000u;
constexpr ULONG_PTR kEconomyAIBase = 0x19800000u;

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

/* on a thread of its own: opening a device initialises COM, which the game's thread must not inherit */
DWORD WINAPI ProbeSoundDevice(void *)
{
    if (!S4R_MixerOpen())
        return 0;
    S4R_MixerClose();
    return 1;
}

bool WantsOwnSound()
{
    if (Flag("S4MILES", '1'))
        return false;
    const HANDLE thread = CreateThread(nullptr, 0, ProbeSoundDevice, nullptr, 0, nullptr);
    if (thread == nullptr)
        return false;
    DWORD opened = 0;
    WaitForSingleObject(thread, INFINITE);
    GetExitCodeThread(thread, &opened);
    CloseHandle(thread);
    return opened != 0;
}

/* whether the engine DLL, an import of this program, is at the base the rebuild reaches it by */
bool IsAtBase(const char *name, ULONG_PTR base)
{
    const HMODULE module = GetModuleHandleA(name);
    if (reinterpret_cast<ULONG_PTR>(module) == base)
        return true;
    char text[128];
    wsprintfA(text, "%s was loaded at %p, not at its base %p", name, module, reinterpret_cast<void *>(base));
    S4R_Log("%s", text);
    Fail(text, 0);
    return false;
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

    if (!IsAtBase("GfxEngine.dll", kGfxEngineBase) || !IsAtBase("EconomyAI.dll", kEconomyAIBase))
        return 1;
    /* before the sound probe: an audio component may load DbgHelp.dll */
    S4R_PreloadSystemDbgHelp();
    /* before the game starts: it takes the sound functions from SoundEngine.dll when that is loaded */
    if (!WantsOwnSound()) {
        static char soundEngine[MAX_PATH + 32];
        wsprintfA(soundEngine, "%sSoundEngine.dll", directory);
        if (LoadLibraryA(soundEngine) == nullptr) {
            Fail("Could not load SoundEngine.dll", GetLastError());
            return 1;
        }
    }

    const int result = S4R_RunGame(gameExe); /* returns only when the game cannot run */
    if (result != 0) {
        char text[MAX_PATH + 128];
        wsprintfA(text, "%s is not version 2.50.1516 of the game, or could not be read.", gameExe);
        Fail(text, 0);
    }
    return result;
}
