/**
 * @file AIDifferentialSelfTest.cpp
 * @brief differential self-test of the rebuilt cell searches 0x509370 and 0x51DA40 against the original code
 * @details
 *   run only in the test build (`build.cmd test`) when `S4REBUILD_SELFTEST=aidiff` is set; logs "aidiff: ..." lines to Exe\S4Rebuild.log
 */
#ifdef S4R_TESTS

#include "s4.h"
#include "ai/AIDifferentialSelfTest.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/Landscape.hpp"

namespace game::ai {

namespace {

/* the expected (original) first five bytes of each function, as kHooks has them */
const uint8_t kBytes509370[5] = {0x51, 0x8B, 0x44, 0x24, 0x08};
const uint8_t kBytes51DA40[5] = {0x81, 0xEC, 0xF4, 0x00, 0x00};

using Fn509370 = int32_t(CC_CDECL *)(int32_t *, int32_t *);
using Fn51DA40 = int32_t(CC_CDECL *)(int32_t *, int32_t, int32_t, int32_t, uint32_t);

/* a local generator (not the AI's): the test must not change the game's random state */
uint32_t g_state = 0x2545F491u;

uint32_t NextRandom()
{
    g_state ^= g_state << 13;
    g_state ^= g_state >> 17;
    g_state ^= g_state << 5;
    return g_state;
}

/* the original's bytes: the five bytes at the hook (a jmp to the rebuilt code) are saved, the original's expected bytes are
   written for the duration of one call to the original, and the saved bytes are put back when this object goes away */
class OriginalBytes {
public:
    OriginalBytes(uintptr_t addr, const uint8_t expected[5]) : m_addr(addr)
    {
        Write(m_saved, nullptr);
        Write(nullptr, expected);
    }
    ~OriginalBytes()
    {
        Write(nullptr, m_saved);
    }
private:
    /* copies the current bytes into save (when not null) and writes put (when not null) */
    void Write(uint8_t *save, const uint8_t *put)
    {
        DWORD old = 0;
        VirtualProtect(reinterpret_cast<LPVOID>(m_addr), 5, PAGE_EXECUTE_READWRITE, &old);
        for (int i = 0; i < 5; ++i) {
            if (save)
                save[i] = *reinterpret_cast<const uint8_t *>(m_addr + i);
            if (put)
                *reinterpret_cast<uint8_t *>(m_addr + i) = put[i];
        }
        VirtualProtect(reinterpret_cast<LPVOID>(m_addr), 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<LPCVOID>(m_addr), 5);
    }
    uintptr_t m_addr;
    uint8_t   m_saved[5] = {0, 0, 0, 0, 0};
};

} /* namespace */

int AIDifferentialSelfTest()
{
    const int32_t width = game::Landscape::Get().Size();
    int failures = 0;

    /* 0x509370: the unflagged-cell search from a random cell */
    int mismatches509370 = 0;
    for (int t = 0; t < 300; ++t) {
        const int32_t x0 = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        const int32_t y0 = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        int32_t xr = x0, yr = y0;
        const int32_t dr = S4R_AIMapCell_FindUnflaggedOffset_509370(&xr, &yr);
        int32_t xo = x0, yo = y0;
        int32_t dOrig = 0;
        {
            OriginalBytes swap(0x00509370u, kBytes509370);
            dOrig = reinterpret_cast<Fn509370>(0x00509370u)(&xo, &yo);
        }
        if (dr != dOrig || xr != xo || yr != yo) {
            if (mismatches509370++ == 0)
                S4R_Log("aidiff: 0x509370 first mismatch at (%d,%d): rebuilt %d (%d,%d) original %d (%d,%d)", (int)x0, (int)y0,
                        (int)dr, (int)xr, (int)yr, (int)dOrig, (int)xo, (int)yo);
        }
    }
    S4R_Log("aidiff: 0x509370 300 trials, %d mismatches", mismatches509370);
    failures += mismatches509370;

    /* 0x51DA40: the nearest same-count object from a random cell, a random radius and a random mask */
    int mismatches51DA40 = 0;
    int found51DA40 = 0;
    for (int t = 0; t < 300; ++t) {
        const int32_t x = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        const int32_t y = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        const int32_t radius = static_cast<int32_t>(1 + NextRandom() % 24);
        uint32_t mask = NextRandom();
        if (t % 3 == 0)
            mask = 0xFFFFFFFFu;
        int32_t outR[2] = {0, 0};
        const int32_t rr = S4R_AIMapCell_NearestSameCount_51DA40(outR, x, y, radius, mask);
        int32_t outO[2] = {0, 0};
        int32_t ro = 0;
        {
            OriginalBytes swap(0x0051DA40u, kBytes51DA40);
            ro = reinterpret_cast<Fn51DA40>(0x0051DA40u)(outO, x, y, radius, mask);
        }
        if (rr != 0)
            ++found51DA40;
        if (rr != ro || outR[0] != outO[0] || outR[1] != outO[1]) {
            if (mismatches51DA40++ == 0)
                S4R_Log("aidiff: 0x51DA40 first mismatch at (%d,%d) r=%d mask=%08X: rebuilt %d (%d,%d) original %d (%d,%d)",
                        (int)x, (int)y, (int)radius, (unsigned)mask, (int)rr, (int)outR[0], (int)outR[1], (int)ro,
                        (int)outO[0], (int)outO[1]);
        }
    }
    S4R_Log("aidiff: 0x51DA40 300 trials (%d found), %d mismatches", found51DA40, mismatches51DA40);
    failures += mismatches51DA40;
    return failures;
}

void AIDifferentialRunOnce()
{
    static bool ran = false;
    if (ran)
        return;
    ran = true;
    char flag[16];
    if (GetEnvironmentVariableA("S4REBUILD_SELFTEST", flag, sizeof flag) && lstrcmpA(flag, "aidiff") == 0) {
        const int failures = AIDifferentialSelfTest();
        S4R_Log("aidiff: done, %d mismatches in all", failures);
    }
}

} /* namespace game::ai */

#endif
