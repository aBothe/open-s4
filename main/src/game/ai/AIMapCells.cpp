/**
 * @file AIMapCells.cpp
 * @brief the map cell readers of the AI (namespace game::ai)
 * @details
 *   0x5080F0 (cell value, table A), 0x508110 (table B, values of 0x8000 and above read as 0), 0x508140 (the high word of
 *   the record), 0x508160 (the flag bit 0) and 0x508180 (the kind byte is 0x20). Each is a cdecl function of one cell index.
 *   MapCellRecordNibble (0x5080D0): the low nibble of table A's first dword; called by the Geologists tick. CAIAgentGlobalSuicideMission calls MapCellRecordLow directly.
 */

/*
 * AIMapCells.cpp - the readers listed in AIMapCells.hpp. Each one reads a table of the map and returns a word, a bit or a
 * flag. The original code is a leaf with no calls (checked from the disassembly).
 */
#include "engine/ExeImage.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "game/CPlayerManager.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/movement/WalkTables.hpp"
#include "s4.h"
#include "game/ai/AIMapCells.hpp"
#include "game/map/BlockList.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/HexOffset.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CellObjectRecord.hpp"
#include "game/map/MapCell.hpp"
#include "engine/CellKind.hpp"

using game::simulation::ObjectFlags;
using game::simulation::ClassValue;

namespace game::ai {

namespace {

/* table A: a word per cell at the pointer 0x9A4124 */
inline uint32_t TableAWord(game::map::CellIndex cell)
{
    const uint16_t *table = game::map::Landscape::Get().TerritoryIndex();
    return table[cell];
}

/* table B: a word per cell at the pointer 0x9A4128 */
inline uint32_t TableBWord(game::map::CellIndex cell)
{
    const uint16_t *table = game::map::CTiling::TileIdGrid(1);
    return table[cell];
}

/* the ring tables of 0x508D50 and 0x509370: the offset count of ring r is a word at 0x66E5BE + 4 * r; the offsets are signed byte
   pairs at 0x66E6EC + 4 * i (dx) and 0x66E6ED + 4 * i (dy). The GAME_VAR reads of the ring code use the accessors of AIMapCells.hpp;
   the pointer-cast reads below keep these constants. */
const uint32_t kRingCountTable = EXE_ADDRESS(0x0066E5BE);
const uint32_t kRingOffsetTable = EXE_ADDRESS(0x0066E6EC);

/* the map width in cells, read at 0x6829A8 */
inline uint32_t MapWidthCells()
{
    return static_cast<uint32_t>(game::map::Landscape::Get().Size());
}

} /* namespace */

/* 0x5080F0 (cdecl): the sector of the record that table A gives for the cell */
uint32_t MapCellRecordLow(game::map::CellIndex cell)
{
    return ::game::map::TileRecord::At(TableAWord(cell)).Sector();
}

/* 0x508140 (cdecl): the eco sector of the same record */
uint32_t MapCellRecordHigh(game::map::CellIndex cell)
{
    return ::game::map::TileRecord::At(TableAWord(cell)).EcoSector();
}

/* 0x508110 (cdecl): the table B word; a word of 0x8000 or more (as the original's signed compare reads it) is 0, then the
   record's sector */
uint32_t MapCellRecordLowFromB(game::map::CellIndex cell)
{
    uint32_t value = TableBWord(cell);
    if (value >= 0x8000)
        value = 0;
    return ::game::map::TileRecord::At(value).Sector();
}

/* 0x508160 (cdecl): bit 0 of the cell's flag byte at the pointer 0x681CF0 */
uint32_t MapCellFlagBit0(game::map::CellIndex cell)
{
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    return flags[cell] & 1;
}

/* 0x5080D0 (cdecl): the owning player of the table-A record */
uint32_t MapCellRecordNibble(game::map::CellIndex cell)
{
    const uint32_t value = TableAWord(cell);
    return ::game::map::TileRecord::At(value).OwningPlayer();
}

/* 0x508180 (cdecl): the cell record's kind byte (+1, game::map::MapCell::kind) equal to the rock kind, 0x20 */
uint32_t MapCellIsRock(game::map::CellIndex cell)
{
    return game::map::Landscape::Get().At(cell).kind == engine::CellKind::Rock ? 1 : 0;
}

/* 0x5080A0 (cdecl): the absolute values are taken with the sign mask (xor, then subtract), so a = INT_MIN keeps the
   bit pattern 0x80000000 as the original does; the sum is taken when the signs differ, else the signed larger value */
int32_t MapCellDistance(int32_t firstValue, int32_t secondValue)
{
    const uint32_t firstBits = static_cast<uint32_t>(firstValue);
    const uint32_t secondBits = static_cast<uint32_t>(secondValue);
    const uint32_t firstSignMask = firstValue < 0 ? 0xFFFFFFFFu : 0u;
    const uint32_t secondSignMask = secondValue < 0 ? 0xFFFFFFFFu : 0u;
    const int32_t firstAbsolute = static_cast<int32_t>((firstBits ^ firstSignMask) - firstSignMask);
    const int32_t secondAbsolute = static_cast<int32_t>((secondBits ^ secondSignMask) - secondSignMask);
    if (((firstBits ^ secondBits) & 0x80000000u) != 0)
        return static_cast<int32_t>(static_cast<uint32_t>(firstAbsolute) + static_cast<uint32_t>(secondAbsolute));
    return firstAbsolute < secondAbsolute ? secondAbsolute : firstAbsolute;
}

/* 0x51DD10 (cdecl, three stack arguments: player, x, y; ret 0; the result is eax). Steps of the original, in order:
 *   1. the owner of the cell (table A's record, low nibble) is the player: 0.
 *   2. the tile at (x >> 4, y >> 4) (2 bytes per tile at 0x832828: byte 0 and byte 1) has no bit of the player in byte 1: -1.
 *   3. byte 0 has no bit of the player and (x & 15) and (y & 15) are both in 4..11: -1.
 *   4. when x - 4 and y - 4 are both below W - 8 (unsigned): for six offsets D (dwords at 0x681E20..0x681E34), a cell
 *      index + k * D for k = 1..4 owned by the player: 1; else -1.
 *   5. otherwise, for six pairs (dx, dy) at 0x5F7F68 + 8 * i: the cells (x + k dx, y + k dy), k = 1..4, while both
 *      coordinates stay below W (unsigned; a step off the map ends the pair); owned by the player: 1; else -1.
 * The owner test of step 4 and 5 reads table A and the record like step 1. The shift count of the player bit is the low
 * 5 bits (x86 shl), and only its low byte is tested. The SEH frame of the original does not exist here (no calls). */
int32_t PlayerCellCheck(uint32_t player, uint32_t x, uint32_t y)
{
    const uint32_t width = MapWidthCells();
    const uint32_t index = y * width + x;
    if (::game::map::TileRecord::At(TableAWord(game::map::CellIndex(index))).OwningPlayer() == player)
        return 0;

    /* the player's bit of the tile bytes: (1 << player) >> 1, low byte only */
    const uint8_t bit = static_cast<uint8_t>((1u << (player & 31u)) >> 1);
    const uint32_t tile = (static_cast<uint32_t>(static_cast<int32_t>(y) >> 4) << 6)
                          + static_cast<uint32_t>(static_cast<int32_t>(x) >> 4);
    const uint32_t tileOffset = tile * 2u;
    if ((game::map::CTiling::BlockFlagByte(tileOffset) & bit) == 0)
        return -1;
    if ((game::map::CTiling::BlockOwnerByte(tileOffset) & bit) == 0) {
        const bool inX = ((x & 0xFu) - 4u) < 8u;
        const bool inY = ((y & 0xFu) - 4u) < 8u;
        if (inX && inY)
            return -1;
    }

    const uint32_t bound = width - 8u;
    if ((x - 4u) < bound && (y - 4u) < bound) {
        for (uint32_t k = 0; k < 6u; ++k) {
            const uint32_t d = static_cast<uint32_t>(game::movement::WalkTables::NearOffsets()[k]);
            for (uint32_t distanceStep = 1u; distanceStep <= 4u; ++distanceStep) {
                const uint32_t cell = index + distanceStep * d;
                if (::game::map::TileRecord::At(TableAWord(game::map::CellIndex(cell))).OwningPlayer() == player)
                    return 1;
            }
        }
        return -1;
    }

    for (uint32_t k = 0; k < 6u; ++k) {
        const game::map::HexOffset &step = game::map::HexOffset::Neighbours()[k];
        const uint32_t dx = static_cast<uint32_t>(step.dx);
        const uint32_t dy = static_cast<uint32_t>(step.dy);
        for (uint32_t distanceStep = 1u; distanceStep <= 4u; ++distanceStep) {
            const uint32_t cx = x + distanceStep * dx;
            const uint32_t cy = y + distanceStep * dy;
            if (cx >= width || cy >= width)
                break;
            const uint32_t cell = cy * width + cx;
            if (::game::map::TileRecord::At(TableAWord(game::map::CellIndex(cell))).OwningPlayer() == player)
                return 1;
        }
    }
    return -1;
}

/* 0x5093F0 (cdecl, plain ret). See AIMapCells.hpp. */
int32_t FindSectorCell(uint32_t *x, uint32_t *y, uint32_t range)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t startX = *x;
    const uint32_t startY = *y;
    if (!(startY < width && startX < width))
        return 0;
    const uint32_t sector =
        game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[width * startY + startX]).Sector();
    if (sector == 0)
        return 0;

    const int32_t count = static_cast<int32_t>(RingOffsetCount(range));
    uint32_t cx = 0;
    uint32_t cy = 0;
    /* true when the ring's cell i is on the map, has none of the flag bits 0x25, is not of the kind nibble 0x20 or 0x30 and
       belongs to the start's sector; leaves the cell in cx, cy and its index in cell */
    uint32_t cell = 0;
    const auto matches = [&](int32_t i) -> bool {
        cx = startX + static_cast<uint32_t>(static_cast<int32_t>(RingDx(i)));
        cy = startY + static_cast<uint32_t>(static_cast<int32_t>(RingDy(i)));
        if (!(cy < width && cx < width))
            return false;
        cell = width * cy + cx;
        if ((game::map::Landscape::Get().CellFlags()[cell] & 0x25) != 0)
            return false;
        const uint32_t kind = game::map::Landscape::Get().Bytes()[cell * 4 + 1] & 0xF0u;
        if (kind == 0x30 || kind == 0x20)
            return false;
        return game::map::TileRecord::At(game::map::Landscape::Get().TerritoryIndex()[cell]).Sector() == sector;
    };

    int32_t i = 0;
    while (i <= count && !matches(i))
        ++i;
    if (i > count)
        return 0;

    const int32_t first = i;
    for (; i <= count; ++i) {
        if (!matches(i))
            continue;
        /* the six neighbour offsets (dwords) at 0x681E20 */
        for (uint32_t n = 0; n < 6; ++n) {
            const uint32_t offset = LayerOffset(n);
            if ((game::map::Landscape::Get().CellFlags()[cell + offset] & 4) != 0) {
                *x = cx;
                *y = cy;
                return 1;
            }
        }
    }

    *x = startX + static_cast<uint32_t>(static_cast<int32_t>(RingDx(first)));
    *y = startY + static_cast<uint32_t>(static_cast<int32_t>(RingDy(first)));
    return -1;
}

} /* namespace game::ai */

int32_t CC_CDECL S4R_AIMapCell_Distance_5080A0(int32_t firstValue, int32_t secondValue)
{
    return game::ai::MapCellDistance(firstValue, secondValue);
}

int32_t CC_CDECL S4R_AIMapCell_PlayerCellCheck_51DD10(uint32_t player, uint32_t x, uint32_t y)
{
    return game::ai::PlayerCellCheck(player, x, y);
}

uint32_t CC_CDECL S4R_AIMapCell_RecordLow(uint32_t cell)
{
    return game::ai::MapCellRecordLow(game::map::CellIndex(cell));
}

uint32_t CC_CDECL S4R_AIMapCell_RecordHigh(uint32_t cell)
{
    return game::ai::MapCellRecordHigh(game::map::CellIndex(cell));
}

uint32_t CC_CDECL S4R_AIMapCell_RecordLowFromB(uint32_t cell)
{
    return game::ai::MapCellRecordLowFromB(game::map::CellIndex(cell));
}

uint32_t CC_CDECL S4R_AIMapCell_FlagBit0(uint32_t cell)
{
    return game::ai::MapCellFlagBit0(game::map::CellIndex(cell));
}

uint32_t CC_CDECL S4R_AIMapCell_RecordNibble(uint32_t cell)
{
    return game::ai::MapCellRecordNibble(game::map::CellIndex(cell));
}

uint32_t CC_CDECL S4R_AIMapCell_IsRock(uint32_t cell)
{
    return game::ai::MapCellIsRock(game::map::CellIndex(cell));
}

/* 0x51D1E0 (cdecl, ret): the candidate search around (x, y). The cell's record count n is the low word of its record
 * (cell word at 0x681DFC[y * width + x], TileRecord of that word). The blocks of the 5 x 5 window come from
 * BlockList::Collect (0x51C3E0, the same routine). For each block, the sector word at 0x9A4690 + 20 * (by * 64 + bx) starts
 * a chain of objects (CObjectList, the next id at +0x1E); an object counts when its flags have (flags & 0xF) == 0
 * and bits 8 and 0x2000000 set, its kind bit (1 << (byte at +0x20 >> 4)) >> 1 is in the mask, and its cell's record count
 * equals n. Each such object adds one to the count (the return value), and the nearest one by HexDistance (the first on a
 * tie) is written to *best as its packed position (y << 16 | x; -1 when none). */
int32_t S4R_AIMapCell_CandidateSearch_51D1E0(int32_t x, int32_t y, int32_t radius, uint32_t mask, uint32_t *best)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cellWords = game::map::Landscape::Get().TileIds();
    const uint32_t cellWord = cellWords[y * width + x];
    const int32_t originSector = ::game::map::TileRecord::At(cellWord).Sector();

    int32_t counter = 0;
    int32_t bestDist = 0x4000;
    uint32_t bestPos = 0xFFFFFFFFu;
    if (originSector > 0) {
        game::map::BlockList list;
        list.Collect(x, y, radius);
        const int32_t count = static_cast<int32_t>(list.count);
        for (int32_t k = 0; k < count; ++k) {
            const int32_t bx = list.cells[k].x;
            const int32_t by = list.cells[k].y;
            const int32_t sector = by * 64 + bx;
            uint32_t oid = game::movement::WalkTables::CellLists()[5 * sector].head;
            while (oid != 0) {
                const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[oid];
                if (obj->FlagClass() == game::simulation::ObjectClass::Civilian && obj->HasFlag(ObjectFlags::Visible) && obj->HasFlag(ObjectFlags::Bit25)) {
                    const int32_t shift = obj->Player();
                    const int32_t bit = (1 << shift) >> 1;
                    if ((static_cast<uint32_t>(bit) & mask) != 0) {
                        const game::map::MapPosition pos = obj->pos;
                        const int32_t x2 = pos.X();
                        const int32_t y2 = pos.Y();
                        const uint32_t objectCellWord = cellWords[y2 * width + x2];
                        const int32_t objectSector = ::game::map::TileRecord::At(objectCellWord).Sector();
                        if (objectSector == originSector) {
                            ++counter;
                            const int32_t dist = game::map::HexDistance(x2 - x, y2 - y);
                            if (dist < bestDist) {
                                bestDist = dist;
                                bestPos = pos;
                            }
                        }
                    }
                }
                oid = obj->hdr.nextId;
            }
        }
    }
    if (best != nullptr)
        *best = bestPos;
    return counter;
}

/* 0x51CAE0 (cdecl, five arguments: x, y, radius, kindMask, flagMask; plain ret): the nearest candidate object near (x, y).
 * BlockList::Collect (0x51C3E0) gives the blocks of the 5 x 5 window around the position. For each block the sector word at
 * 0x9A4690 + 20 * (by * 64 + bx) starts a chain of objects (CObjectList, the next id at +0x1E). An object is a
 * candidate when bit (dword at +0x14 & 0xF) of kindMask is set and the bit ((1 << (byte at +0x20 >> 4)) >> 1) of flagMask is
 * set. The nearest candidate by HexDistance (the first on a tie; the initial best is 0x4000) gives its packed position
 * (y << 16 | x) when its distance is at most the radius; otherwise the result is -1. */
int32_t CC_CDECL S4R_AIMapCell_Search_51CAE0(int32_t x, int32_t y, int32_t radius, uint32_t kindMask, uint32_t flagMask)
{
    game::map::BlockList list;
    list.Collect(x, y, radius);
    const int32_t count = static_cast<int32_t>(list.count);
    int32_t bestDist = 0x4000;
    int32_t bestPos = -1;
    for (int32_t k = 0; k < count; ++k) {
        const int32_t sector = list.cells[k].y * 64 + list.cells[k].x;
        uint32_t oid = game::movement::WalkTables::CellLists()[5 * sector].head;
        while (oid != 0) {
            const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[oid];
            if ((kindMask & (1u << static_cast<uint32_t>(obj->FlagClass()))) != 0) {
                const uint32_t bit = static_cast<uint32_t>((1 << (obj->Player())) >> 1);
                if ((flagMask & bit) != 0) {
                    const game::map::MapPosition pos = obj->pos;
                    const int32_t ox = pos.X();
                    const int32_t oy = pos.Y();
                    const int32_t dist = game::map::HexDistance(ox - x, oy - y);
                    if (dist < bestDist) {
                        bestDist = dist;
                        bestPos = static_cast<int32_t>(static_cast<int>(pos));
                    }
                }
            }
            oid = obj->hdr.nextId;
        }
    }
    return bestDist <= radius ? bestPos : -1;
}

/* 0x51CDB0 (cdecl, five arguments: x, y, radius, flagArg, player; ret 0; the result is al): the enemy test around (x, y).
 * The per-player tables: the team at 0x8076DC (a dword) and the enemy mask at 0x807724 (a dword; a bit is tested as
 * (1 << owner) >> 1, the same as 0x51CAE0). The word table 0x820324 has 9 words per 16 x 16 block (block = (y >> 4) * 64 +
 * (x >> 4)); the word W[9 * block + team] is compared with W[9 * block].
 * - radius 16 or less and W[9 * block] == W[9 * block + team]: false at once.
 * - Otherwise BlockList::Collect gives the blocks of the 5 x 5 window. A block with W[9b] - W[9b + team] below 16 (signed) is
 *   skipped. The objects of its sector chain (0x9A4690, the next id at +0x1E) count when the owner bit is in the enemy mask,
 *   the bit 1 << (flags & 0xF) is in flagArg, and the HexDistance of the position from (x, y) is at most the radius. The
 *   first such object gives true.
 * The name is a guess from the use (the military building and lookout tower area checks). */
uint8_t CC_CDECL S4R_AIMapCell_EnemyInArea_51CDB0(int32_t x, int32_t y, int32_t radius, uint32_t flagArg, int32_t player)
{
    const int32_t team = game::CPlayerManager::Team(player);
    const uint32_t enemyMask = game::ai::AIMaskTables::SearchMasks()[player];
    const auto weight = [](int32_t i) { return static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[i]); };
    if (radius <= 0x10) {
        const int32_t cell = (y >> 4) * 64 + (x >> 4);
        const int32_t same = static_cast<int32_t>(weight(9 * cell)) - static_cast<int32_t>(weight(9 * cell + team));
        if (same == 0)
            return 0;
    }

    game::map::BlockList list;
    list.Collect(x, y, radius);
    const int32_t count = static_cast<int32_t>(list.count);
    for (int32_t k = 0; k < count; ++k) {
        const int32_t block = list.cells[k].y * 64 + list.cells[k].x;
        const int32_t blockWord = static_cast<int32_t>(weight(9 * block));
        const int32_t teamWord = static_cast<int32_t>(weight(9 * block + team));
        if (blockWord - teamWord < 0x10)
            continue;
        uint32_t oid = game::movement::WalkTables::CellLists()[5 * block].head;
        while (oid != 0) {
            const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[oid];
            const int32_t ownerBit = (1 << obj->Player()) >> 1;
            if ((static_cast<uint32_t>(ownerBit) & enemyMask) != 0) {
                const uint32_t kindBit = 1u << static_cast<uint32_t>(obj->FlagClass());
                if ((flagArg & kindBit) != 0) {
                    const game::map::MapPosition pos = obj->pos;
                    const int32_t packed = static_cast<int32_t>(static_cast<int>(pos));
                    const int32_t dx = (packed & 0xFFFF) - x;
                    const int32_t dy = (packed >> 16) - y;
                    if (game::map::HexDistance(dx, dy) <= radius)
                        return 1;
                }
            }
            oid = obj->hdr.nextId;
        }
    }
    return 0;
}

/* 0x509370 (cdecl, two pointer arguments): the search for an unflagged cell near (*x, *y). The offsets are signed byte pairs
 * (ox at 0x66E6EC + 4k, oy at 0x66E6ED + 4k) for k while the address is below 0x681CB1. The first offset whose cell is on the
 * map (both coordinates below the width, unsigned compare) and has flag bit 0 clear (the flag byte table at 0x681CF0) is the
 * result: *x and *y are set to that cell and the hex distance from (*x, *y) (the input) to it is returned. When no offset
 * qualifies, -1 is returned and the arguments are not changed. */
int32_t S4R_AIMapCell_FindUnflaggedOffset_509370(int32_t *x, int32_t *y)
{
    const uint32_t w = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const int32_t cx = *x;
    const int32_t cy = *y;
    for (uintptr_t offsetAddress = EXE_ADDRESS(0x0066E6ED); offsetAddress < EXE_ADDRESS(0x00681CB1); offsetAddress += 4) {
        const int32_t ox = *reinterpret_cast<const int8_t *>(offsetAddress - 1);
        const int32_t oy = *reinterpret_cast<const int8_t *>(offsetAddress);
        const int32_t x2 = cx + ox;
        const int32_t y2 = cy + oy;
        if (static_cast<uint32_t>(x2) < w && static_cast<uint32_t>(y2) < w) {
            if ((flags[static_cast<uint32_t>(y2) * w + static_cast<uint32_t>(x2)] & 1) == 0) {
                const int32_t dist = S4R_HexDistance(cx - x2, cy - y2);
                *x = x2;
                *y = y2;
                return dist;
            }
        }
    }
    return -1;
}

/* The three wrappers around the cell search 0x51CAE0 (cdecl, five arguments: x, y, radius, kindMask, flagMask). Each takes
 * x, y and the radius, and a player index, and passes the kind mask 0x3C and a flag mask chosen from the player:
 *   0x51D150: flag mask = the dword at 0x807724 + 4*player (the enemy mask of the player);
 *   0x51D180: flag mask = (1 << player) >> 1 (player is the shift count);
 *   0x51D1B0: flag mask = the dword at 0x807700 + 4*player.
 * The wrappers call 0x51CAE0 at its original address, which now routes to S4R_AIMapCell_Search_51CAE0. */
namespace {
using CellSearchFn = int32_t(CC_CDECL *)(int32_t, int32_t, int32_t, int32_t, int32_t);
constexpr uint32_t kCellSearchKindMask = 0x3C;
}

int32_t CC_CDECL S4R_AIMapCell_SearchTable807724_51D150(int32_t x, int32_t y, int32_t radius, uint32_t player)
{
    const int32_t mask = static_cast<int32_t>(game::ai::AIMaskTables::SearchMasks()[player]);
    return S4R_AIMapCell_Search_51CAE0(x, y, radius, kCellSearchKindMask, mask);
}

int32_t CC_CDECL S4R_AIMapCell_SearchShiftedBit_51D180(int32_t x, int32_t y, int32_t radius, uint32_t player)
{
    const int32_t mask = static_cast<int32_t>((1u << (player & 31u)) >> 1);
    return S4R_AIMapCell_Search_51CAE0(x, y, radius, kCellSearchKindMask, mask);
}

int32_t CC_CDECL S4R_AIMapCell_SearchTable807700_51D1B0(int32_t x, int32_t y, int32_t radius, uint32_t player)
{
    const int32_t mask = static_cast<int32_t>(game::ai::AIMaskTables::PlayerMasks()[player]);
    return S4R_AIMapCell_Search_51CAE0(x, y, radius, kCellSearchKindMask, mask);
}

/* 0x51DA40 (cdecl, plain ret; returns 1 when the best id is positive, else 0): the nearest object of the origin cell's kind.
 * It always collects the blocks around (x, y) with the given radius (BlockList::Collect, 0x51C3E0). For each block the sector
 * word at 0x9A4698 + 20 * (by * 64 + bx) starts a chain of objects (the id is the word, the next id is the word at +0x1E).
 * An object counts when its flags have the type 0xC (low nibble) and bit 25, its kind (+0x20 high nibble) passes the mask,
 * and its cell (the packed position at +0x4C) has the same cell record count n as the origin cell. The nearest such object by
 * HexDistance (strictly less wins, first found) is written to out[0] (its id) and out[1] (its distance, 0x4000 when none).
 * This is not the same chain head as 0x51D1E0 (0x9A4690); the table field differs. */
int32_t S4R_AIMapCell_NearestSameCount_51DA40(int32_t *out, int32_t x, int32_t y, int32_t radius, uint32_t mask)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cellWords = game::map::Landscape::Get().TileIds();
    const uint32_t cellWord = cellWords[y * width + x];
    const int32_t originSector = ::game::map::TileRecord::At(cellWord).Sector();

    int32_t bestId = 0;
    int32_t bestDist = 0x4000;
    game::map::BlockList list;
    list.Collect(x, y, radius);
    const int32_t count = static_cast<int32_t>(list.count);
    for (int32_t k = 0; k < count; ++k) {
        const int32_t bx = list.cells[k].x;
        const int32_t by = list.cells[k].y;
        const int32_t sector = by * 64 + bx;
        uint32_t oid = game::map::CellObjectRecord::At(static_cast<uint32_t>(sector)).firstObjectId;
        while (oid != 0) {
            const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[oid];
            if (obj->FlagClass() == game::simulation::ObjectClass::Building && obj->HasFlag(ObjectFlags::Bit25)) {
                const int32_t shift = obj->Player();
                const int32_t bit = (1 << shift) >> 1;
                if ((static_cast<uint32_t>(bit) & mask) != 0) {
                    const game::map::MapPosition pos = static_cast<game::map::MapPosition>(static_cast<const game::simulation::CBuilding *>(obj)->point4C);
                    const int32_t x2 = pos.X();
                    const int32_t y2 = pos.Y();
                    const uint32_t objectCellWord = cellWords[y2 * width + x2];
                    const int32_t objectSector = ::game::map::TileRecord::At(objectCellWord).Sector();
                    if (objectSector == originSector) {
                        const int32_t dist = game::map::HexDistance(x2 - x, y2 - y);
                        if (dist < bestDist) {
                            bestDist = dist;
                            bestId = static_cast<int32_t>(oid);
                        }
                    }
                }
            }
            oid = obj->hdr.nextId;
        }
    }
    out[0] = bestId;
    out[1] = bestDist;
    return bestId > 0 ? 1 : 0;
}

/* 0x51D0F0 and 0x51D120 (cdecl, four arguments): the same wrappers as 0x51D150, with the radius 8 (0x51D0F0) or 4 (0x51D120)
 * instead of 0x3C; the mask is the dword at 0x807724 + 4*a4. They call the original 0x51CAE0. */
int32_t CC_CDECL S4R_AIMapCell_SearchTable807724_Radius8_51D0F0(int32_t x, int32_t y, int32_t radius, uint32_t player)
{
    const int32_t mask = static_cast<int32_t>(game::ai::AIMaskTables::SearchMasks()[player]);
    return S4R_AIMapCell_Search_51CAE0(x, y, radius, 8, mask);
}

int32_t CC_CDECL S4R_AIMapCell_SearchTable807724_Radius4_51D120(int32_t x, int32_t y, int32_t radius, uint32_t player)
{
    const int32_t mask = static_cast<int32_t>(game::ai::AIMaskTables::SearchMasks()[player]);
    return S4R_AIMapCell_Search_51CAE0(x, y, radius, 4, mask);
}

/* 0x508D50 (cdecl, four arguments: the kind, x0, y0 and the ring index; plain ret): the offsets 0..count of the ring (see
 * kRingCountTable) are added to (x0, y0). Each offset that stays on the map (unsigned compare with the width) has the cell's
 * record low word (MapCellRecordLowFromB, which reads table B) compared with the kind; the first match returns its packed
 * position (y << 16 | x), otherwise -1. */
int32_t CC_CDECL S4R_AIMapCell_NearestKind_508D50(int32_t kind, int32_t x0, int32_t y0, uint32_t ring)
{
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(game::ai::kRingCountTable + ring * 4));
    const uint32_t width = game::ai::MapWidthCells();
    const int8_t *offsets = reinterpret_cast<const int8_t *>(game::ai::kRingOffsetTable);
    for (int32_t i = 0; i <= count; ++i) {
        const int32_t x = static_cast<int32_t>(offsets[4 * i]) + x0;
        const int32_t y = static_cast<int32_t>(offsets[4 * i + 1]) + y0;
        if (static_cast<uint32_t>(x) >= width || static_cast<uint32_t>(y) >= width)
            continue;
        const game::map::CellIndex cell(static_cast<uint32_t>(y) * width + static_cast<uint32_t>(x));
        if (static_cast<int32_t>(game::ai::MapCellRecordLowFromB(cell)) == kind)
            return static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x));
    }
    return -1;
}

namespace game::ai {

/* 0x508C90 (cdecl, four arguments: x and y (pointers to the start cell's coordinates, read only), the value and the ring index;
 * ret 0): needs a positive value (signed), else false. The offsets 0..count of the ring (count = the word at 0x66E5BE + 4 * ring)
 * are added to the start; each offset whose x and y are both below the width (unsigned) has its table-A word (the cell's record
 * index) read, and the record's low word (dword at 0x9040FC + 20 * word, masked to 16 bits) compared with the value. The first match
 * returns true. The start's coordinates are not changed. */
bool RingFindsRecordLow(uint32_t *x, uint32_t *y, uint32_t value, uint32_t range)
{
    if (static_cast<int32_t>(value) <= 0)
        return false;
    const int32_t x0 = static_cast<int32_t>(*x);
    const int32_t y0 = static_cast<int32_t>(*y);
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(kRingCountTable + range * 4));
    const uint32_t width = MapWidthCells();
    const int8_t *offsets = reinterpret_cast<const int8_t *>(kRingOffsetTable);
    for (int32_t i = 0; i <= count; ++i) {
        const int32_t cx = static_cast<int32_t>(offsets[4 * i]) + x0;
        const int32_t cy = static_cast<int32_t>(offsets[4 * i + 1]) + y0;
        if (static_cast<uint32_t>(cx) >= width || static_cast<uint32_t>(cy) >= width)
            continue;
        const game::map::CellIndex cell(static_cast<uint32_t>(cy) * width + static_cast<uint32_t>(cx));
        if (MapCellRecordLow(cell) == value)
            return true;
    }
    return false;
}

/* 0x51DF30 (cdecl, four arguments: x, y, the ring index and the player; ret 0; the result is al): false when a cell of the ring that is on
 * the map (both coordinates below the width, unsigned) has an owner (the low nibble of its object record, TileRecord at the cell's word)
 * other than the player and a terrain kind byte (+1 of the cell) above 8 (unsigned); true when no such cell exists. The ring walk is the
 * one of RingFreeOfFlag4. */
bool RingNoForeignOwnerOnHighKind(int32_t x, int32_t y, uint32_t ring, uint32_t player)
{
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(kRingCountTable + ring * 4));
    const uint32_t width = MapWidthCells();
    const uint16_t *words = game::map::CTiling::TileIdGrid(0); /* the tile word per cell */
    const uint8_t *cells = game::map::Landscape::Get().Bytes();
    const int8_t *offsets = reinterpret_cast<const int8_t *>(kRingOffsetTable);
    for (int32_t i = 0; i <= count; ++i) {
        const int32_t cx = static_cast<int32_t>(offsets[4 * i]) + x;
        const int32_t cy = static_cast<int32_t>(offsets[4 * i + 1]) + y;
        if (static_cast<uint32_t>(cx) >= width || static_cast<uint32_t>(cy) >= width)
            continue;
        const uint32_t cell = static_cast<uint32_t>(cy) * width + static_cast<uint32_t>(cx);
        const uint32_t owner = game::map::TileRecord::At(words[cell]).OwningPlayer();
        if (owner != player && cells[4 * cell + 1] > 8)
            return false;
    }
    return true;
}

/* 0x51DFE0 (cdecl, three arguments: x, y and the ring index; ret 0; the result is al): false when a cell of the ring (the offsets
 * 0..count of the ring added to (x, y); count = the word at 0x66E5BE + 4 * ring) that is on the map (both coordinates below the
 * width, unsigned) has flag bit 2 (0x04 of the flag byte table at 0x681CF0); true when no such cell exists. */
bool RingFreeOfFlag4(int32_t x, int32_t y, uint32_t ring)
{
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(kRingCountTable + ring * 4));
    const uint32_t width = MapWidthCells();
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const int8_t *offsets = reinterpret_cast<const int8_t *>(kRingOffsetTable);
    for (int32_t i = 0; i <= count; ++i) {
        const int32_t cx = static_cast<int32_t>(offsets[4 * i]) + x;
        const int32_t cy = static_cast<int32_t>(offsets[4 * i + 1]) + y;
        if (static_cast<uint32_t>(cx) >= width || static_cast<uint32_t>(cy) >= width)
            continue;
        if ((flags[static_cast<uint32_t>(cy) * width + static_cast<uint32_t>(cx)] & 4) != 0)
            return false;
    }
    return true;
}

/* 0x51E070 (cdecl, three arguments: x, y and the ring index; ret 0; the result is al): the same ring walk as RingFreeOfFlag4 but
 * with the test inverted: false when an on-map cell of the ring has flag bit 2 clear; true when every on-map cell has it set. */
bool RingAllFlag4(int32_t x, int32_t y, uint32_t ring)
{
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(kRingCountTable + ring * 4));
    const uint32_t width = MapWidthCells();
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const int8_t *offsets = reinterpret_cast<const int8_t *>(kRingOffsetTable);
    for (int32_t i = 0; i <= count; ++i) {
        const int32_t cx = static_cast<int32_t>(offsets[4 * i]) + x;
        const int32_t cy = static_cast<int32_t>(offsets[4 * i + 1]) + y;
        if (static_cast<uint32_t>(cx) >= width || static_cast<uint32_t>(cy) >= width)
            continue;
        if ((flags[static_cast<uint32_t>(cy) * width + static_cast<uint32_t>(cx)] & 4) == 0)
            return false;
    }
    return true;
}

} /* namespace game::ai */

/* 0x508C90: thunk to game::ai::RingFindsRecordLow (cdecl, four arguments; ret 0) */
uint8_t CC_CDECL S4R_AIMapCell_RingFindsRecordLow_508C90(uint32_t *x, uint32_t *y, uint32_t value, uint32_t range)
{
    const uint8_t r = game::ai::RingFindsRecordLow(x, y, value, range) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51DFE0: thunk to game::ai::RingFreeOfFlag4 (cdecl, three arguments; ret 0; al) */
uint8_t CC_CDECL S4R_AIMapCell_RingFreeOfFlag4_51DFE0(int32_t x, int32_t y, uint32_t ring)
{
    const uint8_t r = game::ai::RingFreeOfFlag4(x, y, ring) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51DF30: thunk to game::ai::RingNoForeignOwnerOnHighKind (cdecl, four arguments; ret 0; al) */
uint8_t CC_CDECL S4R_AIMapCell_NoForeignOwnerOnHighKind_51DF30(int32_t x, int32_t y, uint32_t ring, uint32_t player)
{
    const uint8_t r = game::ai::RingNoForeignOwnerOnHighKind(x, y, ring, player) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51E070: thunk to game::ai::RingAllFlag4 (cdecl, three arguments; ret 0; al) */
uint8_t CC_CDECL S4R_AIMapCell_RingAllFlag4_51E070(int32_t x, int32_t y, uint32_t ring)
{
    const uint8_t r = game::ai::RingAllFlag4(x, y, ring) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x5093F0: thunk to game::ai::FindSectorCell (cdecl, plain ret) */
int32_t CC_CDECL S4R_AIMapCell_FindSectorCell_5093F0(uint32_t *x, uint32_t *y, uint32_t range)
{
    const int32_t result = game::ai::FindSectorCell(x, y, range);
    S4R_NO_TAIL_JUMP();
    return result;
}
