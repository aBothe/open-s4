/*
 * game/astar/AStarTilingCosts.cpp - the cost and distance callbacks of AStarTiling::FindPath (see AStarTiling.hpp):
 * 0x518F20 (distance between two tiles), 0x518F80 (the distance scaled by the tile-table difference), 0x518FF0 and 0x519050
 * (the distance with the level bit tables), 0x5193C0 (zero), 0x5193D0 (cost by kind) and 0x519400 (cost by direction).
 * They are called through the function pointers the path finder stores at 0x81FE08, 0x81FE18 and 0x81FE24 (fastcall).
 *
 * Tables of the map (not owned here): the tile positions (20 bytes per tile, the packed position is the first dword at
 * 0x904100), the tile flags (0x9040F8), the tile-level bits (0x832829, one byte per 2 cells), the cell pointer at 0x81FE0C,
 * the tile-table words at 0x820324 and the mode values at 0x81FE28 and 0x81FE30. The packed position is x (low word) and
 * y (high word, signed); the table index of a position is CellX() + (CellY() << 6), see LevelIndex.
 */
#include "s4.h"
#include "game/map/MapPosition.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/map/HexDistance.hpp"

namespace game::astar {

namespace {

inline game::map::MapPosition TilePos(unsigned tile)
{
    return game::map::MapPosition(static_cast<int>(*reinterpret_cast<uint32_t *>(0x00904100 + tile * 20)));
}

/* the level-bit position word of a tile's record (+8 of the tile's flags record) */
inline game::map::MapPosition TileRecordPos(unsigned tile)
{
    return game::map::MapPosition(static_cast<int>(*reinterpret_cast<uint32_t *>(0x009040F8 + tile * 20 + 8)));
}

inline uint32_t TileFlags(unsigned tile)
{
    return *reinterpret_cast<uint32_t *>(0x009040F8 + tile * 20);
}

/* the position's cell index in the level-bit table: CellX() plus CellY() times 64 (the x part is bits 4..15 of the
   packed position, the signed y part bits 20 and up) */
inline uint32_t LevelIndex(game::map::MapPosition pos)
{
    uint32_t edx = static_cast<uint32_t>(pos.CellX());
    uint32_t ecx = static_cast<uint32_t>(pos.CellY()) << 6;
    return edx + ecx;
}

/* the level-bit test of a tile position with the mode mask (0x81FE30) */
inline bool LevelBitSet(game::map::MapPosition pos)
{
    uint8_t mask = *reinterpret_cast<uint8_t *>(0x0081FE30);
    return (*reinterpret_cast<uint8_t *>(0x00832829 + LevelIndex(pos) * 2) & mask) != 0;
}

/* the distance of two tiles (0x518F20): the hex distance of their positions, doubled or halved by the tile's flags */
int TileDistance(unsigned a, unsigned b)
{
    uint32_t shift = ((TileFlags(b) >> 30) & 1) + 1;
    const game::map::MapPosition posA = TilePos(a);
    const game::map::MapPosition posB = TilePos(b);
    int dx = posB.FineX() - posA.FineX();
    int dy = posB.FineY() - posA.FineY();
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

/* 0x518F80 (fastcall, a in ecx, b in edx; ret 0): the distance, scaled by the difference of two table words at the cell of a */
int CC_FASTCALL TileDistanceScaled(unsigned a, unsigned b)
{
    int d = TileDistance(a, b);
    const game::map::MapPosition pos = TilePos(a);
    uint32_t index = LevelIndex(pos);
    uint32_t base = *reinterpret_cast<uint32_t *>(0x0081FE0C);
    uint32_t esi = index + base + index * 8;   /* lea ecx,[ecx+eax*8]; esi += ecx */
    uint32_t word1 = *reinterpret_cast<uint16_t *>(0x00820324 + esi * 2);
    uint32_t word2 = *reinterpret_cast<uint16_t *>(0x00820324 + index * 9 * 2);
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
    uint32_t mode = *reinterpret_cast<uint32_t *>(0x0081FE28);
    if ((TileFlags(b) & 0xF) == mode)
        return d >> 1;
    uint32_t index = LevelIndex(TileRecordPos(b));
    uint8_t mask = *reinterpret_cast<uint8_t *>(0x0081FE30);
    if ((*reinterpret_cast<uint8_t *>(0x00832829 + index * 2) & mask) == 0)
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
        uint32_t goalTile = *reinterpret_cast<uint32_t *>(0x0081FE10);
        uint32_t x = *reinterpret_cast<uint32_t *>(0x009040FC + goalTile * 20) ^
                     *reinterpret_cast<uint32_t *>(0x009040FC + tile * 20);
        return (x & 0xFFFF) == 0 ? 5 : 7;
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
