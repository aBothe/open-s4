/*
 * CpuProbe.cpp - the CPU helpers of the start-up (see CpuProbe.hpp): the 8086 and 286 flag probes (0x4E3720, 0x4E3770),
 * the vendor and family (0x4E3810), RDTSC (0x4E3930) and the 64-bit difference (0x4E3960). The globals are the ones
 * SystemInfo.cpp reads (g_cpuNotIntel 0x7B8B34, g_cpuStepping 0x7B8B38, g_cpuModel 0x7B8B39, g_cpuFamily 0x65403A).
 */
#include "msvc6.h"
#include "SystemInfo.hpp"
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

// Origin (inferred): hand-written asm (popf/pushf are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original listing 0x004E3720 (24 insns):
//  004E3720  push ebp
//  004E3721  mov ebp, esp
//  004E3723  push ecx
//  004E3724  mov dword ptr [ebp - 4], 0xffff
//  004E372B  pushf
//  004E372D  pop ax
//  004E372F  mov cx, ax
//  004E3732  and ax, 0xfff
//  004E3736  push ax
//  004E3738  popf
//  004E373A  pushf
//  004E373C  pop ax
//  004E373E  and ax, 0xf000
//  004E3742  cmp ax, 0xf000
//  004E3746  mov word ptr [ebp - 4], 0
//  004E374C  je 0x4e3754
//  004E374E  mov word ptr [ebp - 4], 0xffff
//  004E3754  push cx
//  004E3756  popf
//  004E3758  mov ax, word ptr [ebp - 4]
//  004E375C  mov ax, word ptr [ebp - 4]
//  004E3760  mov esp, ebp
//  004E3762  pop ebp
//  004E3763  ret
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

// Origin (inferred): hand-written asm (popf/pushf are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original listing 0x004E3770 (25 insns):
//  004E3770  push ebp
//  004E3771  mov ebp, esp
//  004E3773  push ecx
//  004E3774  push ebx
//  004E3775  mov dword ptr [ebp - 4], 0xffff
//  004E377C  pushf
//  004E377E  pop cx
//  004E3780  mov bx, cx
//  004E3783  or cx, 0xf000
//  004E3788  push cx
//  004E378A  popf
//  004E378C  pushf
//  004E378E  pop ax
//  004E3790  and ax, 0xf000
//  004E3794  mov word ptr [ebp - 4], 2
//  004E379A  je 0x4e37a2
//  004E379C  mov word ptr [ebp - 4], 0xffff
//  004E37A2  push bx
//  004E37A4  popf
//  004E37A6  mov ax, word ptr [ebp - 4]
//  004E37AA  mov ax, word ptr [ebp - 4]
//  004E37AE  pop ebx
//  004E37AF  mov esp, ebp
//  004E37B1  pop ebp
//  004E37B2  ret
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
            NotIntel() = 1;
    }

    Cpuid(1, r);
    Stepping() = (uint8_t)(r[0] & 0xf);          /* stepping */
    CpuProbe::Model() = (uint8_t)((r[0] >> 4) & 0xf);   /* model */
    const uint16_t family = (uint16_t)((r[0] >> 8) & 0xf);
    Family() = family;
    return family;
}

// Origin (inferred): hand-written asm (rdtsc are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original listing 0x004E3930 (18 insns):
//  004E3930  push ebp
//  004E3931  mov ebp, esp
//  004E3933  sub esp, 8
//  004E3936  xor eax, eax
//  004E3938  mov dword ptr [ebp - 4], eax
//  004E393B  mov dword ptr [ebp - 8], eax
//  004E393E  rdtsc
//  004E3940  mov dword ptr [ebp - 8], eax
//  004E3943  mov dword ptr [ebp - 4], edx
//  004E3946  mov eax, dword ptr [ebp + 8]
//  004E3949  mov ecx, dword ptr [ebp - 4]
//  004E394C  mov edx, dword ptr [ebp + 0xc]
//  004E394F  mov dword ptr [eax], ecx
//  004E3951  mov eax, dword ptr [ebp - 8]
//  004E3954  mov dword ptr [edx], eax
//  004E3956  mov esp, ebp
//  004E3958  pop ebp
//  004E3959  ret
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

// Origin (inferred): hand-written asm (popfd/pushfd are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original listing 0x004E37C0 (29 insns):
//  004E37C0  push ebp
//  004E37C1  mov ebp, esp
//  004E37C3  push ecx
//  004E37C4  push ebx
//  004E37C5  mov dword ptr [ebp - 4], 0xffff
//  004E37CC  mov bx, sp
//  004E37CF  and sp, 0xfffc
//  004E37D3  pushfd
//  004E37D4  pop eax
//  004E37D5  mov ecx, eax
//  004E37D7  xor eax, 0x40000
//  004E37DC  push eax
//  004E37DD  popfd
//  004E37DE  pushfd
//  004E37DF  pop eax
//  004E37E0  xor eax, ecx
//  004E37E2  mov word ptr [ebp - 4], 3
//  004E37E8  je 0x4e37f0
//  004E37EA  mov word ptr [ebp - 4], 0xffff
//  004E37F0  push ecx
//  004E37F1  popfd
//  004E37F2  mov sp, bx
//  004E37F5  mov ax, word ptr [ebp - 4]
//  004E37F9  and eax, 0xffff
//  004E37FE  mov ax, word ptr [ebp - 4]
//  004E3802  pop ebx
//  004E3803  mov esp, ebp
//  004E3805  pop ebp
//  004E3806  ret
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

// Origin (inferred): hand-written asm (div/pushf are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original listing 0x004E38D0 (22 insns):
//  004E38D0  push ebp
//  004E38D1  mov ebp, esp
//  004E38D3  push ecx
//  004E38D4  mov dword ptr [ebp - 4], 0
//  004E38DB  mov ax, 0x5555
//  004E38DF  xor dx, dx
//  004E38E2  mov cx, 2
//  004E38E6  div cx
//  004E38E9  clc
//  004E38EA  jne 0x4e38ee
//  004E38EC  jmp 0x4e38ef
//  004E38EE  stc
//  004E38EF  pushf
//  004E38F1  pop ax
//  004E38F3  and al, 1
//  004E38F5  xor al, 1
//  004E38F7  mov word ptr [ebp - 4], ax
//  004E38FB  mov eax, dword ptr [ebp - 4]
//  004E38FE  and eax, 1
//  004E3901  mov esp, ebp
//  004E3903  pop ebp
//  004E3904  ret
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

// Origin (inferred): hand-written asm (in/out are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original listing 0x004E3910 (13 insns):
//  004E3910  push ebp
//  004E3911  mov ebp, esp
//  004E3913  push ecx
//  004E3914  mov dword ptr [ebp - 4], 0
//  004E391B  xor ax, ax
//  004E391E  out 0x70, al
//  004E3920  xor ax, ax
//  004E3923  in al, 0x71
//  004E3925  mov word ptr [ebp - 4], ax
//  004E3929  mov eax, dword ptr [ebp - 4]
//  004E392C  mov esp, ebp
//  004E392E  pop ebp
//  004E392F  ret
/* 0x4E3910 (cdecl, no arguments; ret 0; eax = the byte read, the upper bits zero): the CMOS register 0 (the seconds). The
 * index 0 goes to port 0x70 and the value comes from port 0x71; the original clears eax first, so only the low byte is set. */
uint32_t CpuProbe::ReadCmosSeconds()
{
    uint32_t value;
    __asm__ __volatile__(
        "xorl %%eax, %%eax\n\t"
        "outb %%al, $0x70\n\t"
        "xorl %%eax, %%eax\n\t"
        "inb $0x71, %%al\n\t"
        : "=a"(value)
        :
        : "cc", "memory");
    return value;
}

uint32_t CC_CDECL S4R_CpuProbe_ReadCmosSeconds()
{
    const uint32_t r = CpuProbe::ReadCmosSeconds();
    S4R_NO_TAIL_JUMP();
    return r;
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

/* the CPUID check of 0x4E36F0 (SystemInfo.cpp): its caller tests only ax, which is the 0 or 1 of the flag */
uint16_t CC_CDECL S4R_CpuidSupported();

/* 0x4E34C0: the CPU type. With CPUID the vendor and family probe (0x4E3810) gives it; without CPUID the 8086 probe (0x4E3720)
 * gives 0 or the 286 probe (0x4E3770) gives 2 or the 386 probe (0x4E37C0) gives 3, else 4. Bit 15 is set when the vendor
 * is not Intel (the DIV probe 0x4E38D0 stored it in g_cpuNotIntel on the path without CPUID). */
uint32_t CpuProbe::CpuType()
{
    uint32_t eax;
    if (S4R_CpuidSupported()) {
        eax = VendorAndFamily();
    } else {
        NotIntel() = DivFlagProbe() & 0xffff;
        eax = Flags8086();
        if (eax != 0) {
            eax = Flags286();
            if (eax != 2) {
                eax = AcFlagProbe();
                if (eax != 3)
                    eax = 4;
            }
        }
    }
    if (NotIntel() != 0)
        eax |= 0x8000u;     /* or ah, 0x80 */
    return eax;
}

// Origin (inferred): hand-written asm (div are not emitted by C codegen; the original is inline asm)
// Float->int: none
// Original 0x004E31B0-0x004E328A (95 insns, too long to list; end from ret + padding)
/* 0x4E31B0: the timing loop. Ten rounds of 4000 spins between two counter reads; the smallest low-dword delta is kept
 * (unsigned). The result is scaled to 100000 * ticks, divided by freq * 0.8 / 8 (the high dword of 0xCCCCCCCD * freq, shifted
 * by 3) and rounded by the remainder against freq / 2; then period / ticks is written with its rounding against ticks / 2.
 * out[0] = period, out[1] = ticks, out[2] = period / ticks, out[3] = that quotient rounded. */
uint32_t *CpuProbe::SpeedLoop(uint32_t *out, uint32_t period)
{
    LARGE_INTEGER freq;
    if (!QueryPerformanceFrequency(&freq)) {
        out[0] = 0;
        out[1] = 0;
        out[2] = 0;
        out[3] = 0;
        return out;
    }

    uint32_t minDelta = 0xffffffffu;    /* esi = -1 */
    for (int rep = 10; rep != 0; --rep) {
        LARGE_INTEGER t0;
        LARGE_INTEGER t1;
        QueryPerformanceCounter(&t0);
        /* the timed work, instruction by instruction: 4000 times bsf of 0x80000000. Its duration IS the measurement */
        __asm__ __volatile__(
            "movl $0x80000000, %%eax\n"
            "movw $4000, %%bx\n"
            "1:\n"
            "bsfl %%eax, %%ecx\n"
            "decw %%bx\n"
            "jne 1b"
            ::: "eax", "ebx", "ecx", "cc", "memory");
        QueryPerformanceCounter(&t1);
        const uint32_t delta = t1.LowPart - t0.LowPart;
        if (delta < minDelta)
            minDelta = delta;
    }

    const uint32_t f = freq.LowPart;                 /* ecx */
    const uint32_t scaled = (minDelta * 3125u) << 5;  /* five lea x5 steps, then shl 5: 100000 * minDelta */
    const uint32_t highMul = static_cast<uint32_t>((static_cast<uint64_t>(0xCCCCCCCDu) * f) >> 32);   /* mul ecx: edx */
    const uint32_t divisor = highMul >> 3;           /* edi */
    uint32_t ticks = scaled / divisor;               /* div edi: esi */
    if (ticks % f > (f >> 1))                        /* div ecx: edx; cmp edx, freq / 2 */
        ticks += 1;

    const uint32_t quotient = period / ticks;        /* div esi: eax (ecx, ebx) */
    const uint32_t rest     = period % ticks;        /* edx */
    uint32_t rounded = quotient;                     /* ecx */
    if (rest > (ticks >> 1))
        rounded += 1;

    out[0] = period;
    out[1] = ticks;
    out[2] = quotient;
    out[3] = rounded;
    return out;
}

namespace {

/* RDTSC, the low dword only (the timing loops of TscSpeed read it inline, as the original does) */
inline uint32_t ReadTscLow()
{
    uint32_t low;
    uint32_t high;
    __asm__ __volatile__("rdtsc" : "=a"(low), "=d"(high));
    return low;
}

/* the test of the CMOS loops of CmosSpeed: 0 while the seconds (cur) are the same as the reference (ref); signed compare,
 * and a wrap from 59 to 0 counts as ten steps */
uint32_t CmosStep(uint32_t cur, uint32_t ref)
{
    const int32_t c = static_cast<int32_t>(cur);
    const int32_t r = static_cast<int32_t>(ref);
    if (c >= r)
        return (c - r > 0) ? 1u : 0u;      /* setg al */
    return static_cast<uint32_t>(c - r + 10);
}

/* |3 * value - sum| > 3 (signed), the test of the convergence in TscSpeed */
bool FarFromThird(uint32_t value, uint32_t sum)
{
    const int32_t d = static_cast<int32_t>(3u * value - sum);
    const int32_t m = d >> 31;
    const int32_t a = (d ^ m) - m;         /* cdq; xor; sub: the absolute value */
    return a > 3;
}

} // namespace

/* 0x4E3290: the TSC speed measurement (see CpuProbe.hpp). The rounds run the original's instructions in order: a counter read,
 * the thread priority raised to time-critical for the rounds and restored after them, the waits (QueryPerformanceCounter with
 * an RDTSC after each read) and the 64-bit scaling with the magic divisor 0xCCCCCCCD * freq >> 35. */
uint32_t *CpuProbe::TscSpeed(uint32_t *out)
{
    LARGE_INTEGER freq;
    if (!QueryPerformanceFrequency(&freq)) {
        out[0] = 0;
        out[1] = 0;
        out[2] = 0;
        out[3] = 0;
        return out;
    }
    const uint32_t f = freq.LowPart;
    const HANDLE thread = GetCurrentThread();

    uint32_t sumTsc = 0;        /* [ebp-0xc]: the TSC deltas, summed over the rounds */
    uint32_t sumTicks = 0;      /* [ebp-0x10]: the scaled counter ticks, summed over the rounds */
    uint32_t carryEdi = 0;      /* edi entering a round: the retry path sets it to the previous rounded ratio */
    uint32_t lastRounded = 0;   /* ebx: the rounded ratio of the last round */
    uint32_t counter = 0;       /* [ebp-4]: the rounds started */

    for (;;) {
        ++counter;
        const uint32_t histEdi = carryEdi;      /* [ebp-0x14] */
        const uint32_t histEbx = lastRounded;   /* [ebp-8] */

        LARGE_INTEGER t0;
        LARGE_INTEGER now;
        QueryPerformanceCounter(&t0);
        const int prio = GetThreadPriority(thread);
        if (prio != 0x7fffffff)
            SetThreadPriority(thread, 15);      /* THREAD_PRIORITY_TIME_CRITICAL */

        uint32_t tscA;
        do {
            QueryPerformanceCounter(&now);
            tscA = ReadTscLow();
        } while (now.LowPart - t0.LowPart < 50u);

        t0.LowPart = now.LowPart;
        uint32_t tscB;
        do {
            QueryPerformanceCounter(&now);
            tscB = ReadTscLow();
        } while (now.LowPart - t0.LowPart < 1000u);

        if (prio != 0x7fffffff)
            SetThreadPriority(thread, prio);

        const uint32_t dTsc = tscB - tscA;                                   /* esi */
        const uint32_t d = 100000u * now.LowPart - 100000u * t0.LowPart;     /* edi before the divide */
        const uint32_t divisor = static_cast<uint32_t>((0xCCCCCCCDull * f) >> 32) >> 3;
        const uint32_t ticks = d / divisor;                                  /* edi: the counter ticks */
        sumTicks += ticks;
        sumTsc += dTsc;

        const uint32_t ticksRounded = (ticks % f > (f >> 1)) ? ticks + 1 : ticks;   /* edi after the rounding */
        uint32_t rounded = dTsc / ticksRounded;                              /* ebx */
        if (dTsc % ticksRounded > (ticksRounded >> 1))
            rounded += 1;
        lastRounded = rounded;

        const uint32_t sum = histEdi + histEbx + rounded;                    /* ecx */
        bool retry;
        if (counter < 3)
            retry = true;
        else if (counter >= 20)
            retry = false;
        else
            retry = FarFromThird(rounded, sum) || FarFromThird(histEbx, sum) || FarFromThird(histEdi, sum);
        if (!retry)
            break;
        carryEdi = histEbx;                                                  /* mov edi, [ebp-8] */
    }

    /* the result: the quotient of the sums, and that quotient rounded by its tenths */
    const uint32_t tsc = sumTsc;
    const uint32_t ticksSum = sumTicks;
    uint32_t tenths = (10u * tsc) / ticksSum;                                /* ecx */
    const uint32_t hundreds = (100u * tsc) / ticksSum;                       /* eax after the divide */
    const uint32_t fraction = hundreds - 10u * tenths;
    if (fraction >= 6)
        tenths += 1;
    const uint32_t quotient = tsc / ticksSum;                                /* eax */
    uint32_t quotientRounded = quotient;                                     /* edx */
    if (tenths - 10u * quotient >= 6)
        quotientRounded = quotient + 1;

    out[0] = tsc;
    out[1] = ticksSum;
    out[2] = quotient;
    out[3] = quotientRounded;
    return out;
}

/* 0x4E3590: the CMOS seconds measurement (see CpuProbe.hpp). Thread priority raised by one for the measurement, restored after
 * it. The result: n = TSC(second change) - TSC(first change), out[1] = 1000000 * (s2 - s1), out[2] = n / 1000000 (the MHz: magic
 * 0x431BDE83 with shift 18) and out[3] that rounded by the tenths of n / 100000 (magic 0x4F8B588F, a shift of 16 after the
 * (n - h) / 2 + h step). */
uint32_t *CpuProbe::CmosSpeed(uint32_t *out)
{
    const HANDLE thread = GetCurrentThread();
    const int prio = GetThreadPriority(thread);
    if (prio != 0x7fffffff)
        SetThreadPriority(thread, prio + 1);


    const uint32_t s0 = CpuProbe::ReadCmosSeconds();
    uint32_t s1;
    do {
        s1 = CpuProbe::ReadCmosSeconds();
    } while (CmosStep(s1, s0) == 0);

    uint32_t aHigh;
    uint32_t aLow;
    ReadTimestamp(&aHigh, &aLow);

    uint32_t s2;
    do {
        s2 = CpuProbe::ReadCmosSeconds();
    } while (CmosStep(s2, s1) == 0);

    uint32_t bHigh;
    uint32_t bLow;
    ReadTimestamp(&bHigh, &bLow);

    if (prio != 0x7fffffff)
        SetThreadPriority(thread, prio);

    const uint32_t n = bLow - aLow;                                          /* the low dword of the 64-bit difference */
    const uint32_t h1 = static_cast<uint32_t>((static_cast<uint64_t>(n) * 0x4F8B588Fu) >> 32);
    const uint32_t a = ((n - h1) >> 1) + h1;                                 /* ecx */
    const uint32_t h2 = static_cast<uint32_t>((static_cast<uint64_t>(n) * 0x431BDE83u) >> 32);
    const uint32_t quotient = h2 >> 18;                                      /* ebp */
    uint32_t quotientRounded = quotient;                                     /* edx */
    if (((a >> 16) - 10u * quotient) >= 6u)
        quotientRounded = quotient + 1;

    out[0] = n;
    out[1] = 1000000u * s2 - 1000000u * s1;
    out[2] = quotient;
    out[3] = quotientRounded;
    return out;
}

/* hook thunks of CpuType and SpeedLoop: the original calling conventions (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CpuProbe_CpuType()
{
    const uint32_t r = CpuProbe::CpuType();
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t *CC_CDECL S4R_CpuProbe_SpeedLoop(uint32_t *out, uint32_t period)
{
    uint32_t *const r = CpuProbe::SpeedLoop(out, period);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t *CC_CDECL S4R_CpuProbe_TscSpeed(uint32_t *out)
{
    uint32_t *const r = CpuProbe::TscSpeed(out);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t *CC_CDECL S4R_CpuProbe_CmosSpeed(uint32_t *out)
{
    uint32_t *const r = CpuProbe::CmosSpeed(out);
    S4R_NO_TAIL_JUMP();
    return r;
}
