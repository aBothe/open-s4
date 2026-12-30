/**
 * @file PerfTimer_Sweep7.cpp
 * @brief util::PerfTimer: ResetAfterFrequencySetup (0x59B030) and the two lap reports LapSummaryText (0x59B110) and
 *   LapHistoryText (0x59B1B0), which are x87 code in the original
 * @details
 *   0x59B030 keeps the frequency setup (0x59AEC0, through its hook) and then calls Reset; it returns this (eax).
 *   The two reports are written as inline asm: each is the original listing, copied line by line into a naked function, so
 *   the x87 steps and their 80-bit intermediates are the original's. The direct calls are made through eax (`mov eax, target`
 *   then `call eax`). The QueryPerformanceCounter and
 *   _snprintf calls go through the game's import table as in the original. Both reports are display only (the frame
 *   statistics), and the buffers (0xA32B80, 0xA32BC8) are the original's.
 */

#include "msvc6.h"
#include "util/PerfTimer.hpp"

/* 0x59B0D0, the callee of the two reports */
extern "C" __attribute__((used)) const void *const s4r_target_59B0D0 __asm__("s4r_target_59B0D0") =
    reinterpret_cast<const void *>(&S4R_PerfTimer_AverageLapMs);

namespace util {

/* 0x59B030 (original listing, to its last ret):
 *   0059b030 mov eax, dword ptr [0xa32cf0]
 *   0059b035 push esi
 *   0059b036 test eax, eax
 *   0059b038 mov esi, ecx
 *   0059b03a jne 0x59b041
 *   0059b03c call 0x59aec0
 *   0059b041 mov ecx, esi
 *   0059b043 call 0x59b050
 *   0059b048 mov eax, esi
 *   0059b04a pop esi
 *   0059b04b ret
 */
PerfTimer *PerfTimer::ResetAfterFrequencySetup()
{
    /* the frequency setup runs only while its flag (0xA32CF0) is 0 */
    if (FrequencyReady() == 0) {
        S4R_PerfTimer_SetupFrequency();
    }
    Reset();
    return this;
}

} /* namespace util */

/* hook entry point (thiscall, no argument, plain ret; returns this in eax) */
util::PerfTimer *CC_THISCALL S4R_PerfTimer_ResetAfterFrequencySetup(util::PerfTimer *self)
{
    util::PerfTimer *const result = self->ResetAfterFrequencySetup();
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {

/* 0x666CF8: the format of the lap summary (the buffer of 0xA32B80) */
const double kPercent = 0x1.9000000000000p+6; /* 100.0; 0x604F98 of the original */
const char kLapSummaryFormat[] = "%5i x %6.3f ms = %9.1f ms, %5.2f%%";
/* 0x666D1C: the format of the lap history (the buffer of 0xA32BC8) */
const char kLapHistoryFormat[] = "%i x %.3f ms = %.1f ms, %5.2f%% (%.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f)";

} /* namespace */

/* 0x59B110 LapSummaryText (thiscall, no argument, plain ret; x87) (original listing, to its last ret):
 *   0059b110 sub esp, 0x10
 *   0059b113 lea eax, [esp + 8]
 *   0059b117 push esi
 *   0059b118 mov esi, ecx
 *   0059b11a push eax
 *   0059b11b call dword ptr [0x5c1308]
 *   0059b121 mov ecx, dword ptr [esp + 0xc]
 *   0059b125 mov eax, dword ptr [esi]
 *   0059b127 mov edx, dword ptr [esi + 4]
 *   0059b12a sub ecx, eax
 *   0059b12c mov eax, dword ptr [esp + 0x10]
 *   0059b130 mov dword ptr [esp + 4], ecx
 *   0059b134 sbb eax, edx
 *   0059b136 test eax, eax
 *   0059b138 mov dword ptr [esp + 8], eax
 *   0059b13c jg 0x59b154
 *   0059b13e jl 0x59b144
 *   0059b140 test ecx, ecx
 *   0059b142 ja 0x59b154
 *   0059b144 mov dword ptr [esp + 4], 1
 *   0059b14c mov dword ptr [esp + 8], 0
 *   0059b154 fild qword ptr [esi + 8]
 *   0059b157 fild qword ptr [esp + 4]
 *   0059b15b sub esp, 8
 *   0059b15e mov ecx, esi
 *   0059b160 sub esp, 8
 *   0059b163 fdivr st(1)
 *   0059b165 fmul qword ptr [0x604f98]
 *   0059b16b fstp qword ptr [esp + 8]
 *   0059b16f fmul qword ptr [0xa32cc8]
 *   0059b175 fstp qword ptr [esp]
 *   0059b178 call 0x59b0d0
 *   0059b17d mov ecx, dword ptr [esi + 0xa0]
 *   0059b183 sub esp, 8
 *   0059b186 fstp qword ptr [esp]
 *   0059b189 push ecx
 *   0059b18a push 0x666cf8
 *   0059b18f push 0x40
 *   0059b191 push 0xa32b80
 *   0059b196 call dword ptr [0x5c1770]
 *   0059b19c add esp, 0x28
 *   0059b19f mov eax, 0xa32b80
 *   0059b1a4 pop esi
 *   0059b1a5 add esp, 0x10
 *   0059b1a8 ret
 */
/* hook entry point: naked, the whole body is the listing above (ecx = this, eax = s_lapSummaryText at the end) */
__attribute__((naked)) char *CC_THISCALL S4R_PerfTimer_LapSummaryText(util::PerfTimer *self)
{
    __asm__(".intel_syntax noprefix\n\t"
        "sub esp, 0x10\n\t"
        "lea eax, [esp + 8]\n\t"
        "push esi\n\t"
        "mov esi, ecx\n\t"
        "push eax\n\t"
        "call dword ptr [\"__imp__QueryPerformanceCounter@4\"]\n\t"
        "mov ecx, dword ptr [esp + 0xc]\n\t"
        "mov eax, dword ptr [esi]\n\t"
        "mov edx, dword ptr [esi + 4]\n\t"
        "sub ecx, eax\n\t"
        "mov eax, dword ptr [esp + 0x10]\n\t"
        "mov dword ptr [esp + 4], ecx\n\t"
        "sbb eax, edx\n\t"
        "test eax, eax\n\t"
        "mov dword ptr [esp + 8], eax\n\t"
        "jg .L59b110_59b154\n\t"
        "jl .L59b110_59b144\n\t"
        "test ecx, ecx\n\t"
        "ja .L59b110_59b154\n\t"
        ".L59b110_59b144:\n\t"
        "mov dword ptr [esp + 4], 1\n\t"
        "mov dword ptr [esp + 8], 0\n\t"
        ".L59b110_59b154:\n\t"
        "fild qword ptr [esi + 8]\n\t"
        "fild qword ptr [esp + 4]\n\t"
        "sub esp, 8\n\t"
        "mov ecx, esi\n\t"
        "sub esp, 8\n\t"
        "fdivr st(1)\n\t"
        "fmul qword ptr %[percent]\n\t"
        "fstp qword ptr [esp + 8]\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp]\n\t"
        "mov eax, dword ptr [s4r_target_59B0D0]\n\t"
        "call eax\n\t"
        "mov ecx, dword ptr [esi + 0xa0]\n\t"
        "sub esp, 8\n\t"
        "fstp qword ptr [esp]\n\t"
        "push ecx\n\t"
        "lea eax, %[lapSummaryFormat]\n\t" "push eax\n\t"
        "push 0x40\n\t"
        "lea eax, %[lapSummaryText]\n\t" "push eax\n\t"
        "call dword ptr [__imp__s4r_crt_snprintf]\n\t"
        "add esp, 0x28\n\t"
        "lea eax, %[lapSummaryText]\n\t"
        "pop esi\n\t"
        "add esp, 0x10\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t" : : [lapSummaryFormat] "m"(kLapSummaryFormat),
        [lapSummaryText] "m"(util::PerfTimer::s_lapSummaryText),
        [millisecondsPerTick] "m"(util::PerfTimer::s_millisecondsPerTick),
        [percent] "m"(kPercent));
}

/* 0x59B1B0 LapHistoryText (thiscall, no argument, plain ret; x87) (original listing, to its last ret):
 *   0059b1b0 push ebp
 *   0059b1b1 mov ebp, esp
 *   0059b1b3 and esp, 0xfffffff8
 *   0059b1b6 sub esp, 0x14
 *   0059b1b9 lea eax, [esp + 0xc]
 *   0059b1bd push esi
 *   0059b1be mov esi, ecx
 *   0059b1c0 push eax
 *   0059b1c1 call dword ptr [0x5c1308]
 *   0059b1c7 mov ecx, dword ptr [esp + 0x10]
 *   0059b1cb mov eax, dword ptr [esi]
 *   0059b1cd mov edx, dword ptr [esi + 4]
 *   0059b1d0 sub ecx, eax
 *   0059b1d2 mov eax, dword ptr [esp + 0x14]
 *   0059b1d6 mov dword ptr [esp + 8], ecx
 *   0059b1da sbb eax, edx
 *   0059b1dc test eax, eax
 *   0059b1de mov dword ptr [esp + 0xc], eax
 *   0059b1e2 jg 0x59b1fa
 *   0059b1e4 jl 0x59b1ea
 *   0059b1e6 test ecx, ecx
 *   0059b1e8 ja 0x59b1fa
 *   0059b1ea mov dword ptr [esp + 8], 1
 *   0059b1f2 mov dword ptr [esp + 0xc], 0
 *   0059b1fa mov eax, dword ptr [esi + 0xa0]
 *   0059b200 sub esp, 8
 *   0059b203 fild qword ptr [esi + 8]
 *   0059b206 mov ecx, eax
 *   0059b208 lea edx, [eax + 1]
 *   0059b20b and ecx, 0xf
 *   0059b20e and edx, 0xf
 *   0059b211 sub esp, 8
 *   0059b214 fild qword ptr [esi + ecx*8 + 0x20]
 *   0059b218 lea ecx, [eax + 2]
 *   0059b21b sub esp, 8
 *   0059b21e and ecx, 0xf
 *   0059b221 sub esp, 8
 *   0059b224 fmul qword ptr [0xa32cc8]
 *   0059b22a sub esp, 8
 *   0059b22d sub esp, 8
 *   0059b230 fstp qword ptr [esp + 0x28]
 *   0059b234 fild qword ptr [esi + edx*8 + 0x20]
 *   0059b238 lea edx, [eax + 3]
 *   0059b23b sub esp, 8
 *   0059b23e and edx, 0xf
 *   0059b241 sub esp, 8
 *   0059b244 fmul qword ptr [0xa32cc8]
 *   0059b24a sub esp, 8
 *   0059b24d sub esp, 8
 *   0059b250 fstp qword ptr [esp + 0x40]
 *   0059b254 fild qword ptr [esi + ecx*8 + 0x20]
 *   0059b258 lea ecx, [eax + 4]
 *   0059b25b sub esp, 8
 *   0059b25e and ecx, 0xf
 *   0059b261 sub esp, 8
 *   0059b264 fmul qword ptr [0xa32cc8]
 *   0059b26a fstp qword ptr [esp + 0x48]
 *   0059b26e fild qword ptr [esi + edx*8 + 0x20]
 *   0059b272 lea edx, [eax + 5]
 *   0059b275 and edx, 0xf
 *   0059b278 fmul qword ptr [0xa32cc8]
 *   0059b27e fstp qword ptr [esp + 0x40]
 *   0059b282 fild qword ptr [esi + ecx*8 + 0x20]
 *   0059b286 lea ecx, [eax + 6]
 *   0059b289 and ecx, 0xf
 *   0059b28c fmul qword ptr [0xa32cc8]
 *   0059b292 fstp qword ptr [esp + 0x38]
 *   0059b296 fild qword ptr [esi + edx*8 + 0x20]
 *   0059b29a lea edx, [eax + 7]
 *   0059b29d and edx, 0xf
 *   0059b2a0 fmul qword ptr [0xa32cc8]
 *   0059b2a6 fstp qword ptr [esp + 0x30]
 *   0059b2aa fild qword ptr [esi + ecx*8 + 0x20]
 *   0059b2ae lea ecx, [eax - 8]
 *   0059b2b1 and ecx, 0xf
 *   0059b2b4 fmul qword ptr [0xa32cc8]
 *   0059b2ba fstp qword ptr [esp + 0x28]
 *   0059b2be fild qword ptr [esi + edx*8 + 0x20]
 *   0059b2c2 lea edx, [eax - 7]
 *   0059b2c5 and edx, 0xf
 *   0059b2c8 fmul qword ptr [0xa32cc8]
 *   0059b2ce fstp qword ptr [esp + 0x20]
 *   0059b2d2 fild qword ptr [esi + ecx*8 + 0x20]
 *   0059b2d6 lea ecx, [eax - 6]
 *   0059b2d9 and ecx, 0xf
 *   0059b2dc fmul qword ptr [0xa32cc8]
 *   0059b2e2 fstp qword ptr [esp + 0x18]
 *   0059b2e6 fild qword ptr [esi + edx*8 + 0x20]
 *   0059b2ea lea edx, [eax - 5]
 *   0059b2ed and edx, 0xf
 *   0059b2f0 fmul qword ptr [0xa32cc8]
 *   0059b2f6 fstp qword ptr [esp + 0x10]
 *   0059b2fa fild qword ptr [esi + ecx*8 + 0x20]
 *   0059b2fe lea ecx, [eax - 4]
 *   0059b301 and ecx, 0xf
 *   0059b304 sub esp, 8
 *   0059b307 fmul qword ptr [0xa32cc8]
 *   0059b30d fstp qword ptr [esp + 0x10]
 *   0059b311 fild qword ptr [esi + edx*8 + 0x20]
 *   0059b315 lea edx, [eax - 3]
 *   0059b318 fmul qword ptr [0xa32cc8]
 *   0059b31e fstp qword ptr [esp + 8]
 *   0059b322 fild qword ptr [esi + ecx*8 + 0x20]
 *   0059b326 fmul qword ptr [0xa32cc8]
 *   0059b32c fstp qword ptr [esp]
 *   0059b32f and edx, 0xf
 *   0059b332 sub esp, 8
 *   0059b335 lea ecx, [eax - 2]
 *   0059b338 sub esp, 8
 *   0059b33b fild qword ptr [esi + edx*8 + 0x20]
 *   0059b33f and ecx, 0xf
 *   0059b342 dec eax
 *   0059b343 and eax, 0xf
 *   0059b346 sub esp, 8
 *   0059b349 fmul qword ptr [0xa32cc8]
 *   0059b34f sub esp, 8
 *   0059b352 sub esp, 8
 *   0059b355 fstp qword ptr [esp + 0x20]
 *   0059b359 fild qword ptr [esi + ecx*8 + 0x20]
 *   0059b35d mov ecx, esi
 *   0059b35f fmul qword ptr [0xa32cc8]
 *   0059b365 fstp qword ptr [esp + 0x18]
 *   0059b369 fild qword ptr [esi + eax*8 + 0x20]
 *   0059b36d fmul qword ptr [0xa32cc8]
 *   0059b373 fstp qword ptr [esp + 0x10]
 *   0059b377 fild qword ptr [esp + 0x98]
 *   0059b37e fdivr st(1)
 *   0059b380 fmul qword ptr [0x604f98]
 *   0059b386 fstp qword ptr [esp + 8]
 *   0059b38a fmul qword ptr [0xa32cc8]
 *   0059b390 fstp qword ptr [esp]
 *   0059b393 call 0x59b0d0
 *   0059b398 mov edx, dword ptr [esi + 0xa0]
 *   0059b39e sub esp, 8
 *   0059b3a1 fstp qword ptr [esp]
 *   0059b3a4 push edx
 *   0059b3a5 push 0x666d1c
 *   0059b3aa push 0x100
 *   0059b3af push 0xa32bc8
 *   0059b3b4 call dword ptr [0x5c1770]
 *   0059b3ba add esp, 0xa8
 *   0059b3c0 mov eax, 0xa32bc8
 *   0059b3c5 pop esi
 *   0059b3c6 mov esp, ebp
 *   0059b3c8 pop ebp
 *   0059b3c9 ret
 */
/* hook entry point: naked, the whole body is the listing above (ecx = this, eax = s_lapHistoryText at the end) */
__attribute__((naked)) char *CC_THISCALL S4R_PerfTimer_LapHistoryText(util::PerfTimer *self)
{
    __asm__(".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        "mov ebp, esp\n\t"
        "and esp, 0xfffffff8\n\t"
        "sub esp, 0x14\n\t"
        "lea eax, [esp + 0xc]\n\t"
        "push esi\n\t"
        "mov esi, ecx\n\t"
        "push eax\n\t"
        "call dword ptr [\"__imp__QueryPerformanceCounter@4\"]\n\t"
        "mov ecx, dword ptr [esp + 0x10]\n\t"
        "mov eax, dword ptr [esi]\n\t"
        "mov edx, dword ptr [esi + 4]\n\t"
        "sub ecx, eax\n\t"
        "mov eax, dword ptr [esp + 0x14]\n\t"
        "mov dword ptr [esp + 8], ecx\n\t"
        "sbb eax, edx\n\t"
        "test eax, eax\n\t"
        "mov dword ptr [esp + 0xc], eax\n\t"
        "jg .L59b1b0_59b1fa\n\t"
        "jl .L59b1b0_59b1ea\n\t"
        "test ecx, ecx\n\t"
        "ja .L59b1b0_59b1fa\n\t"
        ".L59b1b0_59b1ea:\n\t"
        "mov dword ptr [esp + 8], 1\n\t"
        "mov dword ptr [esp + 0xc], 0\n\t"
        ".L59b1b0_59b1fa:\n\t"
        "mov eax, dword ptr [esi + 0xa0]\n\t"
        "sub esp, 8\n\t"
        "fild qword ptr [esi + 8]\n\t"
        "mov ecx, eax\n\t"
        "lea edx, [eax + 1]\n\t"
        "and ecx, 0xf\n\t"
        "and edx, 0xf\n\t"
        "sub esp, 8\n\t"
        "fild qword ptr [esi + ecx*8 + 0x20]\n\t"
        "lea ecx, [eax + 2]\n\t"
        "sub esp, 8\n\t"
        "and ecx, 0xf\n\t"
        "sub esp, 8\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "sub esp, 8\n\t"
        "sub esp, 8\n\t"
        "fstp qword ptr [esp + 0x28]\n\t"
        "fild qword ptr [esi + edx*8 + 0x20]\n\t"
        "lea edx, [eax + 3]\n\t"
        "sub esp, 8\n\t"
        "and edx, 0xf\n\t"
        "sub esp, 8\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "sub esp, 8\n\t"
        "sub esp, 8\n\t"
        "fstp qword ptr [esp + 0x40]\n\t"
        "fild qword ptr [esi + ecx*8 + 0x20]\n\t"
        "lea ecx, [eax + 4]\n\t"
        "sub esp, 8\n\t"
        "and ecx, 0xf\n\t"
        "sub esp, 8\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x48]\n\t"
        "fild qword ptr [esi + edx*8 + 0x20]\n\t"
        "lea edx, [eax + 5]\n\t"
        "and edx, 0xf\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x40]\n\t"
        "fild qword ptr [esi + ecx*8 + 0x20]\n\t"
        "lea ecx, [eax + 6]\n\t"
        "and ecx, 0xf\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x38]\n\t"
        "fild qword ptr [esi + edx*8 + 0x20]\n\t"
        "lea edx, [eax + 7]\n\t"
        "and edx, 0xf\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x30]\n\t"
        "fild qword ptr [esi + ecx*8 + 0x20]\n\t"
        "lea ecx, [eax - 8]\n\t"
        "and ecx, 0xf\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x28]\n\t"
        "fild qword ptr [esi + edx*8 + 0x20]\n\t"
        "lea edx, [eax - 7]\n\t"
        "and edx, 0xf\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x20]\n\t"
        "fild qword ptr [esi + ecx*8 + 0x20]\n\t"
        "lea ecx, [eax - 6]\n\t"
        "and ecx, 0xf\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x18]\n\t"
        "fild qword ptr [esi + edx*8 + 0x20]\n\t"
        "lea edx, [eax - 5]\n\t"
        "and edx, 0xf\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x10]\n\t"
        "fild qword ptr [esi + ecx*8 + 0x20]\n\t"
        "lea ecx, [eax - 4]\n\t"
        "and ecx, 0xf\n\t"
        "sub esp, 8\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x10]\n\t"
        "fild qword ptr [esi + edx*8 + 0x20]\n\t"
        "lea edx, [eax - 3]\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 8]\n\t"
        "fild qword ptr [esi + ecx*8 + 0x20]\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp]\n\t"
        "and edx, 0xf\n\t"
        "sub esp, 8\n\t"
        "lea ecx, [eax - 2]\n\t"
        "sub esp, 8\n\t"
        "fild qword ptr [esi + edx*8 + 0x20]\n\t"
        "and ecx, 0xf\n\t"
        "dec eax\n\t"
        "and eax, 0xf\n\t"
        "sub esp, 8\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "sub esp, 8\n\t"
        "sub esp, 8\n\t"
        "fstp qword ptr [esp + 0x20]\n\t"
        "fild qword ptr [esi + ecx*8 + 0x20]\n\t"
        "mov ecx, esi\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x18]\n\t"
        "fild qword ptr [esi + eax*8 + 0x20]\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp + 0x10]\n\t"
        "fild qword ptr [esp + 0x98]\n\t"
        "fdivr st(1)\n\t"
        "fmul qword ptr %[percent]\n\t"
        "fstp qword ptr [esp + 8]\n\t"
        "fmul qword ptr %[millisecondsPerTick]\n\t"
        "fstp qword ptr [esp]\n\t"
        "mov eax, dword ptr [s4r_target_59B0D0]\n\t"
        "call eax\n\t"
        "mov edx, dword ptr [esi + 0xa0]\n\t"
        "sub esp, 8\n\t"
        "fstp qword ptr [esp]\n\t"
        "push edx\n\t"
        "lea eax, %[lapHistoryFormat]\n\t" "push eax\n\t"
        "push 0x100\n\t"
        "lea eax, %[lapHistoryText]\n\t" "push eax\n\t"
        "call dword ptr [__imp__s4r_crt_snprintf]\n\t"
        "add esp, 0xa8\n\t"
        "lea eax, %[lapHistoryText]\n\t"
        "pop esi\n\t"
        "mov esp, ebp\n\t"
        "pop ebp\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t" : : [lapHistoryFormat] "m"(kLapHistoryFormat),
        [lapHistoryText] "m"(util::PerfTimer::s_lapHistoryText),
        [millisecondsPerTick] "m"(util::PerfTimer::s_millisecondsPerTick),
        [percent] "m"(kPercent));
}
