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
#include "game/ai/AIConstants.hpp"
#include "game/ai/CAITaskForce.hpp"
#include "util/CRandom.hpp"
#include <string.h>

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


/* the cell-search wrappers (cdecl, four arguments): the rebuilt one and the original, on random cells, radii and table indices */
struct WrapperCase {
    const char *name;
    uintptr_t   addr;
    const uint8_t *bytes;
    int32_t (CC_CDECL *rebuilt)(int32_t, int32_t, int32_t, uint32_t);
};

static int TestWrapper(const WrapperCase &c, int32_t width)
{
    using Fn = int32_t(CC_CDECL *)(int32_t, int32_t, int32_t, uint32_t);
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        const int32_t x = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        const int32_t y = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        const int32_t z = static_cast<int32_t>(NextRandom() % 64u);
        const uint32_t idx = NextRandom() % 16u;
        const int32_t r = c.rebuilt(x, y, z, idx);
        int32_t o = 0;
        {
            OriginalBytes swap(c.addr, c.bytes);
            o = reinterpret_cast<Fn>(c.addr)(x, y, z, idx);
        }
        if (r != o) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: %s first mismatch at (%d,%d,%d) index %u: rebuilt %d original %d", c.name, (int)x, (int)y,
                        (int)z, (unsigned)idx, (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: %s 200 trials, %d mismatches", c.name, mismatches);
    return mismatches;
}

/* the derived dispatchers (thiscall, four arguments after this): a local fake object with the flags at +0x38 */
struct DerivedCase {
    const char *name;
    uintptr_t   addr;
    const uint8_t *bytes;
    int32_t (CC_THISCALL *rebuilt)(void *, int32_t, int32_t, int32_t, int32_t);
    bool        usesRandom;
};

static int TestDerived(const DerivedCase &c, int32_t width)
{
    using Fn = int32_t(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t);
    static const int32_t kTypes[6] = {4, 5, 6, 7, 3, 8};
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint8_t self[0x80];
        for (size_t i = 0; i < sizeof self; ++i)
            self[i] = static_cast<uint8_t>(NextRandom());
        const int32_t type = kTypes[NextRandom() % 6u];
        const int32_t a2 = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        const int32_t a3 = static_cast<int32_t>(NextRandom() % static_cast<uint32_t>(width));
        uint8_t selfCopy[0x80];
        memcpy(selfCopy, self, sizeof self);
        util::CRandom *rng = c.usesRandom ? &AIRandom() : nullptr;
        const uint32_t seed0 = rng ? rng->seed : 0;
        const uint32_t count0 = rng ? rng->counter : 0;
        const int32_t r = c.rebuilt(self, type, a2, a3, 0);
        const uint32_t seedR = rng ? rng->seed : 0;
        const uint32_t countR = rng ? rng->counter : 0;
        if (rng) {
            rng->seed = seed0;
            rng->counter = count0;
        }
        int32_t o = 0;
        {
            OriginalBytes swap(c.addr, c.bytes);
            o = reinterpret_cast<Fn>(c.addr)(selfCopy, type, a2, a3, 0);
        }
        bool bad = (r != o);
        if (rng) {
            /* the original's final state is kept; the rebuilt one must have produced the same */
            if (rng->seed != seedR || rng->counter != countR)
                bad = true;
        }
        if (bad) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: %s first mismatch at type %d (%d,%d): rebuilt %d original %d", c.name, (int)type, (int)a2,
                        (int)a3, (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: %s 200 trials, %d mismatches", c.name, mismatches);
    return mismatches;
}

static int TestWrappersAndDerived(int32_t width)
{
    static const uint8_t b150[5] = {0x8B, 0x44, 0x24, 0x10, 0x8B};
    static const uint8_t b180[5] = {0x8B, 0x4C, 0x24, 0x10, 0xB8};
    static const uint8_t b0F0[5] = {0x8B, 0x44, 0x24, 0x10, 0x8B};
    static const uint8_t b120[5] = {0x8B, 0x44, 0x24, 0x10, 0x8B};
    static const uint8_t b1B0[5] = {0x8B, 0x44, 0x24, 0x10, 0x8B};
    static const uint8_t b120c[5] = {0x8B, 0x44, 0x24, 0x04, 0x53};
    static const uint8_t b5B0[5] = {0x8B, 0x44, 0x24, 0x04, 0x83};
    static const uint8_t b490[5] = {0x8B, 0x44, 0x24, 0x04, 0x56};
    static const uint8_t b650[5] = {0x8B, 0x44, 0x24, 0x04, 0x83};
    int failures = 0;
    const WrapperCase wrappers[] = {
        {"0x51D150", 0x0051D150u, b150, S4R_AIMapCell_SearchTable807724_51D150},
        {"0x51D180", 0x0051D180u, b180, S4R_AIMapCell_SearchShiftedBit_51D180},
        {"0x51D1B0", 0x0051D1B0u, b1B0, S4R_AIMapCell_SearchTable807700_51D1B0},
        {"0x51D0F0", 0x0051D0F0u, b0F0, S4R_AIMapCell_SearchTable807724_Radius8_51D0F0},
        {"0x51D120", 0x0051D120u, b120, S4R_AIMapCell_SearchTable807724_Radius4_51D120},
    };
    for (const WrapperCase &w : wrappers)
        failures += TestWrapper(w, width);
    const DerivedCase derived[] = {
        {"0x517120", 0x00517120u, b120c, S4R_CAITaskForceDerived_KindSearch_517120, false},
        {"0x5172B0", 0x005172B0u, b5B0, S4R_CAITaskForceDerived_TypeSearch_5172B0, false},
        {"0x517650", 0x00517650u, b650, S4R_CAITaskForceDerived_NearestObject_517650, false},
        {"0x517490", 0x00517490u, b490, S4R_CAITaskForceDerived_RandomSpot_517490, true},
    };
    for (const DerivedCase &d : derived)
        failures += TestDerived(d, width);
    return failures;
}

int AIDifferentialSelfTest()
{
    const int32_t width = game::Landscape::Get().Size();
    int failures = 0;
    failures += TestWrappersAndDerived(width);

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
