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
#include "game/ai/CAIDarkTribe.hpp"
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

/* the weighted pick 0x5170A0 and its four-argument caller 0x517000: random weights (some <= 0), random masks and indices; the
   AI random state is snapshotted and restored, so the original runs on the same draw, and the state after the call must match */
static int TestPickers()
{
    using Pick = int32_t(CC_CDECL *)(const int32_t *, const int32_t *, int32_t);
    using Pick4 = int32_t(CC_CDECL *)(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint32_t);
    static const uint8_t bPick[5] = {0x83, 0xEC, 0x40, 0x56, 0x57};
    static const uint8_t bPick4[5] = {0x83, 0xEC, 0x20, 0x8B, 0x44};
    int mismatchPick = 0;
    int mismatchPick4 = 0;
    util::CRandom &rng = AIRandom();
    for (int t = 0; t < 200; ++t) {
        int32_t values[4];
        int32_t weights[4];
        for (int i = 0; i < 4; ++i) {
            values[i] = static_cast<int32_t>(NextRandom());
            weights[i] = static_cast<int32_t>(NextRandom() % 24u) - 4;
        }
        const uint32_t seed0 = rng.seed;
        const uint32_t count0 = rng.counter;
        const int32_t r = S4R_AIWeightedPick_5170A0(values, weights, 4);
        const uint32_t seedR = rng.seed, countR = rng.counter;
        rng.seed = seed0;
        rng.counter = count0;
        int32_t o = 0;
        {
            OriginalBytes swap(0x005170A0u, bPick);
            o = reinterpret_cast<Pick>(0x005170A0u)(values, weights, 4);
        }
        if (r != o || rng.seed != seedR || rng.counter != countR) {
            if (mismatchPick++ == 0)
                S4R_Log("aidiff: 0x5170A0 first mismatch: rebuilt %d original %d", (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: 0x5170A0 200 trials, %d mismatches", mismatchPick);
    for (int t = 0; t < 200; ++t) {
        const int32_t a[7] = {static_cast<int32_t>(NextRandom()), static_cast<int32_t>(NextRandom() % 24u) - 4,
                              static_cast<int32_t>(NextRandom()), static_cast<int32_t>(NextRandom() % 24u) - 4,
                              static_cast<int32_t>(NextRandom()), static_cast<int32_t>(NextRandom() % 24u) - 4,
                              static_cast<int32_t>(NextRandom() % 24u) - 4};
        const uint32_t mask = NextRandom();
        const uint32_t seed0 = rng.seed;
        const uint32_t count0 = rng.counter;
        const int32_t r = S4R_CAITaskForceDerived_PickFromFour_517000(a[0], a[1], a[2], a[3], a[4], a[5], a[6], mask);
        const uint32_t seedR = rng.seed, countR = rng.counter;
        rng.seed = seed0;
        rng.counter = count0;
        int32_t o = 0;
        {
            OriginalBytes swap(0x00517000u, bPick4);
            o = reinterpret_cast<Pick4>(0x00517000u)(a[0], a[1], a[2], a[3], a[4], a[5], a[6], mask);
        }
        if (r != o || rng.seed != seedR || rng.counter != countR) {
            if (mismatchPick4++ == 0)
                S4R_Log("aidiff: 0x517000 first mismatch: rebuilt %d original %d", (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: 0x517000 200 trials, %d mismatches", mismatchPick4);
    return mismatchPick + mismatchPick4;
}

/* the candidate roll 0x5171B0 (stdcall, two arguments): a fake task force with small count and c values and random flags;
   the AI random state is snapshotted and restored, so the original runs on the same draws, and the final state must match */
static int TestPick5171B0()
{
    using Fn = int32_t(CC_STDCALL *)(void *, uint32_t);
    static const uint8_t bytes[5] = {0x53, 0x8B, 0x5C, 0x24, 0x0C};
    util::CRandom &rng = AIRandom();
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint8_t self[0x20];
        for (size_t i = 0; i < sizeof self; ++i)
            self[i] = static_cast<uint8_t>(NextRandom());
        *reinterpret_cast<int32_t *>(self + 0xC) = static_cast<int32_t>(NextRandom() % 16u) - 2;
        *reinterpret_cast<int32_t *>(self + 0x14) = static_cast<int32_t>(NextRandom() % 9u) - 1;
        const uint32_t flags = NextRandom();
        uint8_t selfCopy[0x20];
        memcpy(selfCopy, self, sizeof self);
        const uint32_t seed0 = rng.seed;
        const uint32_t count0 = rng.counter;
        const int32_t r = S4R_CAITaskForceDerived_Pick_5171B0(self, flags);
        const uint32_t seedR = rng.seed, countR = rng.counter;
        rng.seed = seed0;
        rng.counter = count0;
        int32_t o = 0;
        {
            OriginalBytes swap(0x005171B0u, bytes);
            o = reinterpret_cast<Fn>(0x005171B0u)(selfCopy, flags);
        }
        if (r != o || rng.seed != seedR || rng.counter != countR) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x5171B0 first mismatch: rebuilt %d original %d", (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: 0x5171B0 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the candidate roll 0x516F40 (stdcall, two arguments): same test shape as 0x5171B0 */
static int TestPick516F40()
{
    using Fn = int32_t(CC_STDCALL *)(void *, uint32_t);
    static const uint8_t bytes[5] = {0x56, 0x8B, 0x74, 0x24, 0x08};
    util::CRandom &rng = AIRandom();
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint8_t self[0x20];
        for (size_t i = 0; i < sizeof self; ++i)
            self[i] = static_cast<uint8_t>(NextRandom());
        *reinterpret_cast<int32_t *>(self + 0xC) = static_cast<int32_t>(NextRandom() % 16u) - 2;
        *reinterpret_cast<int32_t *>(self + 0x14) = static_cast<int32_t>(NextRandom() % 9u) - 1;
        const uint32_t flags = NextRandom();
        uint8_t selfCopy[0x20];
        memcpy(selfCopy, self, sizeof self);
        const uint32_t seed0 = rng.seed;
        const uint32_t count0 = rng.counter;
        const int32_t r = S4R_CAITaskForceDerived_Pick_516F40(self, flags);
        const uint32_t seedR = rng.seed, countR = rng.counter;
        rng.seed = seed0;
        rng.counter = count0;
        int32_t o = 0;
        {
            OriginalBytes swap(0x00516F40u, bytes);
            o = reinterpret_cast<Fn>(0x00516F40u)(selfCopy, flags);
        }
        if (r != o || rng.seed != seedR || rng.counter != countR) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x516F40 first mismatch: rebuilt %d original %d", (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: 0x516F40 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the candidate roll 0x517380 (stdcall, two arguments): the object fields +0x10, +0xC and +0x14 are random so each gate runs */
static int TestPick517380()
{
    using Fn = int32_t(CC_STDCALL *)(void *, uint32_t);
    static const uint8_t bytes[5] = {0x53, 0x56, 0x8B, 0x74, 0x24};
    util::CRandom &rng = AIRandom();
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint8_t self[0x20];
        for (size_t i = 0; i < sizeof self; ++i)
            self[i] = static_cast<uint8_t>(NextRandom());
        *reinterpret_cast<int32_t *>(self + 0xC) = static_cast<int32_t>(NextRandom() % 16u) - 2;
        *reinterpret_cast<int32_t *>(self + 0x10) = static_cast<int32_t>(NextRandom() % 16u) - 2;
        *reinterpret_cast<int32_t *>(self + 0x14) = static_cast<int32_t>(NextRandom() % 9u) - 1;
        const uint32_t flags = NextRandom();
        uint8_t selfCopy[0x20];
        memcpy(selfCopy, self, sizeof self);
        const uint32_t seed0 = rng.seed;
        const uint32_t count0 = rng.counter;
        const int32_t r = S4R_CAITaskForceDerived_Pick_517380(self, flags);
        const uint32_t seedR = rng.seed, countR = rng.counter;
        rng.seed = seed0;
        rng.counter = count0;
        int32_t o = 0;
        {
            OriginalBytes swap(0x00517380u, bytes);
            o = reinterpret_cast<Fn>(0x00517380u)(selfCopy, flags);
        }
        if (r != o || rng.seed != seedR || rng.counter != countR) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x517380 first mismatch: rebuilt %d original %d", (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: 0x517380 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the candidate roll 0x517580 (stdcall, two arguments): +0x10 equals +0x14 on a quarter of the trials, so the equality gate runs */
static int TestPick517580()
{
    using Fn = int32_t(CC_STDCALL *)(void *, uint32_t);
    static const uint8_t bytes[5] = {0x53, 0x56, 0x8B, 0x74, 0x24};
    util::CRandom &rng = AIRandom();
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint8_t self[0x20];
        for (size_t i = 0; i < sizeof self; ++i)
            self[i] = static_cast<uint8_t>(NextRandom());
        const int32_t count = static_cast<int32_t>(NextRandom() % 13u) - 2;
        *reinterpret_cast<int32_t *>(self + 0x14) = count;
        *reinterpret_cast<int32_t *>(self + 0x10) = (NextRandom() % 4u == 0) ? count : static_cast<int32_t>(NextRandom() % 13u) - 2;
        const uint32_t flags = NextRandom();
        uint8_t selfCopy[0x20];
        memcpy(selfCopy, self, sizeof self);
        const uint32_t seed0 = rng.seed;
        const uint32_t count0 = rng.counter;
        const int32_t r = S4R_CAITaskForceDerived_Pick_517580(self, flags);
        const uint32_t seedR = rng.seed, countR = rng.counter;
        rng.seed = seed0;
        rng.counter = count0;
        int32_t o = 0;
        {
            OriginalBytes swap(0x00517580u, bytes);
            o = reinterpret_cast<Fn>(0x00517580u)(selfCopy, flags);
        }
        if (r != o || rng.seed != seedR || rng.counter != countR) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x517580 first mismatch: rebuilt %d original %d", (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: 0x517580 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the dword-vector search 0x500560 (stdcall, two arguments): random vectors of 0..6 values, keys taken from the vector or not */
static int TestVectorSearch500560()
{
    using Fn = int32_t(CC_STDCALL *)(void *, uint32_t);
    static const uint8_t bytes[5] = {0x53, 0x56, 0x8B, 0x74, 0x24};
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint32_t vec[6];
        const uint32_t n = NextRandom() % 7u;
        for (uint32_t i = 0; i < n; ++i)
            vec[i] = NextRandom() % 8u;
        uint8_t self[0x2080];
        memset(self, 0, sizeof self);
        *reinterpret_cast<uint32_t *>(self + 0x205C) = n ? static_cast<uint32_t>(reinterpret_cast<uintptr_t>(vec)) : 0u;
        *reinterpret_cast<uint32_t *>(self + 0x2060) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(vec + n));
        const uint32_t key = NextRandom() % 10u;
        const int32_t r = S4R_CAIDarkTribe_IndexOfVectorValue_500560(self, key);
        int32_t o = 0;
        {
            OriginalBytes swap(0x00500560u, bytes);
            o = reinterpret_cast<Fn>(0x00500560u)(self, key);
        }
        if (r != o) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x500560 first mismatch: rebuilt %d original %d", (int)r, (int)o);
        }
    }
    S4R_Log("aidiff: 0x500560 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the cell word 0x500330 (stdcall, self and a packed position; ret 8) and its bool wrapper 0x500310: random words over
 * a small table, positions with x in 0..63 and y in 0..3 (inside the table), so the reads stay in the buffer */
static int TestCellWord500330()
{
    using FnWord = int32_t(CC_STDCALL *)(void *, uint32_t);
    using FnBool = uint8_t(CC_STDCALL *)(void *, uint32_t);
    static const uint8_t bytes[5] = {0x8B, 0x44, 0x24, 0x08, 0x8B};
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint8_t self[0x40 + 0x200 * 2];
        memset(self, 0, sizeof self);
        uint16_t *table = reinterpret_cast<uint16_t *>(self + 0x28);
        for (int i = 0; i < 0x200; ++i)
            table[i] = static_cast<uint16_t>(NextRandom() % 4u);
        const uint32_t x = NextRandom() % 64u;
        const uint32_t y = NextRandom() % 4u;
        const uint32_t pos = (y << 16) | x;
        const int32_t r = S4R_CAIDarkTribe_CellWordMinus1_500330(self, pos);
        const int32_t rb = S4R_CAIDarkTribe_CellHasWord_500310(self, pos) ? 1 : 0;
        int32_t o = 0;
        int32_t ob = 0;
        {
            OriginalBytes swap(0x00500330u, bytes);
            o = reinterpret_cast<FnWord>(0x00500330u)(self, pos);
        }
        {
            static const uint8_t bytes310[5] = {0x8B, 0x44, 0x24, 0x08, 0x8B};
            OriginalBytes swap(0x00500310u, bytes310);
            ob = reinterpret_cast<FnBool>(0x00500310u)(self, pos) ? 1 : 0;
        }
        if (r != o || rb != ob) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x500330/0x500310 first mismatch: rebuilt %d/%d original %d/%d", (int)r, (int)rb, (int)o, (int)ob);
        }
    }
    S4R_Log("aidiff: 0x500330 and 0x500310 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the record count 0x501640 (thiscall, ecx = the vector at +0x2028; no arguments): random record vectors of 0..6 elements */
static int TestRecordCount501640()
{
    using Fn = uint32_t(CC_THISCALL *)(void *);
    static const uint8_t bytes[5] = {0x8B, 0x51, 0x04, 0x85, 0xD2};
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint64_t recs[6] = {};
        const uint32_t n = NextRandom() % 7u;
        uint8_t vec[0x10];
        memset(vec, 0, sizeof vec);
        *reinterpret_cast<uint32_t *>(vec + 4) = n ? static_cast<uint32_t>(reinterpret_cast<uintptr_t>(recs)) : 0u;
        *reinterpret_cast<uint32_t *>(vec + 8) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(recs + n));
        const uint32_t r = S4R_CAIDarkTribe_RecordCount_501640(reinterpret_cast<CellRecordVector *>(vec));
        uint32_t o = 0;
        {
            OriginalBytes swap(0x00501640u, bytes);
            o = reinterpret_cast<Fn>(0x00501640u)(vec);
        }
        if (r != o) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x501640 first mismatch: rebuilt %u original %u", (unsigned)r, (unsigned)o);
        }
    }
    S4R_Log("aidiff: 0x501640 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the keyed removal 0x500640 (stdcall, the object and a key; ret 8). Each trial builds the same circular list twice from
 * game_new nodes (the function frees the removed ones with game_delete), runs the original and the rebuilt code, and
 * compares the count, the flag at +0x24 and the ids left in order. */
static int TestRemoveKeyed500640()
{
    using Fn = void(CC_STDCALL *)(void *, uint32_t);
    static const uint8_t bytes[5] = {0x53, 0x56, 0x57, 0x8B, 0x7C};
    static const uint32_t idPool[] = {0x00u, 0x10u, 0x20u, 0x30u, 0x100000u, 0x110000u};
    static const uint32_t keyPool[] = {0u, 1u, 2u, 3u, 0x10000u};
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        uint32_t ids[6];
        const uint32_t n = NextRandom() % 7u;
        for (uint32_t i = 0; i < n; ++i)
            ids[i] = idPool[NextRandom() % 6u];
        const uint32_t key = keyPool[NextRandom() % 5u];
        uint32_t result[2][8] = {};
        int32_t counts[2] = {0, 0};
        uint8_t flags[2] = {0, 0};
        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x2080];
            memset(self, 0, sizeof self);
            uint8_t *head = static_cast<uint8_t *>(game_new(12));
            *reinterpret_cast<uint8_t **>(head) = head;
            *reinterpret_cast<uint8_t **>(head + 4) = head;
            for (uint32_t i = 0; i < n; ++i) {
                uint8_t *node = static_cast<uint8_t *>(game_new(12));
                *reinterpret_cast<uint32_t *>(node + 8) = ids[i];
                uint8_t *prev = *reinterpret_cast<uint8_t **>(head + 4);
                *reinterpret_cast<uint8_t **>(node) = head;
                *reinterpret_cast<uint8_t **>(node + 4) = prev;
                *reinterpret_cast<uint8_t **>(prev) = node;
                *reinterpret_cast<uint8_t **>(head + 4) = node;
            }
            *reinterpret_cast<uint8_t **>(self + 0x206C) = head;
            *reinterpret_cast<int32_t *>(self + 0x2070) = static_cast<int32_t>(n);
            if (run == 0) {
                S4R_CAIDarkTribe_RemoveKeyed_500640(self, key);
            } else {
                OriginalBytes swap(0x00500640u, bytes);
                reinterpret_cast<Fn>(0x00500640u)(self, key);
            }
            counts[run] = *reinterpret_cast<int32_t *>(self + 0x2070);
            flags[run] = self[0x24];
            int idx = 0;
            for (uint8_t *node = *reinterpret_cast<uint8_t **>(head); node != head; node = *reinterpret_cast<uint8_t **>(node))
                if (idx < 8) result[run][idx++] = *reinterpret_cast<uint32_t *>(node + 8);
            for (uint8_t *node = *reinterpret_cast<uint8_t **>(head); node != head;) {
                uint8_t *next = *reinterpret_cast<uint8_t **>(node);
                game_delete(node);
                node = next;
            }
            game_delete(head);
        }
        if (counts[0] != counts[1] || flags[0] != flags[1] || memcmp(result[0], result[1], sizeof result[0]) != 0) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x500640 first mismatch: rebuilt count %d flag %u, original count %d flag %u", (int)counts[0], (unsigned)flags[0], (int)counts[1], (unsigned)flags[1]);
        }
    }
    S4R_Log("aidiff: 0x500640 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the removal at an index 0x500360 (stdcall, the object and the index; ret 8). Each trial builds the same state twice (the list
 * nodes and the two dword vectors, the storage from game_new since the function frees the nodes), runs the original and
 * the rebuilt code, and compares the list order, the count, the flag at +0x24 and both vectors. Indices outside the vector
 * (negative or past the end) are included: they must do nothing. */
static int TestRemoveIndex500360()
{
    using Fn = void(CC_STDCALL *)(void *, int32_t);
    static const uint8_t bytes[5] = {0x56, 0x57, 0x8B, 0x7C, 0x24};
    static const uint32_t idPool[] = {0x00u, 0x10u, 0x20u, 0x30u, 0x100000u, 0x110000u};
    static const uint32_t keyPool[] = {0u, 1u, 2u, 3u, 0x10000u};
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        const uint32_t n = NextRandom() % 6u;
        uint32_t ids[5], vec1[5], vec2[5];
        for (uint32_t i = 0; i < n; ++i) {
            ids[i] = idPool[NextRandom() % 6u];
            vec1[i] = keyPool[NextRandom() % 5u];
            vec2[i] = NextRandom();
        }
        const int32_t index = static_cast<int32_t>(NextRandom() % (n + 3u)) - 1;
        uint32_t listOut[2][8] = {}, vec1Out[2][8] = {}, vec2Out[2][8] = {};
        int32_t counts[2] = {0, 0};
        uint8_t flags[2] = {0, 0};
        uint32_t sizes[2][2] = {};
        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x2080];
            memset(self, 0, sizeof self);
            uint8_t *head = static_cast<uint8_t *>(game_new(12));
            *reinterpret_cast<uint8_t **>(head) = head;
            *reinterpret_cast<uint8_t **>(head + 4) = head;
            for (uint32_t i = 0; i < n; ++i) {
                uint8_t *node = static_cast<uint8_t *>(game_new(12));
                *reinterpret_cast<uint32_t *>(node + 8) = ids[i];
                uint8_t *prev = *reinterpret_cast<uint8_t **>(head + 4);
                *reinterpret_cast<uint8_t **>(node) = head;
                *reinterpret_cast<uint8_t **>(node + 4) = prev;
                *reinterpret_cast<uint8_t **>(prev) = node;
                *reinterpret_cast<uint8_t **>(head + 4) = node;
            }
            *reinterpret_cast<uint8_t **>(self + 0x206C) = head;
            *reinterpret_cast<int32_t *>(self + 0x2070) = static_cast<int32_t>(n);
            /* the two dword vectors: the base at +0x2038 (first +0x203C, last +0x2040) and at +0x2048 (first +0x204C, last +0x2050) */
            uint32_t *store1 = n ? static_cast<uint32_t *>(game_new(4 * n)) : nullptr;
            uint32_t *store2 = n ? static_cast<uint32_t *>(game_new(4 * n)) : nullptr;
            for (uint32_t i = 0; i < n; ++i) {
                store1[i] = vec1[i];
                store2[i] = vec2[i];
            }
            *reinterpret_cast<uint32_t **>(self + 0x203C) = store1;
            *reinterpret_cast<uint32_t **>(self + 0x2040) = store1 + n;
            *reinterpret_cast<uint32_t **>(self + 0x2044) = store1 + n;
            *reinterpret_cast<uint32_t **>(self + 0x204C) = store2;
            *reinterpret_cast<uint32_t **>(self + 0x2050) = store2 + n;
            *reinterpret_cast<uint32_t **>(self + 0x2054) = store2 + n;
            if (run == 0) {
                S4R_CAIDarkTribe_RemoveIndex_500360(self, index);
            } else {
                OriginalBytes swap(0x00500360u, bytes);
                reinterpret_cast<Fn>(0x00500360u)(self, index);
            }
            counts[run] = *reinterpret_cast<int32_t *>(self + 0x2070);
            flags[run] = self[0x24];
            int idx = 0;
            for (uint8_t *node = *reinterpret_cast<uint8_t **>(head); node != head; node = *reinterpret_cast<uint8_t **>(node))
                if (idx < 8) listOut[run][idx++] = *reinterpret_cast<uint32_t *>(node + 8);
            uint32_t *f1 = *reinterpret_cast<uint32_t **>(self + 0x203C), *l1 = *reinterpret_cast<uint32_t **>(self + 0x2040);
            uint32_t *f2 = *reinterpret_cast<uint32_t **>(self + 0x204C), *l2 = *reinterpret_cast<uint32_t **>(self + 0x2050);
            sizes[run][0] = static_cast<uint32_t>(l1 - f1);
            sizes[run][1] = static_cast<uint32_t>(l2 - f2);
            for (uint32_t i = 0; i < sizes[run][0] && i < 8; ++i) vec1Out[run][i] = f1[i];
            for (uint32_t i = 0; i < sizes[run][1] && i < 8; ++i) vec2Out[run][i] = f2[i];
            for (uint8_t *node = *reinterpret_cast<uint8_t **>(head); node != head;) {
                uint8_t *next = *reinterpret_cast<uint8_t **>(node);
                game_delete(node);
                node = next;
            }
            game_delete(head);
            if (store1) game_delete(store1);
            if (store2) game_delete(store2);
        }
        if (counts[0] != counts[1] || flags[0] != flags[1] || sizes[0][0] != sizes[1][0] || sizes[0][1] != sizes[1][1] ||
            memcmp(listOut[0], listOut[1], sizeof listOut[0]) != 0 || memcmp(vec1Out[0], vec1Out[1], sizeof vec1Out[0]) != 0 ||
            memcmp(vec2Out[0], vec2Out[1], sizeof vec2Out[0]) != 0) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x500360 first mismatch (n %u index %d): rebuilt count %d sizes %u/%u, original count %d sizes %u/%u",
                        (unsigned)n, (int)index, (int)counts[0], (unsigned)sizes[0][0], (unsigned)sizes[0][1], (int)counts[1],
                        (unsigned)sizes[1][0], (unsigned)sizes[1][1]);
        }
    }
    S4R_Log("aidiff: 0x500360 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the record replacement 0x5001D0 (stdcall, the object, the index and a 6-byte record; ret 0xC). Each trial builds the same
 * state twice: the cell table at +0x28 (random words in the 16 x 16 corner), the 8-byte record vector at +0x2028 with random
 * keys in that corner, and a random source record. Both runs are compared on the return value, the cell table and the
 * records. Indices outside the vector must return false and change nothing. */
static int TestSetRecord5001D0()
{
    using Fn = uint8_t(CC_STDCALL *)(void *, int32_t, const uint8_t *);
    static const uint8_t bytes[5] = {0x56, 0x8B, 0x74, 0x24, 0x0C};
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        const uint32_t n = NextRandom() % 6u;
        uint64_t records[5];
        uint16_t cells[16][16];
        for (uint32_t i = 0; i < n; ++i) {
            const uint32_t x = NextRandom() % 16u, y = NextRandom() % 16u;
            records[i] = (static_cast<uint64_t>(NextRandom()) << 32) | ((y << 16) | x);
        }
        for (auto &row : cells)
            for (auto &cell : row)
                cell = static_cast<uint16_t>(NextRandom());
        uint8_t src[8];
        const uint32_t sx = NextRandom() % 16u, sy = NextRandom() % 16u;
        const uint32_t srcKey = (sy << 16) | sx;
        memcpy(src, &srcKey, 4);
        const uint16_t srcWord = static_cast<uint16_t>(NextRandom());
        memcpy(src + 4, &srcWord, 2);
        const int32_t index = static_cast<int32_t>(NextRandom() % (n + 3u)) - 1;
        uint8_t result[2] = {};
        uint64_t recOut[2][5] = {};
        uint16_t cellOut[2][16][16] = {};
        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x2080];
            memset(self, 0, sizeof self);
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    *reinterpret_cast<uint16_t *>(self + 0x28 + ((y << 6) + x) * 2) = cells[y][x];
            uint64_t *store = n ? static_cast<uint64_t *>(game_new(8 * n)) : nullptr;
            for (uint32_t i = 0; i < n; ++i)
                store[i] = records[i];
            *reinterpret_cast<uint64_t **>(self + 0x202C) = store;
            *reinterpret_cast<uint64_t **>(self + 0x2030) = store ? store + n : nullptr;
            *reinterpret_cast<uint64_t **>(self + 0x2034) = store ? store + n : nullptr;
            if (run == 0) {
                result[run] = S4R_CAIDarkTribe_SetRecord_5001D0(self, index, src) ? 1 : 0;
            } else {
                OriginalBytes swap(0x005001D0u, bytes);
                result[run] = reinterpret_cast<Fn>(0x005001D0u)(self, index, src);
            }
            for (uint32_t i = 0; i < n && i < 5; ++i)
                recOut[run][i] = store[i];
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    cellOut[run][y][x] = *reinterpret_cast<uint16_t *>(self + 0x28 + ((y << 6) + x) * 2);
            if (store)
                game_delete(store);
        }
        if (result[0] != result[1] || memcmp(recOut[0], recOut[1], sizeof recOut[0]) != 0 ||
            memcmp(cellOut[0], cellOut[1], sizeof cellOut[0]) != 0) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x5001D0 first mismatch (n %u index %d): rebuilt %u, original %u", (unsigned)n, (int)index,
                        (unsigned)result[0], (unsigned)result[1]);
        }
    }
    S4R_Log("aidiff: 0x5001D0 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the record removal 0x500260 (stdcall, the object and an index; ret 8). Each trial builds the same state twice: the cell table
 * at +0x28 (random words), the 8-byte record vector at +0x2028 with random keys in the 16 x 16 corner, and a random index from
 * -1 to one past the end. Both runs are compared on the resulting count, the records and the cell table. */
static int TestRemoveRecord500260()
{
    static const uint8_t bytes[5] = {0x8B, 0x4C, 0x24, 0x04, 0x83};
    using Fn = void(CC_STDCALL *)(void *, int32_t);
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        const uint32_t n = NextRandom() % 6u;
        uint64_t records[5];
        uint16_t cells[16][16];
        for (uint32_t i = 0; i < n; ++i) {
            const uint32_t x = NextRandom() % 16u, y = NextRandom() % 16u;
            records[i] = (static_cast<uint64_t>(NextRandom()) << 32) | ((y << 16) | x);
        }
        for (auto &row : cells)
            for (auto &cell : row)
                cell = static_cast<uint16_t>(NextRandom());
        const int32_t index = static_cast<int32_t>(NextRandom() % (n + 3u)) - 1;
        uint32_t countOut[2] = {};
        uint64_t recOut[2][5] = {};
        uint16_t cellOut[2][16][16] = {};
        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x2080];
            memset(self, 0, sizeof self);
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    *reinterpret_cast<uint16_t *>(self + 0x28 + ((y << 6) + x) * 2) = cells[y][x];
            uint64_t *store = n ? static_cast<uint64_t *>(game_new(8 * n)) : nullptr;
            for (uint32_t i = 0; i < n; ++i)
                store[i] = records[i];
            *reinterpret_cast<uint64_t **>(self + 0x202C) = store;
            *reinterpret_cast<uint64_t **>(self + 0x2030) = store ? store + n : nullptr;
            *reinterpret_cast<uint64_t **>(self + 0x2034) = store ? store + n : nullptr;
            if (run == 0) {
                S4R_CAIDarkTribe_RemoveRecord_500260(self, index);
            } else {
                OriginalBytes swap(0x00500260u, bytes);
                reinterpret_cast<Fn>(0x00500260u)(self, index);
            }
            uint64_t *first = *reinterpret_cast<uint64_t **>(self + 0x202C);
            uint64_t *last = *reinterpret_cast<uint64_t **>(self + 0x2030);
            countOut[run] = first ? static_cast<uint32_t>(last - first) : 0u;
            for (uint32_t i = 0; i < countOut[run] && i < 5; ++i)
                recOut[run][i] = first[i];
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    cellOut[run][y][x] = *reinterpret_cast<uint16_t *>(self + 0x28 + ((y << 6) + x) * 2);
            if (store)
                game_delete(store);
        }
        if (countOut[0] != countOut[1] || memcmp(recOut[0], recOut[1], sizeof recOut[0]) != 0 ||
            memcmp(cellOut[0], cellOut[1], sizeof cellOut[0]) != 0) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x500260 first mismatch (n %u index %d): rebuilt count %u, original %u", (unsigned)n,
                        (int)index, (unsigned)countOut[0], (unsigned)countOut[1]);
        }
    }
    S4R_Log("aidiff: 0x500260 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the record append 0x500180 (thiscall, the object and a pointer to an 8-byte record; ret 4). Each trial builds the same state twice:
 * the cell table at +0x28 (random words), a record vector with n random records in the 16 x 16 corner (with room for one more so
 * the append does not reallocate; on a quarter of the trials the vector starts empty) and a random record. Both runs are compared
 * on the count, the records and the cell table. */
static int TestAppendRecord500180()
{
    static const uint8_t bytes[5] = {0x53, 0x56, 0x57, 0x8B, 0xF9};
    using Fn = void(CC_THISCALL *)(void *, const uint64_t *);
    int mismatches = 0;
    for (int t = 0; t < 200; ++t) {
        const bool emptyStart = NextRandom() % 4u == 0u;
        const uint32_t n = emptyStart ? 0u : NextRandom() % 6u;
        uint64_t records[5];
        uint16_t cells[16][16];
        for (uint32_t i = 0; i < n; ++i) {
            const uint32_t x = NextRandom() % 16u, y = NextRandom() % 16u;
            records[i] = (static_cast<uint64_t>(NextRandom()) << 32) | ((y << 16) | x);
        }
        for (auto &row : cells)
            for (auto &cell : row)
                cell = static_cast<uint16_t>(NextRandom());
        const uint32_t nx = NextRandom() % 16u, ny = NextRandom() % 16u;
        const uint64_t added = (static_cast<uint64_t>(NextRandom()) << 32) | ((ny << 16) | nx);
        uint32_t countOut[2] = {};
        uint64_t recOut[2][6] = {};
        uint16_t cellOut[2][16][16] = {};
        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x2080];
            memset(self, 0, sizeof self);
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    *reinterpret_cast<uint16_t *>(self + 0x28 + ((y << 6) + x) * 2) = cells[y][x];
            uint64_t *store = emptyStart ? nullptr : static_cast<uint64_t *>(game_new(8 * (n + 1)));
            for (uint32_t i = 0; i < n; ++i)
                store[i] = records[i];
            *reinterpret_cast<uint64_t **>(self + 0x202C) = store;
            *reinterpret_cast<uint64_t **>(self + 0x2030) = store ? store + n : nullptr;
            *reinterpret_cast<uint64_t **>(self + 0x2034) = store ? store + n + 1 : nullptr;
            if (run == 0) {
                S4R_CAIDarkTribe_AppendRecord_500180(self, &added);
            } else {
                OriginalBytes swap(0x00500180u, bytes);
                reinterpret_cast<Fn>(0x00500180u)(self, &added);
            }
            uint64_t *first = *reinterpret_cast<uint64_t **>(self + 0x202C);
            uint64_t *last = *reinterpret_cast<uint64_t **>(self + 0x2030);
            countOut[run] = first ? static_cast<uint32_t>(last - first) : 0u;
            for (uint32_t i = 0; i < countOut[run] && i < 6; ++i)
                recOut[run][i] = first[i];
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    cellOut[run][y][x] = *reinterpret_cast<uint16_t *>(self + 0x28 + ((y << 6) + x) * 2);
            if (first)
                game_delete(first);
        }
        if (countOut[0] != countOut[1] || memcmp(recOut[0], recOut[1], sizeof recOut[0]) != 0 ||
            memcmp(cellOut[0], cellOut[1], sizeof cellOut[0]) != 0) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x500180 first mismatch (n %u, empty %d): rebuilt count %u, original %u", (unsigned)n,
                        emptyStart ? 1 : 0, (unsigned)countOut[0], (unsigned)countOut[1]);
        }
    }
    S4R_Log("aidiff: 0x500180 200 trials, %d mismatches", mismatches);
    return mismatches;
}

/* the neighbour test 0x5012D0 (stdcall, the area, x and y; ret 0xC). Each trial takes a random area (maxima 0 to 63) and a random
 * centre (0 to 63). One of the six neighbours is set up inside the live cell table (byte +0x20 random, the flag bytes random) so
 * both outcomes occur; its 42 bytes are saved first and restored after both runs. Both runs must return the same boolean. */
static int TestHasMarkedNeighbour5012D0()
{
    static const uint8_t bytes[5] = {0x53, 0x8B, 0x5C, 0x24, 0x08};
    using Fn = bool(CC_STDCALL *)(void *, int32_t, int32_t);
    int mismatches = 0;
    int trues = 0;
    for (int t = 0; t < 200; ++t) {
        int32_t area[6] = {};
        area[2] = static_cast<int32_t>(NextRandom() % 64u);
        area[3] = static_cast<int32_t>(NextRandom() % 64u);
        const int32_t x = static_cast<int32_t>(NextRandom() % 64u);
        const int32_t y = static_cast<int32_t>(NextRandom() % 64u);
        const uint32_t k = NextRandom() % 6u;
        const int32_t tx = x + *reinterpret_cast<const int32_t *>(0x005F7F68 + 8 * k);
        const int32_t ty = y + *reinterpret_cast<const int32_t *>(0x005F7F6C + 8 * k);
        const bool inside = tx >= 0 && ty >= 0 && tx <= area[2] && ty <= area[3];
        uint8_t saved[42] = {};
        uint8_t *cell = nullptr;
        if (inside) {
            cell = reinterpret_cast<uint8_t *>(0x007DB3A8) + 42 * ((ty << 6) + tx);
            memcpy(saved, cell, sizeof saved);
            cell[0x20] = static_cast<uint8_t>(NextRandom() % 2u);
            cell[0x21] = static_cast<uint8_t>(NextRandom() % 2u);
            cell[0x22] = 0;
            cell[0x23] = 0;
            cell[0x27] = static_cast<uint8_t>(NextRandom());
        }
        const bool rebuilt = S4R_CAIDarkTribe_HasMarkedNeighbour_5012D0(area, x, y);
        bool original = false;
        {
            OriginalBytes swap(0x005012D0u, bytes);
            original = reinterpret_cast<Fn>(0x005012D0u)(area, x, y);
        }
        if (inside)
            memcpy(cell, saved, sizeof saved);
        trues += rebuilt ? 1 : 0;
        if (rebuilt != original) {
            if (mismatches++ == 0)
                S4R_Log("aidiff: 0x5012D0 first mismatch (area %d x %d, at %d %d): rebuilt %d, original %d", (int)area[2],
                        (int)area[3], (int)x, (int)y, rebuilt ? 1 : 0, original ? 1 : 0);
        }
    }
    S4R_Log("aidiff: 0x5012D0 200 trials, %d mismatches (%d true)", mismatches, trues);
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
    int failures = TestPickers() + TestPick5171B0() + TestPick516F40() + TestPick517380() + TestPick517580() + TestVectorSearch500560() + TestCellWord500330() + TestRecordCount501640() + TestRemoveKeyed500640() + TestRemoveIndex500360() + TestSetRecord5001D0() + TestRemoveRecord500260() + TestAppendRecord500180() + TestHasMarkedNeighbour5012D0();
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
