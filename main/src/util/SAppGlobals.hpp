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
    static HINSTANCE &Instance() { static HINSTANCE value{}; return value; }        /* 0xA325A8: the module handle of S4_Main.exe */
    static HANDLE &InstanceMutex() { static HANDLE value{}; return value; } /* 0xA326B8: the "S4.EXE" mutex (one instance) */
    static HWND &MainWindow() { static HWND value{}; return value; } /* 0xA326AC: the main window, created by WinMain */

    static unsigned &VersionMajor() { static unsigned value{}; return value; } /* 0xA32694 */
    static unsigned &VersionMinor() { static unsigned value{}; return value; } /* 0xA32698 */
    static unsigned &VersionBuild() { static unsigned value{}; return value; } /* 0xA3269C */
    static DWORD &FileVersionMS() { static DWORD value{}; return value; } /* 0xA326B0: dwFileVersionMS of the executable */
    static DWORD &FileVersionLS() { static DWORD value{}; return value; } /* 0xA326B4: dwFileVersionLS of the executable */
    static char *VersionString() { static char values[100]{}; return values; } /* 0xA325B0: char[100] */
    static char *SerialNumber() { static char values[100]{}; return values; } /* 0xA32618: char[100], HKLM ...\Settlers4\SerialNumber */
    static char *BuildDate() { static char values[16]{}; return values; } /* 0xA32680: char[16], "MMDDhhmm" from PE timestamp */

    /* queried from g_pDisplayInfo (the object at 0x7B89EC) by WinMain, meaning unknown */
    static int &DisplayValue0() { static int value{}; return value; } /* 0xA326A4 */
    static int &DisplayValue1() { static int value{}; return value; } /* 0xA326A0 */
    static int &DisplayValue2() { static int value{}; return value; } /* 0xA326A8 */
};

}

#endif
