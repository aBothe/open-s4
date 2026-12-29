/* SSystemInfo.hpp - the system information of the start-up, see s4.h and SystemInfo.cpp
 *
 * CheckSystem (startup.cpp) clears the block at 0x7B8AD8 (0x17 dwords) and SystemInfo.cpp fills it: the OS version and
 * type, the processor, the memory. The struct has no fields: each accessor is the global at its address. The class is new
 * (a guess by job: the original has no class for these globals). The OS names table at 0x7B8A28 is kept here too.
 */
#ifndef S4R_UTIL_SSYSTEMINFO_HPP
#define S4R_UTIL_SSYSTEMINFO_HPP

#include "msvc6.h"
#include "util/SystemInformationBlock.hpp"

namespace util {

struct SSystemInfo {
    /* the block itself (0x17 dwords): CheckSystem clears it before the checks */
    static SystemInformationBlock &Block() { static SystemInformationBlock block{}; return block; } /* 0x7B8AD8 */

    static int &OsType() { return Block().osType; }                  /* index into OsNames() */
    static constexpr int kOsWindowsNt4 = 10;
    static char &HasMMX() { return Block().hasMMX; }                /* 1 when CPUID(1) edx bit 23 (MMX) is set */
    static char &HasWinsock2() { return Block().hasWinsock2; }           /* set by CheckSystem from the Winsock loader */

    static DWORD &PlatformId() { return Block().platformId; }          /* dwPlatformId of GetVersionEx */
    static DWORD &Major() { return Block().major; }               /* dwMajorVersion */
    static DWORD &Minor() { return Block().minor; }               /* dwMinorVersion */
    static msvc6::MsvcString &Csd() { return Block().csd; } /* std::string: szCSDVersion ("Service Pack n") */

    static DWORD &NumCPUs() { return Block().numberOfProcessors; }            /* dwNumberOfProcessors */
    static DWORD &CpuSpeed() { return Block().cpuSpeed; }           /* 4th result of the speed measurement (S4R_CpuSpeed (0x4E30E0)) */
    static DWORD &TotalPhys() { return Block().totalPhysical; }          /* MEMORYSTATUS.dwTotalPhys */
    static DWORD &TotalPage() { return Block().totalPage; }          /* MEMORYSTATUS.dwTotalPageFile (traced as "virtual") */
    static DWORD &FreePhys() { return Block().freePhysical; }           /* MEMORYSTATUS.dwAvailPhys */
    static DWORD &FreePage() { return Block().freePage; }           /* MEMORYSTATUS.dwAvailPageFile (traced as "virtual") */

    /* std::string names of the OS types, 16 bytes each */
    static msvc6::MsvcString *OsNames() { alignas(4) static uint8_t names[11 * sizeof(msvc6::MsvcString)]{}; return reinterpret_cast<msvc6::MsvcString *>(names); }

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
