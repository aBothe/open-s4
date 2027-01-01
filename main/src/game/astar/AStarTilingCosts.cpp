/*
 * game/astar/AStarTilingCosts.cpp - the cost and distance callbacks of AStarTiling::FindPath (see AStarTiling.hpp):
 * 0x518F20 (distance between two tiles), 0x518F80 (the distance scaled by the tile-table difference), 0x518FF0 and 0x519050
 * (the distance with the level bit tables), 0x5193C0 (zero), 0x5193D0 (cost by kind) and 0x519400 (cost by direction).
 * They are called through the function pointers the path finder stores at 0x81FE08, 0x81FE18 and 0x81FE24 (fastcall).
 *
 * Tables of the map (not owned here): the tile records (game/map/TileRecord.hpp: position and flags), the tile-level bits (0x832829, one byte per 2 cells), the cell pointer at 0x81FE0C,
 * the tile-table words at 0x820324 and the mode values at 0x81FE28 and 0x81FE30. The packed position is x (low word) and
 * y (high word, signed); the table index of a position is BlockX() + (BlockY() << 6), see LevelIndex.
 */
#include "game/astar/PathSearchState.hpp"
#include "game/map/TileRecord.hpp"
#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/CTiling.hpp"
#include "game/movement/WalkTables.hpp"

namespace game::astar {

namespace {

inline game::map::MapPosition TilePos(unsigned tile)
{
    return ::game::map::TileRecord::At(tile).Position();
}

/* the level-bit position word of a tile's record (+8 of the tile's flags record) */
inline game::map::MapPosition TileRecordPos(unsigned tile)
{
    return ::game::map::TileRecord::At(tile).Position();
}

inline uint32_t TileFlags(unsigned tile)
{
    return ::game::map::TileRecord::At(tile).Flags();
}

/* the position's cell index in the level-bit table: BlockX() plus BlockY() times 64 (the x part is bits 4..15 of the
   packed position, the signed y part bits 20 and up) */
inline uint32_t LevelIndex(game::map::MapPosition pos)
{
    uint32_t edx = static_cast<uint32_t>(pos.BlockX());
    uint32_t ecx = static_cast<uint32_t>(pos.BlockY()) << 6;
    return edx + ecx;
}

/* the level-bit test of a tile position with the mode mask (0x81FE30) */
inline bool LevelBitSet(game::map::MapPosition pos)
{
    uint8_t mask = static_cast<uint8_t>(AStarTiling::LevelMask());
    return (game::map::CTiling::BlockFlagByte(LevelIndex(pos) * 2) & mask) != 0;
}

/* the distance of two tiles (0x518F20): the hex distance of their positions, doubled or halved by the tile's flags */
int TileDistance(unsigned a, unsigned b)
{
    uint32_t shift = ((TileFlags(b) >> 30) & 1) + 1;
    const game::map::MapPosition posA = TilePos(a);
    const game::map::MapPosition posB = TilePos(b);
    int dx = posB.X() - posA.X();
    int dy = posB.Y() - posA.Y();
    int d = game::map::HexDistance(dx, dy);
    int r = d << (shift & 31);
    if (r > 1)
        return r >> 1;
    return 1;
}

}

/* 0x518F20 (fastcall, a in ecx, b in edx; ret 0) */
int CC_FASTCALL TileDistanceFast(unsigned a, unsigned b)
{
    return TileDistance(a, b);
}

/* the cell pointer of the path finder's tables (0x81FE0C) and the mode value of the distance (0x81FE28) */
inline uint32_t &CellTableBase()
{
    return ::game::astar::PathSearchState::Instance().cellTableBase;
}
inline uint32_t &DistanceMode()
{
    return ::game::astar::PathSearchState::Instance().distanceMode;
}

/* 0x518F80 (fastcall, a in ecx, b in edx; ret 0): the distance, scaled by the difference of two table words at the cell of a */
int CC_FASTCALL TileDistanceScaled(unsigned a, unsigned b)
{
    int d = TileDistance(a, b);
    const game::map::MapPosition pos = TilePos(a);
    uint32_t index = LevelIndex(pos);
    uint32_t base = CellTableBase();
    uint32_t esi = index + base + index * 8;   /* lea ecx,[ecx+eax*8]; esi += ecx */
    uint32_t word1 = static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[esi]);
    uint32_t word2 = static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[index * 9]);
    int diff = static_cast<int>(word2) - static_cast<int>(word1);
    if (diff < 0x30)
        return (diff + 0x10) * d >> 4;
    return (0x40 * d) >> 4;
}

/* 0x518FF0 (fastcall, a in ecx, b in edx; ret 0): the distance, halved for the mode in 0x81FE28, else doubled when the
   level bit of b's record is set */
int CC_FASTCALL TileDistanceMode(unsigned a, unsigned b)
{
    int d = TileDistance(a, b);
    uint32_t mode = DistanceMode();
    if ((TileFlags(b) & 0xF) == mode)
        return d >> 1;
    uint32_t index = LevelIndex(TileRecordPos(b));
    uint8_t mask = static_cast<uint8_t>(AStarTiling::LevelMask());
    if ((game::map::CTiling::BlockFlagByte(index * 2) & mask) == 0)
        return d;
    return d << 1;
}

/* 0x519050 (fastcall, a in ecx, b in edx; ret 0): the distance, quartered when the level bit of b's position is clear */
int CC_FASTCALL TileDistanceQuarter(unsigned a, unsigned b)
{
    int d = TileDistance(a, b);
    if (LevelBitSet(TilePos(b)))
        return d;
    return d >> 2;
}

/* 0x5193C0 (fastcall; ret 0): always zero */
int CC_FASTCALL ZeroCost(unsigned, unsigned)
{
    return 0;
}

/* 0x5193D0 (fastcall, kind in ecx, tile in edx; ret 0): 1 for kind 0, the flag bit 26 of the tile plus 1 for kind 1, 2 for
   kind 2, else 7 */
int CC_FASTCALL KindCost(unsigned kind, unsigned tile)
{
    if (kind == 0)
        return 1;
    if (kind == 1)
        return static_cast<int>(((TileFlags(tile) >> 26) & 1) + 1);
    if (kind == 2)
        return 2;
    return 7;
}

/* 0x519400 (fastcall, direction in ecx, tile in edx; ret 0): the cost by direction; 4 compares the record dword of the goal
   tile with the tile's (5 when they agree in the low word, else 7) */
int CC_FASTCALL DirectionCost(unsigned dir, unsigned tile)
{
    switch (dir) {
    case 0:
        return 1;
    case 1:
        return static_cast<int>(((TileFlags(tile) >> 26) & 1) + 1);
    case 2:
        return 3;
    case 3:
        return static_cast<int>(((TileFlags(tile) >> 26) & 1) + 3);
    case 4: {
        uint32_t goalTile = AStarTiling::GoalTile();
        return ::game::map::TileRecord::At(goalTile).Sector() == ::game::map::TileRecord::At(tile).Sector() ? 5 : 7;
    }
    case 5:
        return 5;
    default:
        return 7;
    }
}

}

/* the hook entries (fastcall) */
int CC_FASTCALL S4R_AStarTiling_DistanceFast(unsigned a, unsigned b) { return game::astar::TileDistanceFast(a, b); }
int CC_FASTCALL S4R_AStarTiling_DistanceScaled(unsigned a, unsigned b) { return game::astar::TileDistanceScaled(a, b); }
int CC_FASTCALL S4R_AStarTiling_DistanceMode(unsigned a, unsigned b) { return game::astar::TileDistanceMode(a, b); }
int CC_FASTCALL S4R_AStarTiling_DistanceQuarter(unsigned a, unsigned b) { return game::astar::TileDistanceQuarter(a, b); }
int CC_FASTCALL S4R_AStarTiling_ZeroCost(unsigned a, unsigned b) { return game::astar::ZeroCost(a, b); }
int CC_FASTCALL S4R_AStarTiling_KindCost(unsigned kind, unsigned tile) { return game::astar::KindCost(kind, tile); }
int CC_FASTCALL S4R_AStarTiling_DirectionCost(unsigned dir, unsigned tile) { return game::astar::DirectionCost(dir, tile); }
