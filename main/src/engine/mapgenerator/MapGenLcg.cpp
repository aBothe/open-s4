/*
 * MapGenLcg.cpp - the generator step and the branch picker of MapGenerator.dll (0x1A801B90).
 */
#include "engine/mapgenerator/MapGenLcg.hpp"

namespace engine {
namespace mapgenerator {

MapGenLcg *MapGenLcg::Current()
{
    return *reinterpret_cast<MapGenLcg **>(static_cast<uintptr_t>(0x1A80907Cu));
}

uint32_t MapGenLcg::Next()
{
    Count += 1;
    Seed = Seed * 0x6C078965u + 1u;
    return Seed;
}

/* The original chain (0x1A801B90, the x87 part):
 *   fild dword [esp+0xC]; fidiv dword [esp+0x10]   (when a < b: a / b; otherwise b / a: the callers' order, see PickBranch)
 *   fmul dword [0x1A808088] (100.0f); fsubr dword [0x1A808084] (80.0f); call 0x1A807D00 (_ftol: truncation to eax)
 * The control word is switched to truncation for the store, as _ftol does, and restored afterwards. */
static int32_t ChoppedSplit(int32_t num, int32_t den)
{
    static const float kHundred = 100.0f;
    static const float kEighty  = 80.0f;
    int64_t result = 0;
    unsigned short oldCw = 0;
    unsigned short chopCw = 0;
    __asm__ volatile(
        "fildl   %[num]\n\t"
        "fidivl  %[den]\n\t"
        "fmuls   %[hundred]\n\t"
        "fsubrs  %[eighty]\n\t"
        "fnstcw  %[oldcw]\n\t"
        "movw    %[oldcw], %%ax\n\t"
        "orw     $0x0C00, %%ax\n\t"
        "movw    %%ax, %[chopcw]\n\t"
        "fldcw   %[chopcw]\n\t"
        "fistpll %[result]\n\t"
        "fldcw   %[oldcw]\n\t"
        : [result] "=m"(result), [oldcw] "=m"(oldCw), [chopcw] "=m"(chopCw)
        : [num] "m"(num), [den] "m"(den), [hundred] "m"(kHundred), [eighty] "m"(kEighty)
        : "ax", "memory");
    return static_cast<int32_t>(result);
}

/* 0x1A801B90 (stdcall in effect, ret 8):
 *   ecx = [0x1A80907C]; seed = seed*0x6C078965+1; count++; pct = (seed >> 16) % 100 (unsigned);
 *   the ratio is min/max of the two arguments; t = trunc(80 - 100*ratio); m = |t|;
 *   A = m < 40 ? m + 10 : (80 - m) / 3 (signed); pct < A -> 1; pct < m + A -> 2; pct < 100 -> 3; else -1. */
int32_t MapGenLcg::PickBranch(int32_t a, int32_t b)
{
    const uint32_t roll = Current()->Next() >> 16;
    const int32_t pct = static_cast<int32_t>(roll % 100u);

    const int32_t t = (a >= b) ? ChoppedSplit(b, a) : ChoppedSplit(a, b);
    const int32_t m = t < 0 ? -t : t;
    const int32_t A = (m < 40) ? m + 10 : (80 - m) / 3;

    if (pct < A)
        return 1;
    if (pct < m + A)
        return 2;
    if (pct < 100)
        return 3;
    return -1;
}

} /* namespace mapgenerator */
} /* namespace engine */

int32_t CC_STDCALL MapGenHook_MapGenLcg_PickBranch(int32_t a, int32_t b)
{
    return engine::mapgenerator::MapGenLcg::PickBranch(a, b);
}
