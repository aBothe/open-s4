/**
 * @file AStarTilingFindPath.cpp
 * @brief AStarTiling::FindPath (0x518730, cdecl, four arguments, namespace game::astar)
 * @details
 *   Literal translation of the path search. The stack frame (0x81050 bytes) is g_frame; the open list is util::MinHeap at frame 0x4105C (count at +0, items from 0x41060). Hooked; the seed trace is identical with the hook on and skipped (romans1). The callbacks are called through the function pointers the mode code stores, as in the original.
 */

/*
 * game/astar/AStarTilingFindPath.cpp - AStarTiling::FindPath (0x518730), a literal translation.
 *
 * The original keeps its state in a 0x81050-byte stack frame; here the frame is g_frame and every stack access is an
 * access at the same offset (FR32 and friends). The registers are locals with the original's names, and each block
 * carries the original's address. The heap of the frame is operated on by the game's heap code (util::MinHeap SiftUp and
 * SiftDown through the frame, the same instructions as 0x51A010 and 0x51A060). The callbacks are the function pointers
 * the mode code stores at 0x81FE08, 0x81FE18 and 0x81FE24; they are read at each call, as the original does.
 *
 * Frame offsets: 0x4105C is the heap object (its count at +0 is also the candidate list count; the items follow at +4 + 8i:
 * key 0x41060 + 8i, value 0x41064 + 8i), 0x5C the visited bits (0x1000 bytes), 0x105C the candidate records (8 bytes each:
 * the cost dword, the parent word at +4, the closed byte at +6, the cost byte at +7), 0x50 the popped tile, A1..A4 the
 * arguments. The original's push instructions shift its esp-relative operands by 4; the offsets here are the frame's own.
 */
#include "game/astar/PathSearchState.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "util/Traces.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "util/MinHeap.hpp"
#include "game/map/HexDistance.hpp"

namespace game::astar {

namespace {

uint8_t g_frame[0x81080];

#define FR8(off)  (*reinterpret_cast<uint8_t *>(g_frame + (off)))
#define FR16(off) (*reinterpret_cast<uint16_t *>(g_frame + (off)))
#define FR32(off) (*reinterpret_cast<uint32_t *>(g_frame + (off)))

#define A1 0x81064u
#define A3 0x8106Cu
#define A2 0x81068u
#define A4 0x81070u

#define G8(a)  (*reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(a)))
#define G16(a) (*reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(a)))
#define G32(a) (*reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(a)))

typedef uint32_t(CC_FASTCALL *CostFn)(uint32_t ecx, uint32_t edx);

inline int MapWidth() { return game::map::Landscape::Get().Size(); }
inline uint32_t TilePos(uint32_t tile) { return static_cast<uint32_t>(static_cast<int>(::game::map::TileRecord::At(tile).Position())); }

/* The heap object is at frame 0x4105C (its count at +0 is the list count, the items at +4 + 8i: key 0x41060 + 8i, value
   0x41064 + 8i). The original's push instructions shift the esp-relative operands by 4, so the sift calls see this base. */
inline void FrameSiftUp(uint32_t index)
{
    reinterpret_cast<util::MinHeap *>(g_frame + 0x4105C)->SiftUp(static_cast<int>(index));
}
inline void FrameSiftDown(uint32_t index)
{
    reinterpret_cast<util::MinHeap *>(g_frame + 0x4105C)->SiftDown(static_cast<int>(index));
}

inline void Log(const char *message)
{
    S4R_Trace(message);
}

}

/* 0x518730 (cdecl, four arguments: the start position, the second argument (unused), the result buffer, the goal and
   the mode flags; ret 0). Returns nonzero when a path is found. */
/* the mode block of AStarTiling::FindPath (0x518845 to 0x518A44), moved out verbatim: it sets and reads the registers
   eax, ecx, edx, edi and ebp, which are passed in and returned, so the code after the call sees the same values as before.
   The block's gotos stay inside it: the cases jump to the labels of the common tails. */
/* the step costs of the eight directions of the modes 3 and 4 (0x5F7C70 and 0x5F7C90 of the original), read through
   AStarTiling::ModeSlotPointer() */
static const uint32_t kCoastStepCosts[8] = {738197504, 671088640, 469762048, 1006632960, 1006632960, 1006632960, 1006632960, 1006632960};
static const uint32_t kSkipFlaggedStepCosts[8] = {738197504, 671088640, 469762048, 402653184, 738197504, 738197504, 1006632960, 1006632960};

/* the callbacks are stored as the rebuilt functions' own addresses (not the original ones), so no call of the
   path finder goes through the original entry, and the hooks of the distance functions are not needed for it */
template <typename Fn>
inline uint32_t CostFnAddress(Fn fn)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(fn));
}

struct TileModeRegs {
    uint32_t eax, ecx, edx, edi, ebp;
};

static TileModeRegs SelectTileMode(uint32_t eax, uint32_t ecx, uint32_t edx, uint32_t edi, uint32_t ebp)
{
    /* 0x518845: the heuristic and the mode */
    eax = FR32(A4);
    ecx = CostFnAddress(S4R_AStarTiling_DistanceFast);
    if ((eax & 0x20) != 0) {
        edx = eax & 0xF;
        ecx = CostFnAddress(S4R_AStarTiling_DistanceScaled);
        ::game::astar::PathSearchState::Instance().cellTableBase = static_cast<uint32_t>(::game::CPlayerManager::Team(static_cast<int>(edx)));
    }
    AStarTiling::ModeDistanceFn() = ecx;
    ecx = static_cast<uint32_t>(static_cast<int32_t>(eax) >> 8) & 7;

    if (ecx <= 6) {
        switch (ecx) {
        case 0:   /* 0x518883 */
            edx = 0;
            if ((eax & 0x10) != 0) {
                ecx = eax & 0xF;
                edx = 0x10u << (ecx & 31);
                edx ^= 0x1FF0;
            }
            edx |= 0x2C000000;
            AStarTiling::ModeSlot() = edx;
            goto l_common_518A04;
        case 1:   /* 0x5188AC */
            edx = 0;
            if ((eax & 0x10) != 0) {
                ecx = eax & 0xF;
                edx = 0x10u << (ecx & 31);
                edx ^= 0x1FF0;
            }
            edx |= 0x1C000000;
            AStarTiling::ModeSlot() = edx;
            goto l_common_518A04;
        case 2:   /* 0x5188D5 */
            edx = 0;
            if ((eax & 0x10) != 0) {
                ecx = eax & 0xF;
                edx = 0x10u << (ecx & 31);
                edx ^= 0x1FF0;
            }
            edx |= 0x34000000;
            AStarTiling::ModeSlot() = edx;
            goto l_common_518A04;
        case 3:   /* 0x5188FE */
            edi = CostFnAddress(S4R_AStarTiling_PathCoastConstruct);
            AStarTiling::ModeCostFn() = CostFnAddress(S4R_AStarTiling_KindCost);
            AStarTiling::ModePathFn() = edi;
            ebp = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(kCoastStepCosts));
            goto l_common_518A1E;
        case 4:   /* 0x51891D */
            edi = CostFnAddress(S4R_AStarTiling_PathSkipFlagged);
            AStarTiling::ModeCostFn() = CostFnAddress(S4R_AStarTiling_DirectionCost);
            AStarTiling::ModePathFn() = edi;
            ebp = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(kSkipFlaggedStepCosts));
            goto l_common_518A1E;
        case 5:   /* 0x51893C */
            ecx = eax & 0xF;
            edi = CostFnAddress(S4R_AStarTiling_PathGoalOnly);
            ebp = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&AStarTiling::ModeSlot()));
            ::game::astar::PathSearchState::Instance().distanceMode = ecx;
            AStarTiling::ModeSlot() = 0x2C000000;
            ecx = game::ai::AIMaskTables::SearchMasks()[ecx];
            AStarTiling::ModeCostFn() = CostFnAddress(S4R_AStarTiling_ZeroCost);
            AStarTiling::ModePathFn() = edi;
            AStarTiling::ModeSlotPointer() = ebp;
            AStarTiling::ModeDistanceFn() = CostFnAddress(S4R_AStarTiling_DistanceMode);
            AStarTiling::LevelMask() = ecx;
            goto l_after_mode_518A24;
        case 6:   /* 0x51898D */
            ecx = eax & 0xF;
            edi = CostFnAddress(S4R_AStarTiling_PathGoalOnly);
            ebp = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&AStarTiling::ModeSlot()));
            ecx <<= 2;
            AStarTiling::ModeSlot() = 0x2C000000;
            AStarTiling::ModeCostFn() = CostFnAddress(S4R_AStarTiling_ZeroCost);
            edx = game::ai::AIMaskTables::PlayerMasks()[ecx >> 2];
            ecx = game::ai::AIMaskTables::SearchMasks()[ecx >> 2];
            AStarTiling::ModePathFn() = edi;
            AStarTiling::ModeSlotPointer() = ebp;
            AStarTiling::ModeDistanceFn() = CostFnAddress(S4R_AStarTiling_DistanceQuarter);
            ::game::astar::PathSearchState::Instance().searchPlayerMask = edx;
            AStarTiling::LevelMask() = ecx;
            goto l_after_mode_518A24;
        }
    }
    /* 0x5189E3: the default mode */
    edx = eax & 0xF;
    ecx = game::ai::AIMaskTables::PlayerMasks()[edx];
    ecx <<= 5;
    ecx ^= 0x1FF0;
    ecx |= 0x2C000000;
    AStarTiling::ModeSlot() = ecx;

l_common_518A04:
    edi = CostFnAddress(S4R_AStarTiling_PathDefaultConstruct);
    AStarTiling::ModeCostFn() = CostFnAddress(S4R_AStarTiling_ZeroCost);
    AStarTiling::ModePathFn() = edi;
    ebp = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&AStarTiling::ModeSlot()));
l_common_518A1E:
    AStarTiling::ModeSlotPointer() = ebp;
l_after_mode_518A24:
    /* 0x518A24: the tile-type callback for the end-of-search check */
    edx = (edi == CostFnAddress(S4R_AStarTiling_PathDefaultConstruct)) ? 1u : 0u;
    ecx = eax;
    ecx = (ecx >> 7) & 1;
    if ((ecx & edx) != 0)
        AStarTiling::ModePathFn() = CostFnAddress(S4R_AStarTiling_PathBudgetConstruct);

    return TileModeRegs{eax, ecx, edx, edi, ebp};
}

int AStarTiling::FindPath(game::map::MapPosition start, game::map::MapPosition goal, uint8_t *result, unsigned flags)
{
    /* the arguments in the frame: A1 = start, A2 = goal, A3 = result buffer, A4 = flags (the original reads the goal from
       the second argument and the flags from the fourth: see the listing at 0x518760 and 0x518790) */
    FR32(A1) = start;
    FR32(A2) = goal;
    FR32(A3) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(result));
    FR32(A4) = flags;

    uint32_t eax, ebx, ecx, edx, esi, edi, ebp;
    uint32_t i, ptr, cnt, bitWord, bitAddr, cost, heur, dist;
    uint32_t visitedBit;
    uint8_t cl;

    ebx = FR32(A3);
    eax = FR32(A4);

    /* 0x518730: the result buffer starts empty */
    G32(ebx + 8) = 0;
    G32(ebx + 0xC) = 0;
    G8(ebx + 0x54) = 0;

    ecx = eax & 0x700;
    edx = (ecx == 0x200) ? 1u : 0u;
    G32(ebx) = 0xFFFFFFFFu;
    G32(ebx + 0x10) = 0xF;
    ecx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::map::CTiling::TileIdGrid(edx)));
    esi = FR32(A1);
    ebp = FR32(A2);                /* the goal (x in the low word, y in the high word) */

    ::game::astar::PathSearchState::Instance().startPosition = esi;
    AStarTiling::GoalPosition() = ebp;
    edx = static_cast<uint32_t>(static_cast<int32_t>(esi) >> 16);
    edx = static_cast<uint32_t>(static_cast<int32_t>(edx) * MapWidth());
    esi &= 0xFFFF;
    edx += esi;
    esi = G16(ecx + edx * 2);      /* the start tile word */
    edi = ebp;
    edx = static_cast<uint32_t>(static_cast<int32_t>(ebp) >> 16);
    FR32(0x20) = edx;              /* the goal's y */
    edx = static_cast<uint32_t>(static_cast<int32_t>(edx) * MapWidth());
    edi &= 0xFFFF;                 /* the goal's x */
    AStarTiling::StartTile() = esi;
    FR32(0x18) = edi;
    edx += edi;
    edi = G16(ecx + edx * 2);      /* the goal tile word */
    if (esi == 0) {
        Log("AStarTiling::FindPath() failed: Invalid start or end tile.");
        return 0;
    }
    AStarTiling::GoalTile() = edi;

    /* 0x5187EA: no goal tile when bit 6 of the flags is clear */
    ecx = eax;
    edx = 0;
    ecx = ~ecx;
    ecx >>= 6;
    ecx &= 1;
    edx = (edi == 0) ? 1u : 0u;
    if ((edx & ecx) != 0) {
        Log("AStarTiling::FindPath() failed: Invalid start or end tile.");
        return 0;
    }

    /* 0x518803: the start is the goal: one entry of the result */
    if (esi == edi) {
        eax = G32(ebx + 0xC);
        cl = eax < 0x10 ? 1 : 0;
        G8(ebx + 0x54) = cl;
        ecx = G32(ebx + 8);
        ecx++;
        edx = (eax < 0x10) ? 1u : 0u;
        edx += eax;
        eax = G32(ebx + 0x10);
        eax++;
        G32(ebx + 8) = ecx;
        G32(ebx + 0xC) = edx;
        eax &= 0xF;
        G32(ebx + 0x10) = eax;
        G32(ebx + 0x14 + eax * 4) = ebp;
        return 1;
    }

    /* 0x518845 to 0x518A44: the mode, in SelectTileMode above */
    {
        TileModeRegs m = SelectTileMode(eax, ecx, edx, edi, ebp);
        eax = m.eax;
        ecx = m.ecx;
        edx = m.edx;
        edi = m.edi;
        ebp = m.ebp;
    }

    /* 0x518A45: the start tile must pass the mode's mask */
    edx = esi * 5;
    ecx = ::game::map::TileRecord::At(esi).Flags();
    edx = G32(ebp);
    if ((edx & ecx) != 0) {
        Log("AStarTiling::FindPath() failed: Start tile failed type check!");
        return 0;
    }

    /* 0x518A60: the visited bits, the list and the heap start */
    eax = FR32(A4);
    cl = static_cast<uint8_t>(eax & 0x40);
    ebp = 0;
    eax = (cl != 0) ? 0xFFFFFFFFu : 0u;
    eax &= 0x50;
    FR32(0x10) = eax;
    memset(g_frame + 0x5C, 0, 0x1000);
    FR32(0x4105C) = 0;
    FR32(0x41060) = 0;
    edx = esi >> 5;
    ecx = esi & 0x1F;
    bitAddr = 0x5C + edx * 4;
    FR32(0x105C + esi * 8) = 0;
    FR16(0x1060 + esi * 8) = 0;
    FR8(0x1062 + esi * 8) = 0;
    FR8(0x1063 + esi * 8) = 0;
    FR32(0x24) = 0;
    edx = 1u << (ecx & 31);
    ecx = FR32(bitAddr);
    ecx |= edx;
    FR32(bitAddr) = ecx;
    edx = FR32(0x20);

    /* the start entry: the distance of the start tile's position to the goal, pushed on the heap */
    eax = AStarTiling::StartTile();
    eax = TilePos(eax);
    ecx = eax;
    eax &= 0xFFFF;
    ecx = static_cast<uint32_t>(static_cast<int32_t>(ecx) >> 16);
    edx -= ecx;
    ecx = FR32(0x18);
    ecx -= eax;
    dist = static_cast<uint32_t>(game::map::HexDistance(static_cast<int>(ecx), static_cast<int>(edx)));
    edx = FR32(0x4105C);
    ecx = AStarTiling::StartTile();
    eax = dist << 16;
    edx++;
    FR32(0x4105C) = edx;
    FR32(0x41060 + edx * 8) = eax;
    edx = FR32(0x4105C);
    FR32(0x41064 + edx * 8) = ecx;
    eax = FR32(0x4105C);
    FrameSiftUp(eax);

    eax = FR32(0x4105C);
    if (eax == 0)
        goto l_end_518E08;

    /* the expansion: 0x518B49 pops the best item and visits its neighbours */
l_pop_518B49:
    ecx = FR32(0x41060 + eax * 8);
    esi = FR32(0x41068);
    edi = FR32(0x4106C);
    FR32(0x41068) = ecx;
    edx = FR32(0x41064 + eax * 8);
    eax--;
    FR32(0x50) = edi;              /* the popped tile: the parent word of the candidates */
    FR32(0x4106C) = edx;           /* after the push of 0x518B6D the operands are 4 lower: 0x41070 is frame 0x4106C */
    FR32(0x4105C) = eax;           /* the heap count (the same word as the list count) */
    FrameSiftDown(1);
    ecx = AStarTiling::ModeSlotPointer();
    eax = 0;
    FR8(0x1062 + edi * 8) = 1;       /* closed */
    eax = FR8(0x1063 + edi * 8);
    FR32(0x40) = eax;
    esi &= 0xFFFF;
    edx = G32(ecx + eax * 4);
    eax = edi * 5;
    FR32(0x30) = esi;
    FR32(0x38) = edx;
    eax = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(::game::map::TileRecord::At(edi).Words())); /* the neighbour list of the tile */
    FR32(0x14) = 0;
    FR32(0x34) = eax;
    if (G8(eax) == 0)
        goto l_cont_518DF9;
    ptr = eax + 4;
    FR32(0x1C) = ptr;
    i = 0;
    ebp = FR32(0x24);

l_inner_518BDF:
    /* 0x518BDF: one neighbour of the popped tile */
    ecx = FR32(0x38);
    esi = G16(FR32(0x1C));
    eax = esi * 20;
    FR32(0x28) = eax;
    if ((::game::map::TileRecord::At(esi).Flags() & ecx) != 0)
        goto l_next_518DD1;

    edx = esi;
    ecx = edi;
    heur = reinterpret_cast<CostFn>(static_cast<uintptr_t>(AStarTiling::ModeDistanceFn()))(ecx, edx);
    ecx = FR32(0x30);
    ebp = heur + ecx;
    eax = AStarTiling::GoalTile();
    if (esi == eax)
        goto l_goal_518EB0;
    ecx = FR32(0x40);
    edx = esi;
    cost = reinterpret_cast<CostFn>(static_cast<uintptr_t>(AStarTiling::ModeCostFn()))(ecx, edx);
    FR32(0x2C) = cost;
    if (cost == 7)
        goto l_next_518DD1;

    ecx = esi & 0x1F;
    eax = 1;
    edx = esi >> 5;
    eax <<= (ecx & 31);
    bitAddr = 0x5C + edx * 4;
    bitWord = FR32(bitAddr);
    ebx = bitWord;
    FR32(0x48) = bitWord;
    FR32(0x44) = eax;
    visitedBit = eax;
    if ((visitedBit & bitWord) != 0) {
        /* visited: the entry stays unless this path is cheaper and the tile is open */
        if (static_cast<int32_t>(ebp) >= static_cast<int32_t>(FR32(0x105C + esi * 8)))
            goto l_skip_518DCA;
        if (FR8(0x1062 + esi * 8) == 0) {
            /* the open entry of the tile is taken out of the list */
            edx = FR32(0x4105C);
            eax = edx;
            if (static_cast<int32_t>(edx) >= 1) {
                ecx = 0x41064 + edx * 8;
                for (;;) {
                    if (FR32(ecx) == esi)
                        break;
                    eax--;
                    ecx -= 8;
                    if (static_cast<int32_t>(eax) < 1)
                        break;
                }
            }
            if (static_cast<int32_t>(eax) > 0) {
                /* 0x518C9D: the last item moves to the found index and sifts down */
                ecx = 0x41060 + edx * 8;
                edx = FR32(ecx);
                FR32(0x41060 + eax * 8) = edx;
                ecx = FR32(ecx + 4);
                FR32(0x41064 + eax * 8) = ecx;
                edx = FR32(0x4105C);
                edx--;
                FR32(0x4105C) = edx;
                FrameSiftDown(eax);
            }
        }
    }

    /* 0x518CD3: the candidate's distance, the best so far, and the insertion */
    edx = FR32(0x28);
    eax = TilePos(esi);
    edx = FR32(0x20);
    ecx = eax;
    eax &= 0xFFFF;
    ecx = static_cast<uint32_t>(static_cast<int32_t>(ecx) >> 16);
    edx -= ecx;
    ecx = FR32(0x18);
    ecx -= eax;
    eax = static_cast<uint32_t>(game::map::HexDistance(static_cast<int>(ecx), static_cast<int>(edx)));
    if (static_cast<int32_t>(eax) < static_cast<int32_t>(FR32(0x10))) {
        FR32(0x24) = esi;
        FR32(0x10) = eax;
    }
    ecx = FR32(0x4105C);
    eax += ebp;
    eax <<= 16;
    eax |= ebp;
    ecx++;
    FR32(0x4105C) = ecx;
    FR32(0x41060 + ecx * 8) = eax;
    edx = FR32(0x4105C);
    FR32(0x41064 + edx * 8) = esi;
    eax = FR32(0x4105C);
    edx = FR32(0x41064 + eax * 8);   /* the new item's value */
    ecx = FR32(0x41060 + eax * 8);   /* the new item's key */
    {
        uint32_t newValue = edx;
        uint32_t newKey = ecx;
        uint32_t cur = eax;
        uint32_t half = cur >> 1;
        if (FR32(0x41060 + half * 8) > newKey) {
            do {
                uint32_t pk = FR32(0x41060 + half * 8);
                uint32_t pv = FR32(0x41064 + half * 8);
                FR32(0x41060 + cur * 8) = pk;
                FR32(0x41064 + cur * 8) = pv;
                cur = half;
                half >>= 1;
            } while (FR32(0x41060 + half * 8) > newKey);
        }
        FR32(0x41060 + cur * 8) = newKey;
        FR32(0x41064 + cur * 8) = newValue;
    }
    ebx = FR32(0x48);
    FR32(bitAddr) = ebx | FR32(0x44);
    edx = FR8(0x2C);
    /* the candidate's record: the cost, the parent (the word at frame 0x50, written by the pop), the closed byte, the cost byte */
    FR32(0x105C + esi * 8) = ebp;
    FR16(0x1060 + esi * 8) = FR16(0x50);
    FR8(0x1062 + esi * 8) = 0;
    FR8(0x1063 + esi * 8) = static_cast<uint8_t>(edx);

l_skip_518DCA:
    ebx = FR32(A3);

l_next_518DD1:
    edx = FR32(0x34);
    cnt = G8(edx);
    i++;
    ptr += 2;
    FR32(0x1C) = ptr;
    if (static_cast<int32_t>(i) < static_cast<int32_t>(cnt))
        goto l_inner_518BDF;
    ebp = FR32(0x24);

l_cont_518DF9:
    eax = FR32(0x4105C);
    if (eax != 0)
        goto l_pop_518B49;

    /* 0x518E08: the end of the expansion: the best tile to the goal is the path's end */
l_end_518E08:
    ecx = AStarTiling::StartTile();
    eax = (ebp != ecx) ? 1u : 0u;
    esi = 0;
    ecx = (ebp != esi) ? 1u : 0u;
    if ((ecx & eax) == 0) {
        Log("AStarTiling::FindPath() failed: No path found!");
        return 0;
    }
    edx = ebp * 5;
    ecx = 1;
    eax = TilePos(ebp);
    ebx = FR32(A3);
    G32(ebx + 8) = ecx;
    G32(ebx + 0xC) = ecx;
    G32(ebx + 0x10) = esi;
    G32(ebx) = eax;
    G32(ebx + 0x14) = eax;
    G32(ebx + 4) = esi;
    G8(ebx + 0x54) = static_cast<uint8_t>(ecx);
    eax = AStarTiling::StartTile();
    ecx = ebp;
    if (ebp == eax)
        return -1;

    /* 0x518E55: the parents from the best tile back to the start, each as a ring entry */
    do {
        esi = G32(ebx + 0xC);
        ebp = G32(ebx + 8);
        eax = ecx * 5;
        edi = TilePos(ecx);
        cl = esi < 0x10 ? 1 : 0;
        ebp++;
        G32(ebx + 0xC) = ((esi < 0x10) ? 1u : 0u) + esi;
        G8(ebx + 0x54) = cl;
        G32(ebx + 8) = ebp;
        eax = G32(ebx + 0x10);
        eax++;
        eax &= 0xF;
        G32(ebx + 0x10) = eax;
        G32(ebx + 0x14 + eax * 4) = edi;
        edx = FR16(0x1060 + ecx * 8);
        eax = AStarTiling::StartTile();
        ecx = edx;
    } while (ecx != eax);
    return -1;

    /* 0x518EB0: the goal is reached: its candidate record, then the final callback */
l_goal_518EB0:
    FR32(0x105C + esi * 8) = ebp;
    FR16(0x1060 + esi * 8) = static_cast<uint16_t>(edi);
    FR8(0x1062 + esi * 8) = 0;
    FR8(0x1063 + esi * 8) = 0;
    ebx = FR32(A3);
    return static_cast<int>(reinterpret_cast<CostFn>(static_cast<uintptr_t>(AStarTiling::ModePathFn()))(
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_frame + 0x105C)), ebx));
}

}

int CC_CDECL S4R_AStarTiling_FindPath(unsigned start, unsigned goal, uint8_t *result, unsigned flags)
{
    return game::astar::AStarTiling::FindPath(game::map::MapPosition(static_cast<int>(start)), game::map::MapPosition(static_cast<int>(goal)), result, flags);
}
