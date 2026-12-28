/* SAppGlobals.hpp - the application globals of S4_Main.exe, see s4.h
 *
 * The instance and window handles, the version of the executable, the command-line-independent start-up values that
 * WinMain (winmain.cpp) and startup.cpp fill in. The struct has no fields: each accessor is the global at its address.
 * The class is new (a guess by job: the original has no class for these globals).
 */
#ifndef S4R_UTIL_SAPPGLOBALS_HPP
#define S4R_UTIL_SAPPGLOBALS_HPP

#include "msvc6.h"

namespace util {

struct SAppGlobals {
    static HINSTANCE &Instance() { return GAME_VAR(HINSTANCE, 0x00A325A8u); }      /* the module handle of S4_Main.exe */
    static HANDLE &InstanceMutex() { return GAME_VAR(HANDLE, 0x00A326B8u); }       /* the "S4.EXE" mutex (one instance) */
    static HWND &MainWindow() { return GAME_VAR(HWND, 0x00A326ACu); }              /* the main window, created by WinMain */

    static unsigned &VersionMajor() { return GAME_VAR(unsigned, 0x00A32694u); }
    static unsigned &VersionMinor() { return GAME_VAR(unsigned, 0x00A32698u); }
    static unsigned &VersionBuild() { return GAME_VAR(unsigned, 0x00A3269Cu); }
    static DWORD &FileVersionMS() { return GAME_VAR(DWORD, 0x00A326B0u); }        /* dwFileVersionMS of the executable */
    static DWORD &FileVersionLS() { return GAME_VAR(DWORD, 0x00A326B4u); }        /* dwFileVersionLS of the executable */
    static char *VersionString() { return reinterpret_cast<char *>(0x00A325B0u); }  /* char[100] */
    static char *SerialNumber() { return reinterpret_cast<char *>(0x00A32618u); }   /* char[100], HKLM ...\Settlers4\SerialNumber */
    static char *BuildDate() { return reinterpret_cast<char *>(0x00A32680u); }      /* char[16], "MMDDhhmm" from PE timestamp */

    /* queried from g_pDisplayInfo (the object at 0x7B89EC) by WinMain, meaning unknown */
    static int &DisplayValue0() { return GAME_VAR(int, 0x00A326A4u); }
    static int &DisplayValue1() { return GAME_VAR(int, 0x00A326A0u); }
    static int &DisplayValue2() { return GAME_VAR(int, 0x00A326A8u); }
};

}

#endif
