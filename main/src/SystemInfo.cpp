/**
 * @file SystemInfo.cpp
 * @brief -
 * @details
 *   the system checks of the start-up: GetVersionEx and the OS type (0x4E2D70), IsSupportedOS (0x4E2B60), the processor (CheckCPU 0x4E2F80 with the CPUID vendor and features 0x4E3520, 0x4E36F0), the CPU speed (0x4E30E0), the memory (0x4E3080), the trace of all of it (0x4E2B90), and the stub 0x4E30D0. The CPU type (0x4E34C0) and the timing loop (0x4E31B0) are CpuProbe::CpuType and CpuProbe::SpeedLoop (CpuProbe.cpp). The TSC and CMOS timing helpers 0x4E3290 and 0x4E3590 are CpuProbe::TscSpeed and CpuProbe::CmosSpeed. Still original: the CMOS seconds read 0x4E3910 (the CPU flag probes are rebuilt in CpuProbe.cpp)
 */

/*
 * SystemInfo.cpp - the system checks of the start-up (CheckSystem in startup.cpp calls them):
 * the Windows version, the processor (CPUID vendor and features), the memory, and the trace of it all.
 * Every function documents the original address it replaces. The globals are the ones CheckSystem
 * clears (util::SSystemInfo::Block(), 0x7B8AD8 .. 0x7B8B33).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "util/MessageBox.hpp"
#include "CpuProbe.hpp"
#include "util/SSystemInfo.hpp"
#include "BBSupportImports.h"

using msvc6::MsvcString;

// Origin (inferred): hand-written asm (popfd/pushfd are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original listing 0x004E36F0 (19 insns):
//  004E36F0  push ebp
//  004E36F1  mov ebp, esp
//  004E36F3  push ecx
//  004E36F4  mov dword ptr [ebp - 4], 1
//  004E36FB  pushfd
//  004E36FC  pop eax
//  004E36FD  mov ecx, eax
//  004E36FF  xor eax, 0x200000
//  004E3704  push eax
//  004E3705  popfd
//  004E3706  pushfd
//  004E3707  pop eax
//  004E3708  xor eax, ecx
//  004E370A  jne 0x4e3713
//  004E370C  mov dword ptr [ebp - 4], 0
//  004E3713  mov ax, word ptr [ebp - 4]
//  004E3717  mov esp, ebp
//  004E3719  pop ebp
//  004E371A  ret
/* 0x4e36f0 - the CPUID instruction exists: EFLAGS bit 21 can be changed */
uint16_t CC_CDECL S4R_CpuidSupported()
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

// Origin (inferred): hand-written asm (cpuid are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original listing 0x004E3520 (43 insns):
//  004E3520  push ebp
//  004E3521  mov ebp, esp
//  004E3523  push ecx
//  004E3524  push esi
//  004E3525  xor esi, esi
//  004E3527  mov dword ptr [ebp - 4], esi
//  004E352A  call 0x4e36f0
//  004E352F  test ax, ax
//  004E3532  je 0x4e3587
//  004E3534  push ebx
//  004E3535  xor eax, eax
//  004E3537  cpuid
//  004E3539  mov dword ptr [0x65401c], ebx
//  004E353F  mov dword ptr [0x654020], edx
//  004E3545  mov dword ptr [0x654024], ecx
//  004E354B  xor eax, eax
//  004E354D  mov ecx, 1
//  004E3552  mov dl, byte ptr [eax + 0x65401c]
//  004E3558  mov bl, byte ptr [eax + 0x65402c]
//  004E355E  cmp dl, bl
//  004E3560  je 0x4e3568
//  004E3562  mov dword ptr [0x7b8b34], ecx
//  004E3568  inc eax
//  004E3569  cmp eax, 0xc
//  004E356C  jl 0x4e3552
//  004E356E  cmp eax, 1
//  004E3571  jl 0x4e357b
//  004E3573  xor eax, eax
//  004E3575  inc eax
//  004E3576  cpuid
//  004E3578  mov dword ptr [ebp - 4], edx
//  004E357B  mov eax, dword ptr [ebp - 4]
//  004E357E  mov eax, dword ptr [ebp - 4]
//  004E3581  pop ebx
//  004E3582  pop esi
//  004E3583  mov esp, ebp
//  004E3585  pop ebp
//  004E3586  ret
//  004E3587  mov eax, esi
//  004E3589  pop esi
//  004E358A  mov esp, ebp
//  004E358C  pop ebp
//  004E358D  ret
/* CPUID with leaf in eax; eax, ebx, edx, ecx are returned in r[0..3] */
static void S4R_Cpuid(uint32_t leaf, uint32_t r[4])
{
    __asm__ __volatile__("cpuid"
                         : "=a"(r[0]), "=b"(r[1]), "=d"(r[2]), "=c"(r[3])
                         : "a"(leaf));
}

/* 0x4e3520 - vendor string into CpuProbe::Vendor() (and CpuProbe::NotIntel()), returns EDX of CPUID(1), or 0 without CPUID */
uint32_t CC_CDECL S4R_CpuFeatures()
{
    if (!S4R_CpuidSupported())
        return 0;

    uint32_t r[4];
    S4R_Cpuid(0, r);
    *(uint32_t *)(CpuProbe::Vendor() + 0) = r[1];  /* ebx */
    *(uint32_t *)(CpuProbe::Vendor() + 4) = r[2];  /* edx */
    *(uint32_t *)(CpuProbe::Vendor() + 8) = r[3];  /* ecx */
    static const char kGenuineIntel[] = "GenuineIntel";
    for (int i = 0; i < 12; i++) {
        if (CpuProbe::Vendor()[i] != kGenuineIntel[i])
            CpuProbe::NotIntel() = 1;
    }

    S4R_Cpuid(1, r);
    return r[2];
}

/* 0x4e2b60 - the OS is Windows NT 4 or later (or Windows 95/98/ME at major 4), any platform but 0 */
bool CC_CDECL S4R_IsSupportedOS()
{
    DWORD platform = util::SSystemInfo::PlatformId();
    if (platform == 2 || platform == 1)
        return (int)util::SSystemInfo::Major() >= 4;
    return platform != 0;
}

/* 0x4e2d70 - GetVersionEx and the derived OS type in util::SSystemInfo::OsType() (index into the names at 0x7B8A28) */
bool CC_CDECL S4R_CheckOS()
{
    OSVERSIONINFOA osvi;
    memset(&osvi, 0, sizeof osvi);      /* 0x94 bytes, as the original clears them */
    osvi.dwOSVersionInfoSize = 0x94;

    if (!GetVersionExA(&osvi)) {
        util::SSystemInfo::PlatformId() = (DWORD)-1;
        util::SSystemInfo::Major()      = (DWORD)-1;
        util::SSystemInfo::Minor()      = (DWORD)-1;
        return false;
    }

    util::SSystemInfo::PlatformId() = osvi.dwPlatformId;
    util::SSystemInfo::Minor()      = osvi.dwMinorVersion;
    util::SSystemInfo::Major()      = osvi.dwMajorVersion;

    unsigned len = (unsigned)strlen(osvi.szCSDVersion);
    util::SSystemInfo::Csd().Assign(osvi.szCSDVersion, len);

    DWORD major = osvi.dwMajorVersion;
    DWORD minor = osvi.dwMinorVersion;
    switch (osvi.dwPlatformId) {
    case 0: /* Win32s */
        util::SSystemInfo::OsType() = 1;
        break;
    case 1: /* Windows 95 / 98 / ME: 4.0 with minor 0 is 95, anything later is 98/ME */
        util::SSystemInfo::OsType() = (major > 4 || (major == 4 && minor > 0)) ? 4 : 3;
        break;
    case 2: /* Windows NT */
        if (major == 3)
            util::SSystemInfo::OsType() = 9;
        else if (major == 4)
            util::SSystemInfo::OsType() = 10;
        else if (major == 5)
            util::SSystemInfo::OsType() = 8;
        else
            util::SSystemInfo::OsType() = (major <= 5) ? 0 : 7; /* 0 only for majors 0..2 here */
        break;
    default:
        util::SSystemInfo::OsType() = 0;
        break;
    }
    return true;
}

/* 0x4e30e0 (cdecl; ret 0; eax = out): the CPU speed measurement. out receives four dwords (the result of the timing helper
 * 0x4E3290 for ms == 0, of 0x4E3590 for ms < 0 or ms > 150 with bit 4 of the CPUID features set, else of 0x4E31B0 with the
 * period 4000 * ms, 4000000 for ms <= 0); zeros when the CPU type is below 3 (286 and older).
 * Bug of the original kept (BUGS.md 233): for ms > 150 the period passed to 0x4E31B0 is the out pointer itself ([esp+0x28]),
 * not a count. Not reachable: CheckCPU passes ms = 0. */
uint32_t *CC_CDECL S4R_CpuSpeed(uint32_t *out, int ms)
{
    uint32_t local[4];
    /* 0x4e34c0 (CpuProbe::CpuType, cdecl, no arguments): the CPU type; only its low word is tested (cmp word [esp+0x10], 3) */
    const uint32_t cpuType = CpuProbe::CpuType();
    /* 0x4e3520: the CPUID(1) feature dword, or 0 without CPUID; only its low byte is tested (test al, 0x10) */
    const uint32_t features = S4R_CpuFeatures();

    uint32_t period;
    bool inRange = false;       /* edi: 1 for 0 < ms <= 150 */
    if (ms > 0) {
        if (ms <= 150) {
            period = (uint32_t)ms * 4000u;   /* lea x5, x5, x5, shl 5 = 4000 * ms */
            inRange = true;
        } else {
            period = (uint32_t)(uintptr_t)out;  /* [esp+0x28] = the first argument (see the bug above) */
        }
    } else {
        period = 4000000u;          /* 0x3d0900 */
    }

    uint32_t *r;
    if ((features & 0x10) && !inRange) {
        if (ms == 0)
            r = CpuProbe::TscSpeed(local);      /* 0x4e3290 */
        else
            r = CpuProbe::CmosSpeed(local);     /* 0x4e3590 */
    } else if ((uint16_t)cpuType >= 3) {
        /* 0x4e31b0 (CpuProbe::SpeedLoop, cdecl; out, period; ret 0): the timing loop, returns its out pointer */
        r = CpuProbe::SpeedLoop(local, period);
    } else {
        /* 0x4e318d: the CPU type is below 3, the out block is zero */
        out[0] = 0;
        out[1] = 0;
        out[2] = 0;
        out[3] = 0;
        return out;
    }

    out[0] = r[0];
    out[1] = r[1];
    out[2] = r[2];
    out[3] = r[3];
    return out;
}

/* 0x4e2f80 - processor: the speed (S4R_CpuSpeed, 0x4E30E0), the processor count (GetSystemInfo) and MMX (CPUID(1) edx bit 23).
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
    uint32_t *result = S4R_CpuSpeed(speed, 0);     /* CPU speed measurement (0x4E30E0) */
    util::SSystemInfo::CpuSpeed() = result[3];

    SYSTEM_INFO si;
    memset(&si, 0, sizeof si);
    GetSystemInfo(&si);
    util::SSystemInfo::NumCPUs() = si.dwNumberOfProcessors;

    util::SSystemInfo::HasMMX() = (char)((S4R_CpuFeatures() >> 23) & 1);
    return true;
}

/* 0x4e3080 - memory sizes. dwLength stays 0 as in the original (GlobalMemoryStatus does not check it) */
bool CC_CDECL S4R_CheckMemory()
{
    MEMORYSTATUS ms;
    memset(&ms, 0, sizeof ms);
    GlobalMemoryStatus(&ms);
    util::SSystemInfo::TotalPhys() = ms.dwTotalPhys;
    util::SSystemInfo::FreePhys()  = ms.dwAvailPhys;
    util::SSystemInfo::TotalPage() = ms.dwTotalPageFile;
    util::SSystemInfo::FreePage()  = ms.dwAvailPageFile;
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
    BBSupportTracePrintF(1, "CPU Vendor: %s", CpuProbe::Vendor());
    BBSupportTracePrintF(1, "CPU Family: %d", (int)CpuProbe::Family());
    BBSupportTracePrintF(1, "CPU Model : %d", (int)CpuProbe::Model());
    BBSupportTracePrintF(1, "CPU Steppg: %d", (int)CpuProbe::Stepping());
    BBSupportTracePrintF(1, "# of CPUs : %d", (int)util::SSystemInfo::NumCPUs());
    BBSupportTracePrintF(1, "CPU Speed : %d", (int)util::SSystemInfo::CpuSpeed());
    BBSupportTracePrintF(1, "MMX Ext.  : %s", util::SSystemInfo::HasMMX() ? "Yes" : "No");
    BBSupportTracePrintF(1, "");
    BBSupportTracePrintF(1, "OPERATING SYSTEM INFORMATION");
    BBSupportTracePrintF(1, "---------------------------------------------------------------------");
    MsvcString *osName = &util::SSystemInfo::OsNames()[util::SSystemInfo::OsType()];
    BBSupportTracePrintF(1, "Detected OS: %s", osName->CStr());
    BBSupportTracePrintF(1, "VersionMajor: %d", (int)util::SSystemInfo::Major());
    BBSupportTracePrintF(1, "VersionMinor: %d", (int)util::SSystemInfo::Minor());
    BBSupportTracePrintF(1, "Additional Info: %s", util::SSystemInfo::Csd().CStr());
    BBSupportTracePrintF(1, "");
    BBSupportTracePrintF(1, "MEMORY INFORMATION");
    BBSupportTracePrintF(1, "---------------------------------------------------------------------");
    /* the megabytes: the physical total gets one more (original), the page-file values are traced as "virtual" */
    BBSupportTracePrintF(1, "Total Physical Memory: %d MBytes", (int)((util::SSystemInfo::TotalPhys() >> 20) + 1));
    BBSupportTracePrintF(1, "Free  Physical Memory: %d MBytes", (int)(util::SSystemInfo::FreePhys() >> 20));
    BBSupportTracePrintF(1, "Total Virtual  Memory: %d MBytes", (int)(util::SSystemInfo::TotalPage() >> 20));
    BBSupportTracePrintF(1, "Free  Virtual  Memory: %d MBytes", (int)(util::SSystemInfo::FreePage() >> 20));
    BBSupportTracePrintF(1, "=====================================================================");
}

/* 0x5824d0 - a message box with the error text, owned by the topmost popup of the active window */
void CC_CDECL S4R_ShowFatalError(const char *text)
{
    HWND owner = NULL;
    HWND active = GetActiveWindow();
    if (active != NULL)
        owner = GetLastActivePopup(active);
    util::ShowMessage(owner, text, (LPCSTR)EXE_ADDRESS(0x00651AB4), 0x52010);
}
