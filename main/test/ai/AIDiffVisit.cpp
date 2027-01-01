/** @file AIDiffVisit.cpp
 * @brief the AI differential self-tests of the visit 0x4FFC90, the neighbour test 0x5012D0 and 0x4FFA10 (with the fake CTiling)
 */
#ifdef S4R_TESTS

#include "msvc6.h"
#include "util/Log.hpp"
#include "ai/AIDiffGroups.hpp"
#include "ai/AIDiffShared.hpp"
#include "ai/OriginalBytes.hpp"
#include "ai/VisitPlan.hpp"
#include "ai/VisitState.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/map/Landscape.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/darktribe/CAIDarkTribe.hpp"
#include "util/CRandom.hpp"
#include <string.h>

namespace game::ai {

/* 0x4FFC90 (stdcall, ret 8): the visit of one cell by packed position (x low word, y high word). Ten scenarios cycle through the
 * 200 trials: 0 position outside the area; 1 unflagged cell, no marked neighbour; 2 unflagged cell, marked neighbour (flag test
 * on the cell itself); 3 flagged cell with a word; 4 unflagged, marked neighbour above; 5 unflagged, marked neighbour below;
 * 6 unflagged, no cell word (the append 0x500180 sets the word to the new record, and the visit goes on to the neighbour branch); 7 unflagged, record value nonzero; 8 unflagged, no marks, table entry zero;
 * 9 unflagged, no marks, table entry nonzero. Both runs build identical state (the same plan), the rebuilt call runs first and the
 * original second, and every observable part of the state is compared: the head bytes, the +0x28 and +0x2084 tables, the records
 * (6 bytes each), and the id, second, search and cell vectors. The effect of each call is counted per kind. */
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

/* 0x4FFA10 self-test. The tiling object at 0x5F916C is replaced by a fake whose slot 8 answers from a hash of the neighbour
 * position and a per-trial mask, so both predicate outcomes occur. Both runs see the same answers, and the fake records the call
 * count, the answers and a checksum of the arguments. The returned record is compared on the success exit only, because the
 * original leaves edx:eax undefined on the other exits. */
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

int AIDiffVisitTests()
{
    int failures = TestHasMarkedNeighbour5012D0();
    failures += TestVisit4FFC90();
    failures += TestVisit4FFA10();
    return failures;
}

} /* namespace game::ai */

#endif
