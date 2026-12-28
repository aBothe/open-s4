/* SSystemInfo.hpp - the system information of the start-up, see s4.h and SystemInfo.cpp
 *
 * CheckSystem (startup.cpp) clears the block at 0x7B8AD8 (0x17 dwords) and SystemInfo.cpp fills it: the OS version and
 * type, the processor, the memory. The struct has no fields: each accessor is the global at its address. The class is new
 * (a guess by job: the original has no class for these globals). The OS names table at 0x7B8A28 is kept here too.
 */
#ifndef S4R_UTIL_SSYSTEMINFO_HPP
#define S4R_UTIL_SSYSTEMINFO_HPP

#include "msvc6.h"

namespace util {

struct SSystemInfo {
    /* the block itself (0x17 dwords): CheckSystem clears it before the checks */
    static void *Block() { return reinterpret_cast<void *>(EXE_ADDRESS(0x007B8AD8)); }

    static int &OsType() { return GAME_VAR(int, EXE_ADDRESS(0x007B8AD8)); }                  /* index into OsNames() */
    static constexpr int kOsWindowsNt4 = 10;
    static char &HasMMX() { return GAME_VAR(char, EXE_ADDRESS(0x007B8AFC)); }                /* 1 when CPUID(1) edx bit 23 (MMX) is set */
    static char &HasWinsock2() { return GAME_VAR(char, EXE_ADDRESS(0x007B8B30)); }           /* set by CheckSystem from the Winsock loader */

    static DWORD &PlatformId() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8ADC)); }          /* dwPlatformId of GetVersionEx */
    static DWORD &Major() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8AE0)); }               /* dwMajorVersion */
    static DWORD &Minor() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8AE4)); }               /* dwMinorVersion */
    static msvc6::MsvcString &Csd() { return *reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B8AE8)); } /* std::string: szCSDVersion ("Service Pack n") */

    static DWORD &NumCPUs() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8B00)); }            /* dwNumberOfProcessors */
    static DWORD &CpuSpeed() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8B04)); }           /* 4th result of the speed measurement (S4R_CpuSpeed (0x4E30E0)) */
    static DWORD &TotalPhys() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8B08)); }          /* MEMORYSTATUS.dwTotalPhys */
    static DWORD &TotalPage() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8B0C)); }          /* MEMORYSTATUS.dwTotalPageFile (traced as "virtual") */
    static DWORD &FreePhys() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8B10)); }           /* MEMORYSTATUS.dwAvailPhys */
    static DWORD &FreePage() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8B14)); }           /* MEMORYSTATUS.dwAvailPageFile (traced as "virtual") */

    /* std::string names of the OS types, 16 bytes each */
    static msvc6::MsvcString *OsNames() { return reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B8A28)); }

    static constexpr int kNumOsNames = 11;
    /* 0x4E2720 (cdecl, no arguments; ret 0): the static initializer of OsNames() (SSystemInfo_OsNames.cpp) */
    static void ConstructOsNames();

    /* The destructor of the start-up info (0x4E2650, atexit, cdecl, no arguments, ret 0): guard 0x7B8A21 bit 0x01 runs it once;
     * then the string at block +0x44 (object 0x7B8B1C, its use is not known) and Csd() are released. */
    static void ReleaseStrings();
};

}

/* 0x4E2650: the hook thunk of ReleaseStrings (SSystemInfo_Release.cpp) */
void CC_CDECL S4R_SSystemInfo_ReleaseStrings(void);
/* 0x4E2720: the hook thunk of ConstructOsNames */
void CC_CDECL S4R_SSystemInfo_ConstructOsNames(void);

#endif
