/** @file AIDiffPath.cpp
 * @brief the AI differential self-test of the derived task force's path scan (0x515C60): a fake object whose slot 11 counts its
 *   calls, the goal taken from a live object of the object list, and the start placed near that goal or on it
 */
#ifdef S4R_TESTS

#include "msvc6.h"
#include "util/Log.hpp"
#include "ai/AIDiffGroups.hpp"
#include "ai/AIDiffShared.hpp"
#include "ai/OriginalBytes.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/simulation/CObjectList.hpp"
#include <string.h>

namespace game::ai {

namespace {

/* the fake slot 11: the calls and their arguments, in order (the first two are kept) */
int g_slot11Calls = 0;
int32_t g_slot11Args[2] = {0, 0};

void CC_THISCALL FakeSlot11(void *self, int32_t arg)
{
    (void)self;
    if (g_slot11Calls < 2)
        g_slot11Args[g_slot11Calls] = arg;
    ++g_slot11Calls;
}

/* the live objects the trials may use as a goal (ids with an object in the list) */
int CollectLiveIds(uint16_t *ids, int max)
{
    int n = 0;
    simulation::CObjectList &list = simulation::CObjectList::Instance();
    for (unsigned id = 1; id < simulation::CObjectList::CAPACITY && n < max; ++id) {
        if (list[id] != nullptr)
            ids[n++] = static_cast<uint16_t>(id);
    }
    return n;
}

} /* namespace */

/* 0x515C60: the rebuilt scan and the original run on the same fake object and must agree on the result, on the calls made to
 * slot 11 (their count and arguments) and on the object's bytes. Trials: a missing member, a start on the goal, and a start up
 * to 12 cells away from the goal in both axes. Returns the mismatch count. */
int AIDiffPath515C60()
{
    using Fn = bool(CC_THISCALL *)(void *);
    static const uint8_t bytes[5] = {0x83, 0xEC, 0x68, 0x53, 0x55};
    uint16_t ids[64];
    const int liveCount = CollectLiveIds(ids, 64);
    if (liveCount == 0) {
        S4R_Log("aidiff: 0x515C60 skipped: no live object in the object list");
        return 0;
    }
    const int32_t stride = *reinterpret_cast<const int32_t *>(0x007D8948);
    void *fakeVtable[12] = {};
    fakeVtable[11] = reinterpret_cast<void *>(FakeSlot11);

    const int kTrials = 400;
    int mismatches = 0;
    int nullMember = 0, onGoal = 0, resultTrue = 0, resultFalse = 0, pathFound = 0, pathCounted = 0, origFound = 0, agree = 0;
    for (int t = 0; t < kTrials; ++t) {
        uint8_t self0[0x80];
        for (size_t i = 0; i < sizeof self0; ++i)
            self0[i] = static_cast<uint8_t>(NextRandom());
        const uint16_t id = ids[NextRandom() % static_cast<uint32_t>(liveCount)];
        const uint32_t goal = ObjectPackedPosition(id);
        const bool wantNull = (t % 8) == 0;
        const bool wantOnGoal = !wantNull && (t % 8) == 1;
        int32_t gx = static_cast<int32_t>(goal & 0xFFFFu);
        int32_t gy = static_cast<int32_t>(goal) >> 16;
        int32_t sx = gx, sy = gy;
        if (!wantOnGoal) {
            sx = gx + static_cast<int32_t>(NextRandom() % 25u) - 12;
            sy = gy + static_cast<int32_t>(NextRandom() % 25u) - 12;
            if (sx < 0) sx = 0;
            if (sy < 0) sy = 0;
            if (sx >= stride) sx = stride - 1;
            if (sy >= stride) sy = stride - 1;
        }
        const uint32_t start = (static_cast<uint32_t>(sy) << 16) | (static_cast<uint32_t>(sx) & 0xFFFFu);
        uint8_t member[0x10];
        memset(member, 0, sizeof member);
        memcpy(member, &id, sizeof id);

        /* the object: the fake vtable, the member, the flags (any of the 16 mask nibbles), the start */
        *reinterpret_cast<void ***>(self0) = fakeVtable;
        *reinterpret_cast<uint8_t **>(self0 + 0x10) = wantNull ? nullptr : member;
        const uint32_t flags0 = NextRandom() & 0xFu;
        *reinterpret_cast<uint32_t *>(self0 + 0x38) = flags0;
        uint8_t probe[0x58];
        if (!wantNull) {
            const int fr = S4R_AStarTiling_FindPath(start, goal, probe, flags0 | 0xA0u);
            int fo = 0;
            {
                static const uint8_t findBytes[5] = {0xB8, 0x50, 0x10, 0x08, 0x00};
                using FindFn = int(CC_CDECL *)(unsigned, unsigned, uint8_t *, unsigned);
                OriginalBytes swap(0x00518730u, findBytes);
                fo = reinterpret_cast<FindFn>(0x00518730u)(start, goal, probe, flags0 | 0xA0u);
            }
            if (fr != 0) ++pathFound;
            if (fo != 0) ++origFound;
            if ((fr != 0) == (fo != 0)) ++agree;
            if (fr != 0 && *reinterpret_cast<const int32_t *>(probe + 0xC) > 0)
                ++pathCounted;
        }
        *reinterpret_cast<uint32_t *>(self0 + 0x3C) = start;

        uint8_t selfCopy[0x80];
        memcpy(selfCopy, self0, sizeof self0);

        g_slot11Calls = 0;
        g_slot11Args[0] = g_slot11Args[1] = 0;
        const bool r = S4R_CAITaskForceDerived_ScanPath_515C60(reinterpret_cast<taskforce::CAITaskForceEx *>(self0));
        const int callsR = g_slot11Calls;
        const int32_t argsR[2] = {g_slot11Args[0], g_slot11Args[1]};

        g_slot11Calls = 0;
        g_slot11Args[0] = g_slot11Args[1] = 0;
        bool o = false;
        {
            OriginalBytes swap(0x00515C60u, bytes);
            o = reinterpret_cast<Fn>(0x00515C60u)(selfCopy);
        }
        const int callsO = g_slot11Calls;
        const int32_t argsO[2] = {g_slot11Args[0], g_slot11Args[1]};

        bool bad = (r != o) || (callsR != callsO) || (memcmp(self0, selfCopy, sizeof self0) != 0);
        for (int k = 0; k < callsR && k < 2; ++k)
            if (argsR[k] != argsO[k])
                bad = true;
        if (bad) {
            ++mismatches;
            if (mismatches == 1)
                S4R_Log("aidiff: 0x515C60 first mismatch: rebuilt %d (%d calls) original %d (%d calls)", (int)r, callsR, (int)o, callsO);
        }
        if (wantNull) ++nullMember;
        if (wantOnGoal) ++onGoal;
        if (r) ++resultTrue; else ++resultFalse;
    }
    S4R_Log("aidiff: 0x515C60 %d trials (%d null member, %d start on goal, %d true, %d false, %d live objects), %d mismatches",
            kTrials, nullMember, onGoal, resultTrue, resultFalse, liveCount, mismatches);
    S4R_Log("aidiff: 0x515C60 probe: FindPath rebuilt found %d, original found %d, agree %d of %d member trials, %d with a positive count", pathFound, origFound, agree, kTrials - nullMember, pathCounted);
    return mismatches;
}

} /* namespace game::ai */

#endif
