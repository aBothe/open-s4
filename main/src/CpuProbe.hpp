/* CpuProbe.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The CPU helpers of the start-up that SystemInfo.cpp (the speed measurement and CheckCPU) calls: the flag probes that tell
 * an 8086, a 286 and a 386 from later CPUs, the vendor and family (CPUID), and the time-stamp counter helpers of the speed
 * measurement. The class is new (a guess by job: the original has no class for these free helpers; SystemInfo.cpp keeps the
 * rest of the start-up). The class has no fields: the results go to the globals the original writes (see CpuProbe.cpp).
 */
#ifndef S4R_CPUPROBE_HPP
#define S4R_CPUPROBE_HPP

#include "msvc6.h"

class CpuProbe {
public:
    /* 0x4E3720 (cdecl, no arguments; ret 0; the word in ax): 0 when the top four bits of FLAGS are all set and cannot be
     * cleared (an 8086), else 0xFFFF. */
    static uint16_t Flags8086();

    /* 0x4E3770 (cdecl, no arguments; ret 0; the word in ax): 2 when the top four bits of FLAGS cannot be set (a 286 in real
     * mode), else 0xFFFF. */
    static uint16_t Flags286();

    /* 0x4E3810 (cdecl, no arguments; ret 0; the word in ax): the CPUID(0) vendor is compared with "GenuineIntel" (the global
     * g_cpuNotIntel is set on a difference; the vendor string itself is not stored here), then CPUID(1) fills the stepping,
     * the model and the family globals. Returns the family. */
    static uint16_t VendorAndFamily();

    /* 0x4E3930 (cdecl, two stack arguments: the high and the low dword pointers; ret 0; eax = the low dword): RDTSC */
    static uint32_t ReadTimestamp(uint32_t *hi, uint32_t *lo);

    /* 0x4E3960 (cdecl, six stack arguments; ret 0; eax = the low dword of the result): the 64-bit difference a - b, where
     * a = (aHigh, aLow) and b = (bHigh, bLow); the result's high and low dwords go to the two out pointers. */
    static uint32_t Subtract64(uint32_t bHigh, uint32_t bLow, uint32_t aHigh, uint32_t aLow, uint32_t *outHigh, uint32_t *outLow);

    /* 0x4E37C0 (cdecl, no arguments; ret 0; the word in ax): 3 when the EFLAGS AC bit (0x40000) cannot be changed (an 386),
     * else 0xFFFF. The stack pointer is aligned around the probe as the original does (in the asm). */
    static uint16_t AcFlagProbe();

    /* 0x4E38D0 (cdecl, no arguments; ret 0; eax = 0 or 1): 16-bit DIV of 0x5555 by 2, then the carry flag after a branch on ZF.
     * The DIV leaves its flags undefined, so the result is whatever the CPU leaves in ZF (a CPU probe, kept in the asm). */
    static uint32_t DivFlagProbe();

    /* 0x4E34C0 (cdecl, no arguments; ret 0; eax = the CPU type): the CPUID check, then VendorAndFamily when CPUID exists,
     * else the 8086 / 286 / 386 probes (type 4 when none of them matches). bit 15 is set when the vendor is not Intel.
     * Only the low word is used by the caller. */
    static uint32_t CpuType();

    /* 0x4E31B0 (cdecl, out and period; ret 0; eax = out): the timing loop of the speed measurement. Ten rounds of 4000 spins
     * between two QueryPerformanceCounter reads, the smallest low-dword delta (esi) is kept; out gets period, the scaled tick
     * count, period / ticks and that quotient rounded. Without a performance frequency all four dwords are zero. */
    static uint32_t *SpeedLoop(uint32_t *out, uint32_t period);

    /* 0x4E3290 (cdecl, one stack argument: out; ret 0; eax = out): the speed measurement by the performance counter and RDTSC
     * (the ms == 0 case of CPU speed when CPUID(1) has the TSC bit). Each round waits for the counter to move 50 ticks, then
     * counts 1000 ticks with RDTSC readings at both ends; the TSC delta and the counter ticks are summed over the rounds and the
     * rounds repeat until the three last ratios agree (at least 3, at most 20 rounds). out gets the TSC sum, the counter sum,
     * the quotient of the two sums and that quotient rounded. Without a performance frequency all four dwords are zero. */
    static uint32_t *TscSpeed(uint32_t *out);

    /* 0x4E3590 (cdecl, one stack argument: out; ret 0; eax = out): the speed measurement from the CMOS seconds (port 0x70/0x71,
     * read by 0x4E3910). Waits for the seconds to change, takes RDTSC, waits for the next change and takes RDTSC again. out gets
     * the TSC delta, 1000000 times the seconds passed, the TSC delta / 1000000 (MHz) and that quotient rounded by the tenths of
     * the delta / 100000. */
    static uint32_t *CmosSpeed(uint32_t *out);

    /* 0x4E3910 (cdecl, no arguments; ret 0; eax = the byte read, upper bits zero): the CMOS seconds, register 0 of port 0x70,
     * read from port 0x71. Used by CmosSpeed. */
    static uint32_t ReadCmosSeconds();

    /* the CPU globals the start-up fills (SystemInfo.cpp reads them, CpuProbe.cpp writes the stepping, model and family) */
    static unsigned long &NotIntel() { return GAME_VAR(unsigned long, EXE_ADDRESS(0x007B8B34)); } /* DWORD: set when the vendor is not "GenuineIntel" */
    static uint8_t &Stepping() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8B38)); }            /* CPUID(1) stepping (low 4 bits) */
    static uint8_t &Model() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8B39)); }               /* CPUID(1) model */
    static uint16_t &Family() { return GAME_VAR(uint16_t, EXE_ADDRESS(0x0065403A)); }            /* CPUID(1) family */
    static char *Vendor() { return reinterpret_cast<char *>(EXE_ADDRESS(0x0065401C)); }          /* 12 bytes: CPUID(0) ebx, edx, ecx */
};

/* hook thunks (CpuProbe.cpp): the original calling conventions */
uint16_t CC_CDECL S4R_CpuProbe_Flags8086();                 /* 0x4E3720 */
uint16_t CC_CDECL S4R_CpuProbe_Flags286();                  /* 0x4E3770 */
uint16_t CC_CDECL S4R_CpuProbe_AcFlagProbe();               /* 0x4E37C0 */
uint16_t CC_CDECL S4R_CpuProbe_VendorAndFamily();           /* 0x4E3810 */
uint32_t CC_CDECL S4R_CpuProbe_DivFlagProbe();              /* 0x4E38D0 */
uint32_t CC_CDECL S4R_CpuProbe_ReadTimestamp(uint32_t *hi, uint32_t *lo); /* 0x4E3930 */
uint32_t CC_CDECL S4R_CpuProbe_ReadCmosSeconds();                  /* 0x4E3910 */
uint32_t CC_CDECL S4R_CpuProbe_Subtract64(uint32_t bHigh, uint32_t bLow, uint32_t aHigh, uint32_t aLow,
                                          uint32_t *outHigh, uint32_t *outLow); /* 0x4E3960 */
uint32_t CC_CDECL S4R_CpuProbe_CpuType();                    /* 0x4E34C0 */
uint32_t *CC_CDECL S4R_CpuProbe_SpeedLoop(uint32_t *out, uint32_t period); /* 0x4E31B0 */
uint32_t *CC_CDECL S4R_CpuProbe_TscSpeed(uint32_t *out);      /* 0x4E3290 */
uint32_t *CC_CDECL S4R_CpuProbe_CmosSpeed(uint32_t *out);     /* 0x4E3590 */

#endif
