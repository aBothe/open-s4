/** @file AIDiffSlot.cpp
 * @brief the AI differential self-tests of CAIDarkTribe slots 6 (0x4FEF10) and 2 (0x4FF040)
 */
#ifdef S4R_TESTS

#include "msvc6.h"
#include "msvc6_heap.h"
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

namespace {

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
        if (static_cast<uint32_t>(r[0].l.count) < lp.count)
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

} /* namespace */

int AIDiffSlotTests()
{
    int failures = TestSlot6_4FEF10();
    failures += TestSlot2_4FF040();
    return failures;
}

} /* namespace game::ai */

#endif
