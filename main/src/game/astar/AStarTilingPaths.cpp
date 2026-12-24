/*
 * game/astar/AStarTilingPaths.cpp - the path-building callbacks of AStarTiling::FindPath: 0x519090 (default
 * construct: walks the parents from the goal to the start), 0x5192A0 (one entry for the goal), 0x5192E0 (moves the goal
 * back over the tiles with flag 0x10000000, then 0x519090), 0x519340 (coast construct: walks the parents until a tile with
 * flag 0x4000000) and 0x519160 (default construct with a distance budget of 0x28 per ring entry).
 *
 * Called through the function pointer at 0x81FE18 (fastcall: the candidate records in ecx, the result buffer in edx).
 * The candidate record of a tile is 8 bytes at cand + tile * 8: the dword at +0 (the packed goal position of the record)
 * and the word at +4 (the parent tile). The result buffer: [0] first position, [4] second, [8] count of steps, [0xC] the
 * length, [0x10] the ring index, [0x14..] the ring, [0x54] a flag byte. The globals are the goal tile (0x81FE10), the goal
 * position (0x81FE2C) and the start tile (0x81FE38). The tile positions and flags are the map's tables (AStarTilingCosts.cpp).
 */
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "game/map/MapPosition.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/map/HexDistance.hpp"

namespace game::astar {

namespace {

inline uint32_t &O32(uint8_t *out, unsigned off) { return *reinterpret_cast<uint32_t *>(out + off); }
inline uint8_t &O8(uint8_t *out, unsigned off) { return *(out + off); }
inline uint32_t Global(uint32_t addr) { return *reinterpret_cast<uint32_t *>(addr); }

inline game::map::MapPosition TilePosAt(unsigned tile)
{
    return ::game::map::TileRecord::At(tile).Position();
}
inline uint32_t TileFlagsAt(unsigned tile) { return ::game::map::TileRecord::At(tile).Flags(); }
inline unsigned ParentOf(uint8_t *cand, unsigned tile) { return *reinterpret_cast<uint16_t *>(cand + tile * 8 + 4); }

/* the ring entry of a step: count, then the position */
inline void RingAdd(uint8_t *out, game::map::MapPosition pos)
{
    O8(out, 0x54) = O32(out, 0xC) < 0x10 ? 1 : 0;
    O32(out, 8) = O32(out, 8) + 1;
    O32(out, 0xC) = (O32(out, 0xC) < 0x10 ? 1u : 0u) + O32(out, 0xC);
    O32(out, 0x10) = (O32(out, 0x10) + 1) & 0xF;
    O32(out, 0x14 + O32(out, 0x10) * 4) = pos;
}

/* the endless-loop result of the default construct */
void EndlessDefault(uint8_t *out, const char *message)
{
    S4R_Trace(message);
    O32(out, 0) = 0xFFFFFFFF;
    O32(out, 8) = 0;
    O32(out, 0xC) = 0;
    O32(out, 0x10) = 0xF;
    O8(out, 0x54) = 0;
}

}

/* 0x519090 (fastcall, cand in ecx, out in edx; ret 0): the default construct, from the goal back to the start */
int CC_FASTCALL PathDefaultConstruct(uint8_t *cand, uint8_t *out)
{
    unsigned goal = AStarTiling::GoalTile();
    O32(out, 8) = 1;
    O32(out, 0xC) = 1;
    O32(out, 0x10) = 0;
    O32(out, 0) = AStarTiling::GoalPosition();
    O32(out, 0x14) = O32(out, 0);
    O32(out, 4) = *reinterpret_cast<uint32_t *>(cand + goal * 8);
    O8(out, 0x54) = 1;

    unsigned edi = ParentOf(cand, goal);
    unsigned start = AStarTiling::StartTile();
    if (edi == start)
        return 1;
    uint32_t counter = 0x8000;
    for (;;) {
        const game::map::MapPosition pos = TilePosAt(edi);
        RingAdd(out, pos);
        counter--;
        edi = ParentOf(cand, edi);
        if (counter == 0) {
            EndlessDefault(out, "AStarTiling::DefaultConstructPath(): Endless loop detected!");
            return 0;
        }
        if (edi == start)
            return 1;
    }
}

/* 0x5192A0 (fastcall, cand in ecx, out in edx; ret 2): the goal's record as the whole path */
int CC_FASTCALL PathGoalOnly(uint8_t *cand, uint8_t *out)
{
    unsigned goal = AStarTiling::GoalTile();
    uint32_t rec = *reinterpret_cast<uint32_t *>(cand + goal * 8);
    uint32_t pos = AStarTiling::GoalPosition();
    O32(out, 0) = pos;
    O32(out, 0x14) = pos;
    O32(out, 8) = 1;
    O32(out, 0xC) = 1;
    O32(out, 0x10) = 0;
    O32(out, 4) = rec;
    O8(out, 0x54) = 1;
    return 2;
}

/* 0x5192E0 (fastcall, cand in ecx, out in edx; ret 0): moves the goal back over the tiles whose flags have 0x10000000
   (the last tile reached this way becomes the goal), then the default construct (0x519090) */
int CC_FASTCALL PathSkipFlagged(uint8_t *cand, uint8_t *out)
{
    unsigned cur = AStarTiling::GoalTile();
    unsigned e = ParentOf(cand, cur);
    if ((TileFlagsAt(e) & 0x10000000) != 0) {
        do {
            cur = e;
            e = ParentOf(cand, e);
        } while ((TileFlagsAt(e) & 0x10000000) != 0);
    }
    AStarTiling::GoalTile() = cur;
    AStarTiling::GoalPosition() = TilePosAt(cur);
    return PathDefaultConstruct(cand, out);
}

/* 0x519340 (fastcall, cand in ecx, out in edx; ret 0): the coast construct: from the goal, the parents until a tile with
   flag 0x4000000; that tile is the only entry. Endless after 0x8000 steps. */
int CC_FASTCALL PathCoastConstruct(uint8_t *cand, uint8_t *out)
{
    unsigned tile = AStarTiling::GoalTile();
    uint32_t counter = 0x8000;
    if ((TileFlagsAt(tile) & 0x4000000) == 0) {
        for (;;) {
            counter--;
            tile = ParentOf(cand, tile);
            if (counter == 0) {
                S4R_Trace(
                    "AStarTiling::ConstructPathCoastTile(): Endless loop detected!");
                return 0;
            }
            if ((TileFlagsAt(tile) & 0x4000000) != 0)
                break;
        }
    }
    const uint32_t pos = TilePosAt(tile);
    O32(out, 0x10) = 0;
    O32(out, 4) = 0;
    O32(out, 8) = 1;
    O32(out, 0xC) = 1;
    O32(out, 0) = pos;
    O32(out, 0x14) = pos;
    O8(out, 0x54) = 1;
    return 1;
}

/* 0x519160 (fastcall, cand in ecx, out in edx; ret 0): the default construct with a distance budget: the distance of each
   tile to the goal accumulates, and a ring entry is written each time it passes 0x28; the last entry is dropped at the end */
int CC_FASTCALL PathBudgetConstruct(uint8_t *cand, uint8_t *out)
{
    unsigned goal = AStarTiling::GoalTile();
    uint32_t goalPos = AStarTiling::GoalPosition();
    O32(out, 8) = 1;
    O32(out, 0xC) = 1;
    O32(out, 0x10) = 0;
    O32(out, 0) = goalPos;
    O32(out, 0x14) = goalPos;
    O32(out, 4) = *reinterpret_cast<uint32_t *>(cand + goal * 8);
    O8(out, 0x54) = 1;

    unsigned edi = ParentOf(cand, goal);
    unsigned start = AStarTiling::StartTile();
    uint32_t counter = 0x8000;
    uint32_t budget = 0;
    /* the distance is taken from the previous tile of the walk, the goal for the first one: the original keeps the
       position of the tile in eax (0x519225 mov eax, ebp) and 0x5191C8 measures from it at the next step */
    const game::map::MapPosition goalAt(static_cast<int>(goalPos));
    int refX = goalAt.X();
    int refY = goalAt.Y();
    while (edi != start) {
        const game::map::MapPosition pos = TilePosAt(edi);
        int dx = pos.X() - refX;
        int dy = pos.Y() - refY;
        refX = pos.X();
        refY = pos.Y();
        budget += static_cast<uint32_t>(game::map::HexDistance(dx, dy));
        if (static_cast<int>(budget) > 0x28) {
            budget = 0;
            RingAdd(out, pos);
        }
        counter--;
        edi = ParentOf(cand, edi);
        if (counter == 0) {
            EndlessDefault(out, "AStarTiling::DefaultConstructPath(): Endless loop detected!");
            return 0;
        }
    }
    if (static_cast<int>(O32(out, 0xC)) > 2) {
        O32(out, 0xC) = O32(out, 0xC) - 1;
        O32(out, 0x10) = (O32(out, 0x10) - 1) & 0xF;
    }
    return 1;
}

}

int CC_FASTCALL S4R_AStarTiling_PathDefaultConstruct(uint8_t *cand, uint8_t *out) { return game::astar::PathDefaultConstruct(cand, out); }
int CC_FASTCALL S4R_AStarTiling_PathGoalOnly(uint8_t *cand, uint8_t *out) { return game::astar::PathGoalOnly(cand, out); }
int CC_FASTCALL S4R_AStarTiling_PathSkipFlagged(uint8_t *cand, uint8_t *out) { return game::astar::PathSkipFlagged(cand, out); }
int CC_FASTCALL S4R_AStarTiling_PathCoastConstruct(uint8_t *cand, uint8_t *out) { return game::astar::PathCoastConstruct(cand, out); }
int CC_FASTCALL S4R_AStarTiling_PathBudgetConstruct(uint8_t *cand, uint8_t *out) { return game::astar::PathBudgetConstruct(cand, out); }
