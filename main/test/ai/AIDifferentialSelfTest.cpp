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
/* 0x4FFC90 (stdcall, ret 8): the visit of one cell by packed position (x low word, y high word). Ten scenarios cycle through the
 * 200 trials: 0 position outside the area; 1 unflagged cell, no marked neighbour; 2 unflagged cell, marked neighbour (flag test
 * on the cell itself); 3 flagged cell with a word; 4 unflagged, marked neighbour above; 5 unflagged, marked neighbour below;
 * 6 unflagged, no cell word (the append 0x500180 sets the word to the new record, and the visit goes on to the neighbour branch); 7 unflagged, record value nonzero; 8 unflagged, no marks, table entry zero;
 * 9 unflagged, no marks, table entry nonzero. Both runs build identical state (the same plan), the rebuilt call runs first and the
 * original second, and every observable part of the state is compared: the head bytes, the +0x28 and +0x2084 tables, the records
 * (6 bytes each), and the id, second, search and cell vectors. The effect of each call is counted per kind. */
struct VisitPlan {
    uint32_t packed;
    uint8_t cell[18][18][5];   /* +0x20, +0x21, +0x22, +0x23, +0x27 of the global cell records at 0x7DB3A8 */
    uint16_t word[18][18];     /* the cell words of the table at +0x28 (stored at (y << 6) + x) */
    uint32_t recN;
    uint64_t rec[4];           /* the records at +0x2028: key in the low dword, value in the high dword */
    uint32_t idsN, ids[4], searchN, search[4], cellsN, cells[4];
    uint32_t second[4];
    uint16_t table[4096];      /* the table at +0x2084 */
};

struct VisitState {
    uint8_t head[0x28];
    uint8_t words[0x2000];
    uint32_t recCount;
    uint64_t recs[8];
    uint32_t idsN;
    uint32_t ids[8];
    uint32_t secondN;
    uint32_t second[8];
    uint32_t searchN;
    uint32_t search[8];
    uint32_t cellsN;
    uint32_t cells[8];
    uint8_t table2[0x2000];
};

static uint8_t *VisitCell(int x, int y)
{
    return reinterpret_cast<uint8_t *>(0x007DB3A8u) + 42u * ((static_cast<uint32_t>(y) << 6) + static_cast<uint32_t>(x));
}

static void DrawVisitPlan(VisitPlan &p, int t)
{
    const int sc = t % 10;
    int x = 0;
    int y = 0;
    if (sc == 0) {
        const uint32_t v = NextRandom() % 4u;
        x = static_cast<int>(NextRandom() % 16u);
        if (v == 0)
            x = 16;
        else if (v == 3)
            x = 0xFFFF;
        else
            y = (v == 1) ? -1 : 16;
    } else {
        x = 1 + static_cast<int>(NextRandom() % 14u);
        y = 1 + static_cast<int>(NextRandom() % 14u);
    }
    p.packed = (static_cast<uint32_t>(y) << 16) | static_cast<uint32_t>(x);
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx) {
            uint8_t *c = p.cell[yy][xx];
            for (int k = 0; k < 5; ++k)
                c[k] = static_cast<uint8_t>(NextRandom() & 1u);
            p.word[yy][xx] = 0;
        }
    p.recN = 3u + (NextRandom() & 1u);
    for (uint32_t i = 0; i < 4; ++i) {
        const uint32_t kx = NextRandom() % 16u, ky = NextRandom() % 16u;
        p.rec[i] = (static_cast<uint64_t>(NextRandom() % 4u) << 32) | ((ky << 16) | kx);
    }
    if (sc != 0) {
        for (int yy = 0; yy < 18; ++yy)
            for (int xx = 0; xx < 18; ++xx) {
                uint8_t *c = p.cell[yy][xx];
                if (sc == 1)
                    c[0] = 0;   /* no neighbour with an entry byte: the marked test of 0x5012D0 fails */
                else if (sc == 2) {
                    c[0] = 1;   /* every neighbour is marked and unflagged */
                    c[1] = c[2] = c[3] = c[4] = 0;
                }
            }
        uint8_t *probed = p.cell[y][x];
        const bool pathB = sc == 1 || sc == 2;
        if (pathB) {
            probed[0] = 0;
            probed[1] = probed[2] = probed[3] = probed[4] = 0;
            if (sc == 2) {
                probed[1] = 1;
                probed[4] = 1;   /* the flagged cell goes to the id and search vectors */
            }
        } else {
            const bool flagged = sc == 3;
            probed[0] = 1;
            probed[1] = probed[2] = probed[3] = flagged ? 1 : 0;
            probed[4] = flagged ? 1 : 0;
            p.word[y][x] = (sc == 6) ? 0 : 1;
            p.rec[0] = (static_cast<uint64_t>(sc == 7 ? 2u : 0u) << 32) | p.packed;
            p.word[y - 1][x] = (sc == 4) ? 2 : 0;
            p.word[y + 1][x] = (sc == 5) ? 3 : 0;
            p.rec[1] = (static_cast<uint64_t>(sc == 4 ? 1u : 0u) << 32) | (static_cast<uint32_t>(y - 1) << 16) | static_cast<uint32_t>(x);
            p.rec[2] = (static_cast<uint64_t>(sc == 5 ? 2u : 0u) << 32) | (static_cast<uint32_t>(y + 1) << 16) | static_cast<uint32_t>(x);
        }
    }
    p.idsN = NextRandom() % 4u;
    p.searchN = NextRandom() % 4u;
    p.cellsN = NextRandom() % 3u;
    for (uint32_t i = 0; i < 4; ++i) {
        p.ids[i] = (NextRandom() % 16u) | ((NextRandom() % 16u) << 16);
        p.second[i] = NextRandom();
        p.search[i] = (NextRandom() % 16u) | ((NextRandom() % 16u) << 16);
        p.cells[i] = NextRandom() % 9u;
    }
    if (NextRandom() & 1u) {
        p.ids[0] = p.packed;   /* the id is present: the flagged insert skips it */
        if (p.idsN == 0)
            p.idsN = 1;
    }
    if (NextRandom() & 1u) {
        p.search[0] = p.packed;
        if (p.searchN == 0)
            p.searchN = 1;
    }
    for (uint32_t i = 0; i < 4096; ++i)
        p.table[i] = (NextRandom() & 1u) ? static_cast<uint16_t>(1u + NextRandom() % 9u) : 0u;
    if (sc != 0) {
        const uint32_t idx = (static_cast<uint32_t>(y) << 6) + static_cast<uint32_t>(x);
        p.table[idx] = (sc == 9) ? 5 : 0;
    }
}

static const uint8_t *VisitVectorFirst(const uint8_t *self, uint32_t off)
{
    return *reinterpret_cast<const uint8_t *const *>(self + off + 4);
}

static uint32_t VisitVectorCount(const uint8_t *self, uint32_t off, uint32_t elem)
{
    const uint8_t *first = VisitVectorFirst(self, off);
    const uint8_t *last = *reinterpret_cast<const uint8_t *const *>(self + off + 8);
    return first ? static_cast<uint32_t>((last - first) / static_cast<long>(elem)) : 0u;
}

static void SetVisitVector(uint8_t *self, uint32_t off, const void *data, uint32_t count, uint32_t elem)
{
    /* two elements of room beyond the count, so the one insertion of the visit does not reallocate */
    uint8_t *store = static_cast<uint8_t *>(game_new(elem * (count + 2u)));
    if (count)
        memcpy(store, data, elem * count);
    *reinterpret_cast<uint8_t **>(self + off + 4) = store;
    *reinterpret_cast<uint8_t **>(self + off + 8) = store + elem * count;
    *reinterpret_cast<uint8_t **>(self + off + 12) = store + elem * (count + 2u);
}

static void BuildVisitState(uint8_t *self, const VisitPlan &p)
{
    memset(self, 0, 0x4100);
    *reinterpret_cast<int32_t *>(self + 8) = 16;
    *reinterpret_cast<int32_t *>(self + 0xC) = 16;
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            *reinterpret_cast<uint16_t *>(self + 0x28 + ((yy << 6) + xx) * 2) = p.word[yy][xx];
    SetVisitVector(self, 0x2028, p.rec, p.recN, 8);
    SetVisitVector(self, 0x2038, p.ids, p.idsN, 4);
    SetVisitVector(self, 0x2048, p.second, p.idsN, 4);
    SetVisitVector(self, 0x2058, p.search, p.searchN, 4);
    SetVisitVector(self, 0x2074, p.cells, p.cellsN, 4);
    memcpy(self + 0x2084, p.table, sizeof p.table);
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx) {
            uint8_t *cell = VisitCell(xx, yy);
            const uint8_t *c = p.cell[yy][xx];
            cell[0x20] = c[0];
            cell[0x21] = c[1];
            cell[0x22] = c[2];
            cell[0x23] = c[3];
            cell[0x27] = c[4];
        }
}

static void CollectVisitState(const uint8_t *self, VisitState &o)
{
    memset(&o, 0, sizeof o);
    memcpy(o.head, self, sizeof o.head);
    memcpy(o.words, self + 0x28, sizeof o.words);
    memcpy(o.table2, self + 0x2084, sizeof o.table2);
    o.recCount = VisitVectorCount(self, 0x2028, 8);
    const uint64_t *recs = reinterpret_cast<const uint64_t *>(VisitVectorFirst(self, 0x2028));
    for (uint32_t i = 0; i < o.recCount && i < 8; ++i)
        o.recs[i] = recs[i] & 0xFFFFFFFFFFFFull;   /* the record is 6 bytes: the key and the value word */
    o.idsN = VisitVectorCount(self, 0x2038, 4);
    o.secondN = VisitVectorCount(self, 0x2048, 4);
    o.searchN = VisitVectorCount(self, 0x2058, 4);
    o.cellsN = VisitVectorCount(self, 0x2074, 4);
    const uint32_t *ids = reinterpret_cast<const uint32_t *>(VisitVectorFirst(self, 0x2038));
    const uint32_t *second = reinterpret_cast<const uint32_t *>(VisitVectorFirst(self, 0x2048));
    const uint32_t *search = reinterpret_cast<const uint32_t *>(VisitVectorFirst(self, 0x2058));
    const uint32_t *cells = reinterpret_cast<const uint32_t *>(VisitVectorFirst(self, 0x2074));
    for (uint32_t i = 0; i < 8; ++i) {
        if (i < o.idsN) o.ids[i] = ids[i];
        if (i < o.secondN) o.second[i] = second[i];
        if (i < o.searchN) o.search[i] = search[i];
        if (i < o.cellsN) o.cells[i] = cells[i];
    }
}

static void FreeVisitVectors(const uint8_t *self)
{
    static const uint32_t offs[] = {0x2028, 0x2038, 0x2048, 0x2058, 0x2074};
    for (uint32_t off : offs)
        if (const uint8_t *first = VisitVectorFirst(self, off))
            game_delete(const_cast<uint8_t *>(first));
}

static void CountVisitEffects(const VisitPlan &p, const VisitState &o, int effects[9], bool &outside)
{
    const int32_t x = static_cast<int32_t>(p.packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(p.packed) >> 16;
    outside = x >= 16 || y < 0 || y >= 16;
    if (outside) {
        effects[8]++;
        return;
    }
    bool none = true;
    if (o.recCount > p.recN) { effects[1]++; none = false; }
    bool set4 = false, set1 = false;
    for (uint32_t i = 0; i < o.recCount && i < 8; ++i) {
        const uint64_t pre = i < p.recN ? (p.rec[i] & 0xFFFFFFFFFFFFull) : 0u;   /* an appended record starts at 0 */
        if (o.recs[i] != pre) {
            const uint32_t value = static_cast<uint32_t>((o.recs[i] >> 32) & 0xFFFFu);
            if (value == 4) set4 = true;
            else if (value == 1) set1 = true;
        }
    }
    if (set4) { effects[2]++; none = false; }
    if (set1) { effects[3]++; none = false; }
    if (o.idsN > p.idsN) { effects[4]++; none = false; }
    if (o.searchN > p.searchN) { effects[5]++; none = false; }
    if (o.cellsN > p.cellsN) { effects[6]++; none = false; }
    if (memcmp(o.table2, p.table, sizeof p.table) != 0) { effects[7]++; none = false; }
    if (none)
        effects[0]++;
}

static int TestVisit4FFC90()
{
    static const uint8_t bytes[5] = {0x83, 0xEC, 0x14, 0x8B, 0x54};
    using Fn = void(CC_STDCALL *)(void *, uint32_t);
    int mismatches = 0;
    int effects[9] = {};
    static uint8_t saved[18][18][42];
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            memcpy(saved[yy][xx], VisitCell(xx, yy), 42);
    for (int t = 0; t < 200; ++t) {
        VisitPlan p;
        DrawVisitPlan(p, t);
        VisitState out[2];
        bool outside = false;
        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x4100];
            BuildVisitState(self, p);
            if (run == 0) {
                S4R_CAIDarkTribe_Visit_4FFC90(self, p.packed);
            } else {
                OriginalBytes swap(0x004FFC90u, bytes);
                reinterpret_cast<Fn>(0x004FFC90u)(self, p.packed);
            }
            CollectVisitState(self, out[run]);
            if (run == 0)
                CountVisitEffects(p, out[0], effects, outside);
            FreeVisitVectors(self);
        }
        if (memcmp(&out[0], &out[1], sizeof(VisitState)) != 0) {
            if (mismatches == 0)
                S4R_Log("aidiff: 0x004FFC90 first mismatch at trial %d (scenario %d) packed 0x%08X", t, t % 10, (unsigned)p.packed);
            ++mismatches;
        }
    }
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            memcpy(VisitCell(xx, yy), saved[yy][xx], 42);
    S4R_Log("aidiff: 0x004FFC90 200 trials, %d mismatches; effects: none %d, appended %d, set4 %d, set1 %d, id %d, search %d, cell %d, table %d, outside %d",
            mismatches, effects[0], effects[1], effects[2], effects[3], effects[4], effects[5], effects[6], effects[7], effects[8]);
    return mismatches;
}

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

static int TestVisit4FFA10();
static int TestSlot6_4FEF10();
static int TestSlot2_4FF040();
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
    int failures = TestPickers() + TestPick5171B0() + TestPick516F40() + TestPick517380() + TestPick517580() + TestVectorSearch500560() + TestCellWord500330() + TestRecordCount501640() + TestRemoveKeyed500640() + TestRemoveIndex500360() + TestSetRecord5001D0() + TestRemoveRecord500260() + TestAppendRecord500180() + TestHasMarkedNeighbour5012D0() + TestVisit4FFC90() + TestVisit4FFA10() + TestSlot6_4FEF10() + TestSlot2_4FF040();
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

/* 0x4FFA10 self-test. The tiling object at 0x5F916C is replaced by a fake whose slot 8 answers from a hash of the neighbour
 * position and a per-trial mask, so both predicate outcomes occur. Both runs see the same answers, and the fake records the call
 * count, the answers and a checksum of the arguments. The returned record is compared on the success exit only, because the
 * original leaves edx:eax undefined on the other exits. */
static uint32_t g_tilingMask = 0;
static uint32_t g_tilingCalls = 0;
static uint32_t g_tilingTrue = 0;
static uint32_t g_tilingSum = 0;
static void *g_fakeVtbl[9];
static void *g_fakeObject[1];

static bool CC_THISCALL FakeTilingSlot8(void *, int32_t x, int32_t y, int32_t nx, int32_t ny)
{
    const uint32_t key = static_cast<uint32_t>(x) * 131u + static_cast<uint32_t>(y) * 31u
                       + static_cast<uint32_t>(nx) * 7u + static_cast<uint32_t>(ny) * 3u;
    const bool answer = ((g_tilingMask >> (key & 31u)) & 1u) != 0;
    ++g_tilingCalls;
    if (answer)
        ++g_tilingTrue;
    g_tilingSum = g_tilingSum * 1000003u + key;
    return answer;
}

static uint32_t PackVisit(int32_t x, int32_t y)
{
    return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
}

/* 0x5F916C holds the CTiling object pointer in read-only data: the page is made writable for the write and restored after */
static void SetTilingObject(void *obj)
{
    DWORD old = 0;
    VirtualProtect(reinterpret_cast<LPVOID>(0x005F916Cu), sizeof(void *), PAGE_READWRITE, &old);
    *reinterpret_cast<void **>(0x005F916Cu) = obj;
    VirtualProtect(reinterpret_cast<LPVOID>(0x005F916Cu), sizeof(void *), old, &old);
}

static int TestVisit4FFA10()
{
    static const uint8_t bytes[5] = {0x83, 0xEC, 0x0C, 0x8B, 0x54};
    using Fn = uint64_t(CC_STDCALL *)(void *, uint32_t, uint32_t);
    static uint8_t saved[18][18][42];
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            memcpy(saved[yy][xx], VisitCell(xx, yy), 42);
    void *savedTiling = *reinterpret_cast<void **>(0x005F916Cu);
    g_fakeVtbl[8] = reinterpret_cast<void *>(&FakeTilingSlot8);
    g_fakeObject[0] = g_fakeVtbl;
    SetTilingObject(g_fakeObject);

    /* classes: 0 bounds; 1 unflagged, no word; 2 unflagged, word and nonzero byte at +0x20; 3 unflagged removal;
     * 4 flagged, entry test ends the call; 5 success; 6 miss, zero word below; 7 miss, index past the record count.
     * The kinds below force each class; the classes are read from the pre-state (unflagged) or the final state. */
    enum { kBounds, kUnflaggedNoWord, kUnflaggedByte, kUnflaggedRemoval, kFlaggedEntry, kSuccess, kMissZero, kMissPast, kClasses };
    int exits[kClasses] = {};
    int neighbourTrials = 0;
    int mismatches = 0;
    const int trials = 600;
    struct Run {
        VisitState s;
        uint64_t ret;
        uint32_t calls, trues, sum;
    };
    static Run r[2];
    for (int t = 0; t < trials; ++t) {
        VisitPlan p;
        DrawVisitPlan(p, t);
        int32_t x = static_cast<int32_t>(NextRandom() % 16u);
        int32_t y = static_cast<int32_t>(NextRandom() % 16u);
        uint32_t flagArg = NextRandom();
        uint32_t packed = PackVisit(x, y);
        const uint32_t kind = static_cast<uint32_t>(t % 10);
        switch (kind) {
        case 0:   /* bounds: x of 16 or 17, or y of -1 or 16 */
            if (NextRandom() & 1u)
                x = 16 + static_cast<int32_t>(NextRandom() % 2u);
            else
                y = (NextRandom() & 1u) ? -1 : 16;
            packed = PackVisit(x, y);
            break;
        case 1:
        case 2:   /* success: a record index inside the count below the cell */
            flagArg |= 1u;
            p.recN = 2 + NextRandom() % 2u;
            p.word[y + 1][x] = static_cast<uint16_t>(1 + NextRandom() % 2u);
            break;
        case 3:   /* unflagged removal: a word and a zero byte at +0x20 */
            flagArg &= ~0xFFu;
            p.word[y][x] = static_cast<uint16_t>(1 + NextRandom() % 2u);
            p.cell[y][x][0] = 0;
            if (p.recN == 0)
                p.recN = 1;
            break;
        case 4:   /* unflagged, word and nonzero byte at +0x20: early exit */
            flagArg &= ~0xFFu;
            p.word[y][x] = static_cast<uint16_t>(1 + NextRandom() % 2u);
            p.cell[y][x][0] = static_cast<uint8_t>(1 + NextRandom() % 255u);
            break;
        case 5:   /* unflagged, no word: early exit */
            flagArg &= ~0xFFu;
            p.word[y][x] = 0;
            break;
        case 6:   /* flagged miss: the word below is zero */
            flagArg |= 1u;
            p.word[y + 1][x] = 0;
            break;
        case 7:   /* flagged miss: the index below is past the record count */
            flagArg |= 1u;
            p.recN = 1 + NextRandom() % 3u;
            p.word[y + 1][x] = static_cast<uint16_t>(p.recN + 1);
            break;
        case 8:   /* bounds: packed low word 0xFFFF (unsigned, so outside) */
            packed = 0x0000FFFFu;
            break;
        default:  /* bounds: packed high word 0x7FFF */
            packed = (0x7FFFu << 16) + 5u;
            break;
        }
        p.packed = packed;
        g_tilingMask = NextRandom();

        const int32_t px = static_cast<int32_t>(packed & 0xFFFFu);
        const int32_t py = static_cast<int32_t>(packed) >> 16;
        const bool inside = px < 16 && py >= 0 && py < 16;
        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x4100];
            BuildVisitState(self, p);
            g_tilingCalls = g_tilingTrue = g_tilingSum = 0;
            if (run == 0) {
                r[0].ret = S4R_CAIDarkTribe_Visit_4FFA10(self, packed, flagArg);
            } else {
                OriginalBytes swap(0x004FFA10u, bytes);
                r[1].ret = reinterpret_cast<Fn>(0x004FFA10u)(self, packed, flagArg);
            }
            r[run].calls = g_tilingCalls;
            r[run].trues = g_tilingTrue;
            r[run].sum = g_tilingSum;
            CollectVisitState(self, r[run].s);
            FreeVisitVectors(self);
        }

        /* the expected success comes from the state both runs share: the flagged path reached the end and the word
         * below minus 1 is a record index inside the final count */
        const bool flagged = (flagArg & 0xFFu) != 0;
        const bool passed = r[0].s.head[0x25] != 0;
        uint16_t finalWord = 0;
        bool expectSuccess = false;
        if (inside && flagged && passed) {
            finalWord = *reinterpret_cast<const uint16_t *>(r[0].s.words + 2 * (((py + 1) << 6) + px));
            expectSuccess = finalWord != 0 && static_cast<int32_t>(finalWord) - 1 < static_cast<int32_t>(r[0].s.recCount);
        }

        if (!inside)
            ++exits[kBounds];
        else if (!flagged) {
            if (p.word[py][px] == 0)
                ++exits[kUnflaggedNoWord];
            else if (p.cell[py][px][0] != 0)
                ++exits[kUnflaggedByte];
            else
                ++exits[kUnflaggedRemoval];
        } else if (!passed)
            ++exits[kFlaggedEntry];
        else if (expectSuccess)
            ++exits[kSuccess];
        else if (finalWord == 0)
            ++exits[kMissZero];
        else
            ++exits[kMissPast];
        if (inside && flagged && passed && r[0].trues)
            ++neighbourTrials;

        const bool stateDiffers = memcmp(&r[0].s, &r[1].s, sizeof(VisitState)) != 0;
        const bool callsDiffer = r[0].calls != r[1].calls || r[0].trues != r[1].trues || r[0].sum != r[1].sum;
        /* on the success exit the record must match the original; on every other exit the port returns 0 */
        const bool retBad = expectSuccess ? r[0].ret != r[1].ret : r[0].ret != 0;
        if (stateDiffers || callsDiffer || retBad) {
            if (mismatches == 0)
                S4R_Log("aidiff: 0x004FFA10 first mismatch at trial %d packed 0x%08X flag 0x%08X: state %d calls %d/%d ret %d",
                        t, (unsigned)packed, (unsigned)flagArg, stateDiffers ? 1 : 0, (int)r[0].calls, (int)r[1].calls,
                        retBad ? 1 : 0);
            ++mismatches;
        }
    }

    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            memcpy(VisitCell(xx, yy), saved[yy][xx], 42);
    SetTilingObject(savedTiling);
    S4R_Log("aidiff: 0x004FFA10 %d trials, %d mismatches; exits: bounds %d, unflagged-no-word %d, unflagged-byte %d, unflagged-removal %d, flagged-entry %d, success %d, miss-zero-word %d, miss-past-count %d; neighbour-visit trials %d",
            trials, mismatches, exits[kBounds], exits[kUnflaggedNoWord], exits[kUnflaggedByte], exits[kUnflaggedRemoval],
            exits[kFlaggedEntry], exits[kSuccess], exits[kMissZero], exits[kMissPast], neighbourTrials);
    return mismatches;
}

/* 0x4FEF10 (slot 6): the list removal, the block count and the visit. The original body runs on the same state as the port;
 * the helpers it calls and the visit are the ported ones, so the comparison checks the slot 6 body. Exit kinds are set by
 * construction (kind = trial % 10), see the enum. */
struct SlotListPlan {
    uint32_t count;
    uint32_t ids[12];
    uint32_t blockN;
    uint32_t blocks[4];
    uint32_t counts[4];
};

struct SlotListSnap {
    int32_t count;
    uint32_t n;
    uint32_t ids[16];
};

static uint32_t SlotPosId(int32_t x, int32_t y)
{
    return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
}

static uint32_t SlotBlock(int32_t x, int32_t y)
{
    return (static_cast<uint32_t>(y >> 4) << 16) + static_cast<uint32_t>(x >> 4);
}

static void BuildSlotState(uint8_t *self, const VisitPlan &p, const SlotListPlan &lp)
{
    BuildVisitState(self, p);
    /* the id vector at 0x2038 is the one IndexOfValue searches (its first pointer is at 0x203C): it holds the block
     * positions, and the counts at 0x2048 run parallel to it. Replace the two vectors BuildVisitState made, then build the
     * list. (A vector at 0x203C would overlap the one at 0x2038: SetVisitVector writes at off+4..off+12.) */
    game_delete(const_cast<uint8_t *>(VisitVectorFirst(self, 0x2038)));
    SetVisitVector(self, 0x2038, lp.blocks, lp.blockN, 4);
    game_delete(const_cast<uint8_t *>(VisitVectorFirst(self, 0x2048)));
    SetVisitVector(self, 0x2048, lp.counts, lp.blockN, 4);
    uint8_t *sentinel = static_cast<uint8_t *>(game_new(12));
    *reinterpret_cast<uint8_t **>(sentinel) = sentinel;
    *reinterpret_cast<uint8_t **>(sentinel + 4) = sentinel;
    *reinterpret_cast<uint32_t *>(sentinel + 8) = 0;
    *reinterpret_cast<uint8_t **>(self + 0x206C) = sentinel;
    for (uint32_t i = 0; i < lp.count; ++i) {
        uint8_t *node = static_cast<uint8_t *>(game_new(12));
        uint8_t *last = *reinterpret_cast<uint8_t **>(sentinel + 4);
        *reinterpret_cast<uint8_t **>(node) = sentinel;
        *reinterpret_cast<uint8_t **>(node + 4) = last;
        *reinterpret_cast<uint32_t *>(node + 8) = lp.ids[i];
        *reinterpret_cast<uint8_t **>(last) = node;
        *reinterpret_cast<uint8_t **>(sentinel + 4) = node;
    }
    *reinterpret_cast<int32_t *>(self + 0x2070) = static_cast<int32_t>(lp.count);
}

/* reads the list in order and frees the nodes that remain (and the sentinel) */
static void SnapshotSlotList(uint8_t *self, SlotListSnap &o)
{
    uint8_t *sentinel = *reinterpret_cast<uint8_t **>(self + 0x206C);
    o.count = *reinterpret_cast<int32_t *>(self + 0x2070);
    o.n = 0;
    uint8_t *node = *reinterpret_cast<uint8_t **>(sentinel);
    while (node != sentinel) {
        if (o.n < 16)
            o.ids[o.n++] = *reinterpret_cast<uint32_t *>(node + 8);
        uint8_t *next = *reinterpret_cast<uint8_t **>(node);
        game_delete(node);
        node = next;
    }
    game_delete(sentinel);
}

static int TestSlot6_4FEF10()
{
    static const uint8_t bytes[5] = {0x83, 0xEC, 0x08, 0x8B, 0x44};
    using Fn = uint64_t(CC_STDCALL *)(void *, int32_t, int32_t, uint32_t);
    static uint8_t saved[18][18][42];
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            memcpy(saved[yy][xx], VisitCell(xx, yy), 42);
    void *savedTiling = *reinterpret_cast<void **>(0x005F916Cu);
    g_fakeVtbl[8] = reinterpret_cast<void *>(&FakeTilingSlot8);
    g_fakeObject[0] = g_fakeVtbl;
    SetTilingObject(g_fakeObject);

    enum { kNegative, kNotInList, kRemoveFlag, kBoundary, kDuplicates, kBlockAbsent, kCountVisit, kFlaggedEarly, kCellVisit, kCountSixteen, kClasses };
    int exits[kClasses] = {};
    int observedFlagged = 0;
    int observedRemoved = 0;
    int observedZero = 0;
    int mismatches = 0;
    const int trials = 600;
    struct Run {
        VisitState s;
        SlotListSnap l;
        uint64_t ret;
    };
    static Run r[2];
    for (int t = 0; t < trials; ++t) {
        const int kind = t % 10;
        VisitPlan p;
        DrawVisitPlan(p, t);
        SlotListPlan lp;
        memset(&lp, 0, sizeof lp);

        int32_t x = static_cast<int32_t>(NextRandom() % 256u);
        int32_t y = static_cast<int32_t>(NextRandom() % 256u);
        if (kind == kNegative)
            x = -1 - static_cast<int32_t>(NextRandom() % 30u);
        const uint32_t id = SlotPosId(x, y);
        const uint32_t block = SlotBlock(x, y);
        const bool blockPresent = kind == kCountVisit || kind == kFlaggedEarly || kind == kCellVisit || kind == kCountSixteen;
        const int32_t cx = x >> 4;
        const int32_t cy = y >> 4;
        const uint32_t flagArg = NextRandom();

        /* the list: random ids, with the position's id placed by the kind */
        auto fill = [&](uint32_t n) {
            lp.count = n;
            for (uint32_t i = 0; i < n; ++i)
                lp.ids[i] = (NextRandom() % 64u) | ((NextRandom() % 4u) << 16);
        };
        switch (kind) {
        case kNotInList:
            fill(NextRandom() % 6u);
            break;
        case kRemoveFlag:
            fill(1u + NextRandom() % 9u);
            lp.ids[NextRandom() % lp.count] = id;
            break;
        case kBoundary:
            fill(10u + NextRandom() % 2u);
            lp.ids[NextRandom() % lp.count] = id;
            break;
        case kDuplicates: {
            fill(3u + NextRandom() % 4u);
            lp.ids[0] = id;
            lp.ids[lp.count / 2] = id;
            lp.ids[lp.count - 1] = id;
            break;
        }
        default:
            fill(NextRandom() % 6u);
            if (lp.count > 0 && (NextRandom() & 1u))
                lp.ids[NextRandom() % lp.count] = id;
            break;
        }

        /* the block vector: index 0 is the block when the kind needs the block present, and no other entry equals it */
        lp.blockN = 1u + NextRandom() % 4u;
        for (uint32_t i = 0; i < lp.blockN; ++i) {
            lp.blocks[i] = (NextRandom() % 64u) | ((NextRandom() % 4u) << 16);
            lp.counts[i] = NextRandom() % 9u;
            if (!(blockPresent && i == 0))
                while (lp.blocks[i] == block)
                    lp.blocks[i] += 1;
        }
        if (blockPresent) {
            lp.blocks[0] = block;
            lp.counts[0] = kind == kCountVisit ? 16u : (kind == kCountSixteen ? 15u : 4u);
            if (kind == kFlaggedEarly || kind == kCountSixteen) {
                p.cell[cy][cx][4] = 1;      /* +0x27 bit 0 */
                p.cell[cy][cx][1] = 1;      /* +0x21 */
            } else if (kind == kCellVisit) {
                p.cell[cy][cx][1] = p.cell[cy][cx][2] = p.cell[cy][cx][3] = p.cell[cy][cx][4] = 0;
            }
        }

        g_tilingMask = NextRandom();
        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x4100];
            BuildSlotState(self, p, lp);
            if (run == 0) {
                r[0].ret = S4R_CAIDarkTribe_Slot6_4FEF10(self, x, y, flagArg);
            } else {
                /* the original body calls the original EntryFlagged too, so the flagged exit's eax is the original's */
                static const uint8_t entryBytes[5] = {0x8B, 0x44, 0x24, 0x08, 0xF6};
                OriginalBytes swap(0x004FEF10u, bytes);
                OriginalBytes swapEntry(0x00501350u, entryBytes);
                r[1].ret = reinterpret_cast<Fn>(0x004FEF10u)(self, x, y, flagArg);
            }
            CollectVisitState(self, r[run].s);
            SnapshotSlotList(self, r[run].l);
            FreeVisitVectors(self);
        }

        /* the flagged early exit: eax is the cell address with its low byte replaced by 1; edx is not compared there */
        const bool earlyExit = kind == kFlaggedEarly || kind == kCountSixteen;
        uint32_t cellAddr = 0;
        if (blockPresent)
            cellAddr = 0x007DB3A8u + 42u * ((static_cast<uint32_t>(cy) << 6) + static_cast<uint32_t>(cx));
        const bool stateDiffers = memcmp(&r[0].s, &r[1].s, sizeof(VisitState)) != 0;
        const bool listDiffers = r[0].l.count != r[1].l.count || r[0].l.n != r[1].l.n ||
                                 memcmp(r[0].l.ids, r[1].l.ids, sizeof(r[0].l.ids)) != 0;
        bool retBad;
        if (earlyExit)
            retBad = static_cast<uint32_t>(r[0].ret) != ((cellAddr & 0xFFFFFF00u) | 1u) ||
                     static_cast<uint32_t>(r[1].ret) != static_cast<uint32_t>(r[0].ret);
        else
            retBad = r[0].ret != r[1].ret;
        /* observed outcomes, counted from what the two runs did (not from the trial kind) */
        if (earlyExit && static_cast<uint32_t>(r[0].ret) == ((cellAddr & 0xFFFFFF00u) | 1u) && (r[0].ret >> 32) == 0)
            ++observedFlagged;
        if (r[0].l.count < lp.count)
            ++observedRemoved;
        if (r[0].ret == 0)
            ++observedZero;

        ++exits[kind];
        if (stateDiffers || listDiffers || retBad) {
            if (mismatches == 0)
                S4R_Log("aidiff: 0x004FEF10 first mismatch at trial %d kind %d x %d y %d flag 0x%08X: state %d list %d ret %d",
                        t, kind, x, y, (unsigned)flagArg, stateDiffers ? 1 : 0, listDiffers ? 1 : 0, retBad ? 1 : 0);
            ++mismatches;
        }
    }

    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            memcpy(VisitCell(xx, yy), saved[yy][xx], 42);
    SetTilingObject(savedTiling);
    S4R_Log("aidiff: 0x004FEF10 %d trials, %d mismatches; constructed classes: negative %d, not-in-list %d, remove-flag %d, boundary %d, duplicates %d, block-absent %d, count-visit %d, flagged-early %d, cell-visit %d, count-16 %d; observed: flagged exits %d, list removals %d, zero returns %d",
            trials, mismatches, exits[kNegative], exits[kNotInList], exits[kRemoveFlag], exits[kBoundary], exits[kDuplicates],
            exits[kBlockAbsent], exits[kCountVisit], exits[kFlaggedEarly], exits[kCellVisit], exits[kCountSixteen],
            observedFlagged, observedRemoved, observedZero);
    return mismatches;
}

/* 0x4FF040 (slot 2): the list, the own cell and the block vector are built with the same helpers as slot 6. The flag map
 * (0x681CF0) is set in the 3x3 blocks around the query, at random per trial, so the block scans (0x500AA0) and the
 * neighbour counts (0x5013A0) have candidates; the region is restored afterwards. Classes: list-hit (a list node in the
 * block that neighbours the query), list-miss, block-absent (the block is not in the vector: the own cell and the block
 * loop still run), block-present (the block is in the vector too). Observed outcomes are counted from the results. */
static bool SlotIsNeighbour(int32_t x, int32_t y, int32_t tx, int32_t ty)
{
    const int32_t *o = reinterpret_cast<const int32_t *>(0x005F7F68u);
    for (int j = 0; j < 6; ++j)
        if (x + o[2 * j] == tx && y + o[2 * j + 1] == ty)
            return true;
    return false;
}

/* a random cell inside the block (bx, by) that is, or is not, a neighbour of (x, y) */
static bool SlotPickInBlock(uint32_t bx, uint32_t by, int32_t x, int32_t y, bool wantNeighbour, int32_t &tx, int32_t &ty)
{
    for (int tries = 0; tries < 64; ++tries) {
        tx = static_cast<int32_t>(16u * bx + NextRandom() % 16u);
        ty = static_cast<int32_t>(16u * by + NextRandom() % 16u);
        if (SlotBlock(tx, ty) == SlotBlock(x, y) && (tx != x || ty != y) && SlotIsNeighbour(x, y, tx, ty) == wantNeighbour)
            return true;
    }
    return false;
}

static int TestSlot2_4FF040()
{
    static const uint8_t bytes[5] = {0x6A, 0xFF, 0x68, 0xB8, 0xA3};
    using Fn = uint32_t(CC_STDCALL *)(void *, uint32_t);
    enum { kListHit, kListMiss, kBlockAbsent, kBlockPresent, kClasses };
    const uint32_t width = static_cast<uint32_t>(*reinterpret_cast<const int32_t *>(0x006829A8u));
    uint8_t *flags = *reinterpret_cast<uint8_t **>(0x00681CF0u);
    const uint32_t bMax = width / 16u >= 2u + 2u ? (width / 16u - 2u < 14u ? width / 16u - 2u : 14u) : 0u;
    if (flags == nullptr || bMax < 2u) {
        S4R_Log("aidiff: 0x004FF040 skipped: the map is too small for the flag region (width %u)", width);
        return 0;
    }
    const uint32_t side = 16u * (bMax + 2u);
    static uint8_t savedFlags[256 * 256];
    for (uint32_t yy = 0; yy < side; ++yy)
        memcpy(savedFlags + yy * 256u, flags + yy * width, side);
    static const uint8_t flagChoices[8] = {0x00, 0x10, 0x04, 0x08, 0x20, 0x00, 0x04, 0x10};
    const int32_t *offs = reinterpret_cast<const int32_t *>(0x005F7F68u);

    static uint8_t savedCells[18][18][42];
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            memcpy(savedCells[yy][xx], VisitCell(xx, yy), 42);
    int exits[kClasses] = {};
    int observedZero = 0;
    int observedList = 0;
    int observedOther = 0;
    int mismatches = 0;
    const int trials = 400;
    struct Run {
        VisitState s;
        SlotListSnap l;
        uint32_t ret;
    };
    static Run r[2];
    for (int t = 0; t < trials; ++t) {
        const int kind = t % kClasses;
        VisitPlan p;
        DrawVisitPlan(p, t);
        SlotListPlan lp;
        memset(&lp, 0, sizeof lp);
        const uint32_t bx = 1u + NextRandom() % bMax;
        const uint32_t by = 1u + NextRandom() % bMax;
        /* half the trials put the query on a block edge, so the neighbouring blocks hold cells next to it */
        const uint32_t ox = (NextRandom() % 2u) ? (NextRandom() % 2u ? 0u : 15u) : NextRandom() % 16u;
        const uint32_t oy = (NextRandom() % 2u) ? (NextRandom() % 2u ? 0u : 15u) : NextRandom() % 16u;
        const int32_t x = static_cast<int32_t>(16u * bx + ox);
        const int32_t y = static_cast<int32_t>(16u * by + oy);
        const int32_t cx = x >> 4;
        const int32_t cy = y >> 4;
        const uint32_t block = SlotBlock(x, y);
        const uint32_t packed = SlotPosId(x, y);

        for (uint32_t yy = 16u * (by - 1u); yy < 16u * (by + 2u); ++yy)
            for (uint32_t xx = 16u * (bx - 1u); xx < 16u * (bx + 2u); ++xx)
                flags[yy * width + xx] = flagChoices[NextRandom() % 8u];

        const int32_t *o = offs;
        lp.count = 0;
        if (kind == kListHit || kind == kListMiss) {
            /* list: an in-block non-neighbour, then (list-hit) the neighbour in the block, then another non-neighbour */
            const uint32_t pre = 1u + NextRandom() % 2u;
            for (uint32_t i = 0; i < pre; ++i) {
                int32_t tx = 0, ty = 0;
                if (SlotPickInBlock(bx, by, x, y, false, tx, ty))
                    lp.ids[lp.count++] = SlotPosId(tx, ty);
            }
            if (kind == kListHit) {
                const uint32_t start = NextRandom() % 6u;
                for (uint32_t k = 0; k < 6u; ++k) {
                    const uint32_t j = (start + k) % 6u;
                    const int32_t tx = x + o[2 * j];
                    const int32_t ty = y + o[2 * j + 1];
                    if (tx >= 0 && ty >= 0 && SlotBlock(tx, ty) == block) {
                        lp.ids[lp.count++] = SlotPosId(tx, ty);
                        break;
                    }
                }
                int32_t tx = 0, ty = 0;
                if (SlotPickInBlock(bx, by, x, y, false, tx, ty))
                    lp.ids[lp.count++] = SlotPosId(tx, ty);
            }
        } else {
            lp.count = NextRandom() % 3u;
            for (uint32_t i = 0; i < lp.count; ++i)
                lp.ids[i] = (NextRandom() % 256u) | ((NextRandom() % 256u) << 16);
        }

        /* the block vector: 2 to 4 entries; up to three distinct neighbour blocks of the query block come first, in
         * random order, and the rest are random blocks; the list kinds and block-present keep the own block in it */
        uint32_t order[6];
        for (uint32_t j = 0; j < 6u; ++j)
            order[j] = j;
        for (uint32_t j = 5u; j > 0u; --j) {
            const uint32_t k = NextRandom() % (j + 1u);
            const uint32_t tmp = order[j];
            order[j] = order[k];
            order[k] = tmp;
        }
        lp.blockN = 2u + NextRandom() % 3u;
        uint32_t filled = 0;
        for (uint32_t k = 0; k < 6u && filled < 3u && filled < lp.blockN; ++k) {
            const uint32_t j = order[k];
            const uint32_t nbk = SlotBlock(static_cast<int32_t>(16 * (cx + o[2 * j])), static_cast<int32_t>(16 * (cy + o[2 * j + 1])));
            if (nbk == block)
                continue;
            bool dup = false;
            for (uint32_t i = 0; i < filled; ++i)
                if (lp.blocks[i] == nbk)
                    dup = true;
            if (dup)
                continue;
            lp.blocks[filled++] = nbk;
        }
        for (; filled < lp.blockN; ++filled)
            lp.blocks[filled] = (NextRandom() % 16u) | ((NextRandom() % 16u) << 16);
        for (uint32_t i = 0; i < lp.blockN; ++i) {
            lp.counts[i] = NextRandom() % 9u;
            if (lp.blocks[i] == block)
                lp.blocks[i] = (lp.blocks[i] + 1u) & 0xFFFFu;
        }
        if (kind != kBlockAbsent)
            lp.blocks[NextRandom() % lp.blockN] = block;

        for (int run = 0; run < 2; ++run) {
            uint8_t self[0x4100];
            BuildSlotState(self, p, lp);
            if (run == 0) {
                r[0].ret = S4R_CAIDarkTribe_Slot2_4FF040(self, packed);
            } else {
                OriginalBytes swap(0x004FF040u, bytes);
                r[1].ret = reinterpret_cast<Fn>(0x004FF040u)(self, packed);
            }
            CollectVisitState(self, r[run].s);
            SnapshotSlotList(self, r[run].l);
            FreeVisitVectors(self);
        }

        const bool stateDiffers = memcmp(&r[0].s, &r[1].s, sizeof(VisitState)) != 0;
        const bool listDiffers = r[0].l.count != r[1].l.count || r[0].l.n != r[1].l.n ||
                                 memcmp(r[0].l.ids, r[1].l.ids, sizeof(r[0].l.ids)) != 0;
        const bool retBad = r[0].ret != r[1].ret;
        if (r[0].ret == 0) {
            ++observedZero;
        } else {
            bool isListId = false;
            for (uint32_t i = 0; i < lp.count; ++i)
                if (lp.ids[i] == r[0].ret)
                    isListId = true;
            if (isListId)
                ++observedList;
            else
                ++observedOther;
        }
        ++exits[kind];
        if (stateDiffers || listDiffers || retBad) {
            if (mismatches == 0)
                S4R_Log("aidiff: 0x004FF040 first mismatch at trial %d kind %d x %d y %d: state %d list %d ret %d",
                        t, kind, x, y, stateDiffers ? 1 : 0, listDiffers ? 1 : 0, retBad ? 1 : 0);
            ++mismatches;
        }
    }
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            memcpy(VisitCell(xx, yy), savedCells[yy][xx], 42);
    for (uint32_t yy = 0; yy < side; ++yy)
        memcpy(flags + yy * width, savedFlags + yy * 256u, side);
    S4R_Log("aidiff: 0x004FF040 %d trials, %d mismatches; constructed classes: list-hit %d, list-miss %d, block-absent %d, block-present %d; observed: zero %d, list ids %d, other nonzero %d",
            trials, mismatches, exits[kListHit], exits[kListMiss], exits[kBlockAbsent], exits[kBlockPresent],
            observedZero, observedList, observedOther);
    return mismatches;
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
