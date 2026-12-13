/**
 * @file SystemInfo.cpp
 * @brief -
 * @details
 *   the system checks of the start-up: GetVersionEx and the OS type (0x4E2D70), IsSupportedOS (0x4E2B60), the processor (CheckCPU 0x4E2F80 with the CPUID vendor and features 0x4E3520, 0x4E36F0), the memory (0x4E3080), the trace of all of it (0x4E2B90), and the stub 0x4E30D0. Still original: the CPU speed measurement 0x4E30E0 with its timing and CPU type helpers (0x4E31B0, 0x4E3290, 0x4E3590, 0x4E34C0, 0x4E3720, 0x4E3770, 0x4E37C0, 0x4E3810, 0x4E38D0, 0x4E3910, 0x4E3930, 0x4E3960)
 */

/*
 * SystemInfo.cpp - the system checks of the start-up (CheckSystem in startup.cpp calls them):
 * the Windows version, the processor (CPUID vendor and features), the memory, and the trace of it all.
 * Every function documents the original address it replaces. The globals are the ones CheckSystem
 * clears (g_sysInfo, 0x7B8AD8 .. 0x7B8B33).
 */
#include "s4.h"
#include "util/MessageBox.hpp"

using msvc6::MsvcString;

/* the system information, see s4.h (g_sysInfo_*) */
#define g_sysInfo_platformId    GAME_VAR(DWORD, 0x007B8ADC)     /* dwPlatformId of GetVersionEx */
#define g_sysInfo_major         GAME_VAR(DWORD, 0x007B8AE0)     /* dwMajorVersion */
#define g_sysInfo_minor         GAME_VAR(DWORD, 0x007B8AE4)     /* dwMinorVersion */
#define g_sysInfo_csd           (*(MsvcString *)0x007B8AE8)     /* std::string: szCSDVersion ("Service Pack n") */
#define g_sysInfo_numCPUs       GAME_VAR(DWORD, 0x007B8B00)     /* dwNumberOfProcessors */
#define g_sysInfo_cpuSpeed      GAME_VAR(DWORD, 0x007B8B04)     /* 4th result of the speed measurement (FUN_004e30e0) */
#define g_sysInfo_totalPhys     GAME_VAR(DWORD, 0x007B8B08)     /* MEMORYSTATUS.dwTotalPhys */
#define g_sysInfo_totalPage     GAME_VAR(DWORD, 0x007B8B0C)     /* MEMORYSTATUS.dwTotalPageFile (traced as "virtual") */
#define g_sysInfo_freePhys      GAME_VAR(DWORD, 0x007B8B10)     /* MEMORYSTATUS.dwAvailPhys */
#define g_sysInfo_freePage      GAME_VAR(DWORD, 0x007B8B14)     /* MEMORYSTATUS.dwAvailPageFile (traced as "virtual") */
#define g_cpuNotIntel           GAME_VAR(DWORD, 0x007B8B34)     /* set when the vendor is not "GenuineIntel" */
#define g_cpuStepping           GAME_VAR(uint8_t, 0x007B8B38)   /* CPUID(1) stepping (low 4 bits) */
#define g_cpuModel              GAME_VAR(uint8_t, 0x007B8B39)   /* CPUID(1) model */
#define g_cpuVendor             ((char *)0x0065401C)            /* 12 bytes: CPUID(0) ebx, edx, ecx */
#define g_cpuFamily             GAME_VAR(uint16_t, 0x0065403A)  /* CPUID(1) family */
#define g_osNameTable           ((MsvcString *)0x007B8A28)      /* std::string names of the OS types, 16 bytes each */

/* 0x4e36f0 - the CPUID instruction exists: EFLAGS bit 21 can be changed */
bool CC_CDECL S4R_CpuidSupported()
{
    uint32_t diff;
    uint32_t orig;
    __asm__ __volatile__(
        "pushfl\n\t"
        "popl %1\n\t"                /* orig = EFLAGS */
        "movl %1, %0\n\t"
        "xorl $0x200000, %0\n\t"     /* flip ID */
        "pushl %0\n\t"
        "popfl\n\t"
        "pushfl\n\t"
        "popl %0\n\t"
        "xorl %1, %0\n\t"            /* diff = new EFLAGS ^ orig */
        : "=&r"(diff), "=&r"(orig)
        :
        : "cc", "memory");
    return diff != 0;
}

/* CPUID with leaf in eax; eax, ebx, edx, ecx are returned in r[0..3] */
static void S4R_Cpuid(uint32_t leaf, uint32_t r[4])
{
    __asm__ __volatile__("cpuid"
                         : "=a"(r[0]), "=b"(r[1]), "=d"(r[2]), "=c"(r[3])
                         : "a"(leaf));
}

/* 0x4e3520 - vendor string into g_cpuVendor (and g_cpuNotIntel), returns EDX of CPUID(1), or 0 without CPUID */
uint32_t CC_CDECL S4R_CpuFeatures()
{
    if (!S4R_CpuidSupported())
        return 0;

    uint32_t r[4];
    S4R_Cpuid(0, r);
    *(uint32_t *)(g_cpuVendor + 0) = r[1];  /* ebx */
    *(uint32_t *)(g_cpuVendor + 4) = r[2];  /* edx */
    *(uint32_t *)(g_cpuVendor + 8) = r[3];  /* ecx */
    static const char kGenuineIntel[] = "GenuineIntel";
    for (int i = 0; i < 12; i++) {
        if (g_cpuVendor[i] != kGenuineIntel[i])
            g_cpuNotIntel = 1;
    }

    S4R_Cpuid(1, r);
    return r[2];
}

/* 0x4e2b60 - the OS is Windows NT 4 or later (or Windows 95/98/ME at major 4), any platform but 0 */
bool CC_CDECL S4R_IsSupportedOS()
{
    DWORD platform = g_sysInfo_platformId;
    if (platform == 2 || platform == 1)
        return (int)g_sysInfo_major >= 4;
    return platform != 0;
}

/* 0x4e2d70 - GetVersionEx and the derived OS type in g_sysInfo_osType (index into the names at 0x7B8A28) */
bool CC_CDECL S4R_CheckOS()
{
    OSVERSIONINFOA osvi;
    memset(&osvi, 0, sizeof osvi);      /* 0x94 bytes, as the original clears them */
    osvi.dwOSVersionInfoSize = 0x94;

    if (!GetVersionExA(&osvi)) {
        g_sysInfo_platformId = (DWORD)-1;
        g_sysInfo_major      = (DWORD)-1;
        g_sysInfo_minor      = (DWORD)-1;
        return false;
    }

    g_sysInfo_platformId = osvi.dwPlatformId;
    g_sysInfo_minor      = osvi.dwMinorVersion;
    g_sysInfo_major      = osvi.dwMajorVersion;

    unsigned len = (unsigned)strlen(osvi.szCSDVersion);
    g_sysInfo_csd.Assign(osvi.szCSDVersion, len);

    DWORD major = osvi.dwMajorVersion;
    DWORD minor = osvi.dwMinorVersion;
    switch (osvi.dwPlatformId) {
    case 0: /* Win32s */
        g_sysInfo_osType = 1;
        break;
    case 1: /* Windows 95 / 98 / ME: 4.0 with minor 0 is 95, anything later is 98/ME */
        g_sysInfo_osType = (major > 4 || (major == 4 && minor > 0)) ? 4 : 3;
        break;
    case 2: /* Windows NT */
        if (major == 3)
            g_sysInfo_osType = 9;
        else if (major == 4)
            g_sysInfo_osType = 10;
        else if (major == 5)
            g_sysInfo_osType = 8;
        else
            g_sysInfo_osType = (major <= 5) ? 0 : 7; /* 0 only for majors 0..2 here */
        break;
    default:
        g_sysInfo_osType = 0;
        break;
    }
    return true;
}

/* 0x4e2f80 - processor: the speed (FUN_004e30e0), the processor count (GetSystemInfo) and MMX (CPUID(1) edx bit 23).
 * The registry values "~MHz", "~Mhz" and "~mhz" of the first processor are read as well; the original never uses them. */
bool CC_CDECL S4R_CheckCPU()
{
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0,
                      KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD data = 0;
        DWORD size = 4;
        if (RegQueryValueExA(hKey, "~MHz", NULL, NULL, (LPBYTE)&data, &size) == ERROR_SUCCESS) {
            /* the original passes an uninitialised stack slot as size here (its results are unused) */
            size = 4;
            if (RegQueryValueExA(hKey, "~Mhz", NULL, NULL, (LPBYTE)&data, &size) == ERROR_SUCCESS) {
                size = 4;
                RegQueryValueExA(hKey, "~mhz", NULL, NULL, (LPBYTE)&data, &size);
            }
        }
        RegCloseKey(hKey);
    }

    uint32_t speed[4];
    uint32_t *result = FUN_004e30e0_CpuSpeed(speed, 0);     /* CPU speed measurement, still original */
    g_sysInfo_cpuSpeed = result[3];

    SYSTEM_INFO si;
    memset(&si, 0, sizeof si);
    GetSystemInfo(&si);
    g_sysInfo_numCPUs = si.dwNumberOfProcessors;

    g_sysInfo_hasMMX = (char)((S4R_CpuFeatures() >> 23) & 1);
    return true;
}

/* 0x4e3080 - memory sizes. dwLength stays 0 as in the original (GlobalMemoryStatus does not check it) */
bool CC_CDECL S4R_CheckMemory()
{
    MEMORYSTATUS ms;
    memset(&ms, 0, sizeof ms);
    GlobalMemoryStatus(&ms);
    g_sysInfo_totalPhys = ms.dwTotalPhys;
    g_sysInfo_freePhys  = ms.dwAvailPhys;
    g_sysInfo_totalPage = ms.dwTotalPageFile;
    g_sysInfo_freePage  = ms.dwAvailPageFile;
    return true;
}

/* 0x4e30d0 - a stub that returns TRUE; CheckSystem calls it and ignores the result (nothing else to do) */
bool CC_CDECL S4R_CheckSystemStub()
{
    return true;
}

/* 0x4e2b90 - the "SYSTEM INFORMATION" block of the trace (BBSupportTracePrintF level 1) */
void CC_CDECL S4R_TraceSystemInfo()
{
    BBSupportTracePrintF(1, "=====================================================================");
    BBSupportTracePrintF(1, "SYSTEM INFORMATION");
    BBSupportTracePrintF(1, "---------------------------------------------------------------------");
    BBSupportTracePrintF(1, "CPU Vendor: %s", g_cpuVendor);
    BBSupportTracePrintF(1, "CPU Family: %d", (int)g_cpuFamily);
    BBSupportTracePrintF(1, "CPU Model : %d", (int)g_cpuModel);
    BBSupportTracePrintF(1, "CPU Steppg: %d", (int)g_cpuStepping);
    BBSupportTracePrintF(1, "# of CPUs : %d", (int)g_sysInfo_numCPUs);
    BBSupportTracePrintF(1, "CPU Speed : %d", (int)g_sysInfo_cpuSpeed);
    BBSupportTracePrintF(1, "MMX Ext.  : %s", g_sysInfo_hasMMX ? "Yes" : "No");
    BBSupportTracePrintF(1, "");
    BBSupportTracePrintF(1, "OPERATING SYSTEM INFORMATION");
    BBSupportTracePrintF(1, "---------------------------------------------------------------------");
    MsvcString *osName = &g_osNameTable[g_sysInfo_osType];
    BBSupportTracePrintF(1, "Detected OS: %s", osName->CStr());
    BBSupportTracePrintF(1, "VersionMajor: %d", (int)g_sysInfo_major);
    BBSupportTracePrintF(1, "VersionMinor: %d", (int)g_sysInfo_minor);
    BBSupportTracePrintF(1, "Additional Info: %s", g_sysInfo_csd.CStr());
    BBSupportTracePrintF(1, "");
    BBSupportTracePrintF(1, "MEMORY INFORMATION");
    BBSupportTracePrintF(1, "---------------------------------------------------------------------");
    /* the megabytes: the physical total gets one more (original), the page-file values are traced as "virtual" */
    BBSupportTracePrintF(1, "Total Physical Memory: %d MBytes", (int)((g_sysInfo_totalPhys >> 20) + 1));
    BBSupportTracePrintF(1, "Free  Physical Memory: %d MBytes", (int)(g_sysInfo_freePhys >> 20));
    BBSupportTracePrintF(1, "Total Virtual  Memory: %d MBytes", (int)(g_sysInfo_totalPage >> 20));
    BBSupportTracePrintF(1, "Free  Virtual  Memory: %d MBytes", (int)(g_sysInfo_freePage >> 20));
    BBSupportTracePrintF(1, "=====================================================================");
}

/* 0x5824d0 - a message box with the error text, owned by the topmost popup of the active window */
void CC_CDECL S4R_ShowFatalError(const char *text)
{
    HWND owner = NULL;
    HWND active = GetActiveWindow();
    if (active != NULL)
        owner = GetLastActivePopup(active);
    util::ShowMessage(owner, text, (LPCSTR)0x00651AB4, 0x52010);
}
