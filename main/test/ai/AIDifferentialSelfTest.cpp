/**
 * @file AIDifferentialSelfTest.cpp
 * @brief differential self-test of the rebuilt cell searches 0x509370 and 0x51DA40 against the original code
 * @details
 *   run only in the test build (`build.cmd test`) when `S4REBUILD_SELFTEST=aidiff` is set; logs "aidiff: ..." lines to Exe\S4Rebuild.log
 */
#ifdef S4R_TESTS

#include "msvc6.h"
#include "util/Log.hpp"
#include "ai/AIDifferentialSelfTest.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/map/Landscape.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/darktribe/CAIDarkTribe.hpp"
#include "util/CRandom.hpp"
#include <string.h>
#include "ai/AIDiffGroups.hpp"
#include "ai/AIDiffShared.hpp"
#include "ai/OriginalBytes.hpp"

namespace game::ai {

namespace {

/* the expected (original) first five bytes of each function, as kHooks has them */
const uint8_t kBytes509370[5] = {0x51, 0x8B, 0x44, 0x24, 0x08};
const uint8_t kBytes51DA40[5] = {0x81, 0xEC, 0xF4, 0x00, 0x00};

using Fn509370 = int32_t(CC_CDECL *)(int32_t *, int32_t *);
using Fn51DA40 = int32_t(CC_CDECL *)(int32_t *, int32_t, int32_t, int32_t, uint32_t);

} /* namespace */

int AIDifferentialSelfTest()
{
    const int32_t width = game::map::Landscape::Get().Size();
    int failures = 0;
    failures += AIDiffCellPicks();
    failures += AIDiffVisitTests();
    failures += AIDiffSlotTests();
    failures += AIDiffWrappersAndDerived(width);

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
    failures += AIDiffDistance5080A0();
    failures += AIDiffPath515C60();
    failures += AIDiffRandomTable4B7280();
    failures += AIDiffCellSearch51CAE0();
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

