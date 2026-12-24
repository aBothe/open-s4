/*
 * CpuProbe.cpp - the CPU helpers of the start-up (see CpuProbe.hpp): the 8086 and 286 flag probes (0x4E3720, 0x4E3770),
 * the vendor and family (0x4E3810), RDTSC (0x4E3930) and the 64-bit difference (0x4E3960). The globals are the ones
 * SystemInfo.cpp reads (g_cpuNotIntel 0x7B8B34, g_cpuStepping 0x7B8B38, g_cpuModel 0x7B8B39, g_cpuFamily 0x65403A).
 */
#include "s4.h"
#include "CpuProbe.hpp"

namespace {

/* CPUID with leaf in eax; eax, ebx, edx, ecx are returned in r[0..3] */
void Cpuid(uint32_t leaf, uint32_t r[4])
{
    __asm__ __volatile__("cpuid"
                         : "=a"(r[0]), "=b"(r[1]), "=d"(r[2]), "=c"(r[3])
                         : "a"(leaf));
}

} /* namespace */

/* 0x4E3720: FLAGS with bits 0..11 kept and bits 12..15 cleared is loaded; the FLAGS read back decide the result */
uint16_t CpuProbe::Flags8086()
{
    uint16_t saved;
    uint16_t probe;
    __asm__ __volatile__(
        "pushfw\n\t"
        "popw %0\n\t"                 /* saved = FLAGS */
        "movw %0, %%ax\n\t"
        "andw $0x0fff, %%ax\n\t"
        "pushw %%ax\n\t"
        "popfw\n\t"                   /* bits 12..15 cleared */
        "pushfw\n\t"
        "popw %1\n\t"                 /* probe = FLAGS */
        "pushw %0\n\t"
        "popfw\n\t"                   /* FLAGS restored */
        : "=&r"(saved), "=&r"(probe)
        :
        : "ax", "cc", "memory");
    return ((probe & 0xf000) == 0xf000) ? 0 : 0xffff;
}

/* 0x4E3770: FLAGS with bits 12..15 set is loaded; the FLAGS read back decide the result (2 when they stay clear) */
uint16_t CpuProbe::Flags286()
{
    uint16_t saved;
    uint16_t probe;
    __asm__ __volatile__(
        "pushfw\n\t"
        "popw %0\n\t"                 /* saved = FLAGS */
        "movw %0, %%ax\n\t"
        "orw $0xf000, %%ax\n\t"
        "pushw %%ax\n\t"
        "popfw\n\t"                   /* bits 12..15 set */
        "pushfw\n\t"
        "popw %1\n\t"                 /* probe = FLAGS */
        "pushw %0\n\t"
        "popfw\n\t"                   /* FLAGS restored */
        : "=&r"(saved), "=&r"(probe)
        :
        : "ax", "cc", "memory");
    return ((probe & 0xf000) == 0) ? 2 : 0xffff;
}

/* 0x4E3810: the vendor of CPUID(0) is kept in locals (ebx, edx, ecx) and compared byte by byte with "GenuineIntel"; a
 * difference sets g_cpuNotIntel (a dword 1). CPUID(1) then gives the stepping (low 4 bits), the model (bits 4..7) and the
 * family (bits 8..11). The original's loop ends with eax = 12, so its "max leaf" test always passes: CPUID(1) always runs. */
uint16_t CpuProbe::VendorAndFamily()
{
    static const char kGenuineIntel[] = "GenuineIntel";

    uint32_t r[4];
    Cpuid(0, r);
    const uint32_t vendor[3] = {r[1], r[2], r[3]};   /* ebx, edx, ecx */
    const char *const text = reinterpret_cast<const char *>(vendor);
    for (int i = 0; i < 12; ++i) {
        if (text[i] != kGenuineIntel[i])
            GAME_VAR(uint32_t, 0x007B8B34) = 1;
    }

    Cpuid(1, r);
    GAME_VAR(uint8_t, 0x007B8B38) = (uint8_t)(r[0] & 0xf);          /* stepping */
    GAME_VAR(uint8_t, 0x007B8B39) = (uint8_t)((r[0] >> 4) & 0xf);   /* model */
    const uint16_t family = (uint16_t)((r[0] >> 8) & 0xf);
    GAME_VAR(uint16_t, 0x0065403A) = family;
    return family;
}

/* 0x4E3930: RDTSC; the high dword goes to *hi, the low dword to *lo and is returned in eax */
uint32_t CpuProbe::ReadTimestamp(uint32_t *hi, uint32_t *lo)
{
    uint32_t low;
    uint32_t high;
    __asm__ __volatile__("rdtsc" : "=a"(low), "=d"(high));
    *hi = high;
    *lo = low;
    return low;
}

/* 0x4E3960: a - b on 64 bits (the borrow of the low dword carries into the high one) */
uint32_t CpuProbe::Subtract64(uint32_t bHigh, uint32_t bLow, uint32_t aHigh, uint32_t aLow, uint32_t *outHigh, uint32_t *outLow)
{
    const uint64_t a = ((uint64_t)aHigh << 32) | aLow;
    const uint64_t b = ((uint64_t)bHigh << 32) | bLow;
    const uint64_t d = a - b;
    *outLow = (uint32_t)d;
    *outHigh = (uint32_t)(d >> 32);
    return *outLow;
}

/* 0x4E37C0: the stack pointer's low word is aligned (and sp, 0xfffc) around the probe and restored from bx; EFLAGS is read,
 * the AC bit flipped and read back; equal means the bit did not change (3), else 0xFFFF. The flags are restored at the end. */
uint16_t CpuProbe::AcFlagProbe()
{
    uint32_t result;
    __asm__ __volatile__(
        "movw %%sp, %%bx\n\t"
        "andw $0xfffc, %%sp\n\t"
        "pushfl\n\t"
        "popl %%eax\n\t"              /* eax = EFLAGS */
        "movl %%eax, %%ecx\n\t"
        "xorl $0x40000, %%eax\n\t"    /* flip AC */
        "pushl %%eax\n\t"
        "popfl\n\t"
        "pushfl\n\t"
        "popl %%eax\n\t"
        "xorl %%ecx, %%eax\n\t"       /* ZF: AC did not change */
        "movl $3, %0\n\t"             /* mov does not touch the flags */
        "je 1f\n\t"
        "movl $0xffff, %0\n\t"
        "1:\n\t"
        "pushl %%ecx\n\t"
        "popfl\n\t"                   /* EFLAGS restored */
        "movw %%bx, %%sp\n\t"
        : "=&r"(result)
        :
        : "eax", "ebx", "ecx", "cc", "memory");
    return (uint16_t)result;
}

/* 0x4E38D0: DIV 0x5555 by 2 (16 bits), then CF is set on the path taken when ZF is clear; the result is CF inverted, bit 0 */
uint32_t CpuProbe::DivFlagProbe()
{
    uint32_t result;
    __asm__ __volatile__(
        "movw $0x5555, %%ax\n\t"
        "xorw %%dx, %%dx\n\t"
        "movw $2, %%cx\n\t"
        "divw %%cx\n\t"
        "clc\n\t"
        "jne 1f\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "stc\n\t"
        "2:\n\t"
        "pushfw\n\t"
        "popw %%ax\n\t"
        "andb $1, %%al\n\t"
        "xorb $1, %%al\n\t"
        "movzbl %%al, %0\n\t"
        "andl $1, %0\n\t"
        : "=&r"(result)
        :
        : "ax", "cx", "dx", "cc", "memory");
    return result;
}

uint16_t CC_CDECL S4R_CpuProbe_AcFlagProbe()
{
    const uint16_t r = CpuProbe::AcFlagProbe();
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_CDECL S4R_CpuProbe_DivFlagProbe()
{
    const uint32_t r = CpuProbe::DivFlagProbe();
    S4R_NO_TAIL_JUMP();
    return r;
}

uint16_t CC_CDECL S4R_CpuProbe_Flags8086()
{
    const uint16_t r = CpuProbe::Flags8086();
    S4R_NO_TAIL_JUMP();
    return r;
}

uint16_t CC_CDECL S4R_CpuProbe_Flags286()
{
    const uint16_t r = CpuProbe::Flags286();
    S4R_NO_TAIL_JUMP();
    return r;
}

uint16_t CC_CDECL S4R_CpuProbe_VendorAndFamily()
{
    const uint16_t r = CpuProbe::VendorAndFamily();
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_CDECL S4R_CpuProbe_ReadTimestamp(uint32_t *hi, uint32_t *lo)
{
    const uint32_t r = CpuProbe::ReadTimestamp(hi, lo);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_CDECL S4R_CpuProbe_Subtract64(uint32_t bHigh, uint32_t bLow, uint32_t aHigh, uint32_t aLow,
                                          uint32_t *outHigh, uint32_t *outLow)
{
    const uint32_t r = CpuProbe::Subtract64(bHigh, bLow, aHigh, aLow, outHigh, outLow);
    S4R_NO_TAIL_JUMP();
    return r;
}
