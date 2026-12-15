/**
 * @file AIMapCells.cpp
 * @brief the map cell readers of the AI (namespace game::ai)
 * @details
 *   0x5080F0 (cell value, table A), 0x508110 (table B, values of 0x8000 and above read as 0), 0x508140 (the high word of
 *   the record), 0x508160 (the flag bit 0) and 0x508180 (the kind byte is 0x20). Each is a cdecl function of one cell index.
 */

/*
 * AIMapCells.cpp - the readers listed in AIMapCells.hpp. Each one reads a table of the map and returns a word, a bit or a
 * flag. The original code is a leaf with no calls (checked from the disassembly).
 */
#include "s4.h"
#include "game/ai/AIMapCells.hpp"
#include "util/HexDistance.hpp"
#include "game/Landscape.hpp"
#include "game/MapCell.hpp"
#include "game/CellKind.hpp"

namespace game::ai {

namespace {

/* the 20-byte records of the cell values at 0x9040FC */
inline uint32_t RecordDword(uint32_t value)
{
    return *reinterpret_cast<const uint32_t *>(0x009040FC + value * 20);
}

/* table A: a word per cell at the pointer 0x9A4124 */
inline uint32_t TableAWord(uint32_t cell)
{
    const uint16_t *table = *reinterpret_cast<const uint16_t *const *>(0x009A4124);
    return table[cell];
}

/* table B: a word per cell at the pointer 0x9A4128 */
inline uint32_t TableBWord(uint32_t cell)
{
    const uint16_t *table = *reinterpret_cast<const uint16_t *const *>(0x009A4128);
    return table[cell];
}

} /* namespace */

/* 0x5080F0 (cdecl): the low word of the record that table A gives for the cell */
uint32_t MapCellRecordLow(uint32_t cell)
{
    return RecordDword(TableAWord(cell)) & 0xFFFF;
}

/* 0x508140 (cdecl): the high word of the same record */
uint32_t MapCellRecordHigh(uint32_t cell)
{
    return RecordDword(TableAWord(cell)) >> 16;
}

/* 0x508110 (cdecl): the table B word; a word of 0x8000 or more (as the original's signed compare reads it) is 0, then the
   record's low word */
uint32_t MapCellRecordLowFromB(uint32_t cell)
{
    uint32_t value = TableBWord(cell);
    if (value >= 0x8000)
        value = 0;
    return RecordDword(value) & 0xFFFF;
}

/* 0x508160 (cdecl): bit 0 of the cell's flag byte at the pointer 0x681CF0 */
uint32_t MapCellFlagBit0(uint32_t cell)
{
    const uint8_t *flags = *reinterpret_cast<const uint8_t *const *>(0x00681CF0);
    return flags[cell] & 1;
}

/* 0x5080D0 (cdecl): the low nibble of the first dword of the table-A record (the record starts 4 bytes before 0x9040FC) */
uint32_t MapCellRecordNibble(uint32_t cell)
{
    const uint32_t value = TableAWord(cell);
    return *reinterpret_cast<const uint32_t *>(0x009040F8 + value * 20) & 0xF;
}

/* 0x508180 (cdecl): the cell record's kind byte (+1, game::MapCell::kind) equal to the rock kind, 0x20 */
uint32_t MapCellIsRock(uint32_t cell)
{
    return game::Landscape::Get().At(game::CellIndex(cell)).kind == game::CellKind::Rock ? 1 : 0;
}

} /* namespace game::ai */

uint32_t CC_CDECL S4R_AIMapCell_RecordLow(uint32_t cell)
{
    return game::ai::MapCellRecordLow(cell);
}

uint32_t CC_CDECL S4R_AIMapCell_RecordHigh(uint32_t cell)
{
    return game::ai::MapCellRecordHigh(cell);
}

uint32_t CC_CDECL S4R_AIMapCell_RecordLowFromB(uint32_t cell)
{
    return game::ai::MapCellRecordLowFromB(cell);
}

uint32_t CC_CDECL S4R_AIMapCell_FlagBit0(uint32_t cell)
{
    return game::ai::MapCellFlagBit0(cell);
}

uint32_t CC_CDECL S4R_AIMapCell_RecordNibble(uint32_t cell)
{
    return game::ai::MapCellRecordNibble(cell);
}

uint32_t CC_CDECL S4R_AIMapCell_IsRock(uint32_t cell)
{
    return game::ai::MapCellIsRock(cell);
}

/*
 * 0x51C3E0 (thiscall: out in ecx; x, y, radius as stack arguments; ret 0xC). Cells are 16 x 16 blocks; (bx, by) is the
 * block of (x, y) and (ox, oy) the cell's offset in it. The mask has bit 5 + s for the window cell s = 5 * (dy + 2) + (dx + 2):
 * a block that is off the map (or past the map's last block column or row, the map is square) has its bit set before the
 * loop; a block whose nearest point (the offset's side of the block) is beyond radius of (ox, oy) gets its bit set in the
 * loop. Every other window block (within radius, on the map) is appended to the output. The low five bits of the mask are the count.
 */
void CC_THISCALL S4R_AIMapCell_BlockRing(uint32_t *out, int32_t x, int32_t y, int32_t radius)
{
    const int32_t width = *reinterpret_cast<const int32_t *>(0x006829A8);
    const int32_t wb = width >> 4;
    const int32_t bx = x >> 4;
    const int32_t by = y >> 4;
    const int32_t ox = x & 0xF;
    const int32_t oy = y & 0xF;

    uint32_t mask = 0;
    /* column edges: the first block column (and the one before it), and the last two columns */
    if (bx <= 1) {
        mask |= (bx == 1) ? 0x02108420u : 0x06318C60u;
    } else {
        const int32_t edge = wb - 2;
        if (bx == edge)
            mask |= 0x21084200u;
        else if (bx > edge)
            mask |= 0x318C6300u;
    }
    /* row edges, the same way */
    if (by <= 1) {
        mask |= (by == 1) ? 0x000003E0u : 0x00007FE0u;
    } else {
        const int32_t edge = wb - 2;
        if (by == edge)
            mask |= 0x3E000000u;
        else if (by > edge)
            mask |= 0x3FF00000u;
    }

    for (int32_t dy = -2; dy <= 2; ++dy) {
        for (int32_t dx = -2; dx <= 2; ++dx) {
            /* the representative point of the window block: the cell of the offset, or the nearest cell of the block */
            int32_t repX = (dx == 0) ? ox : (dx > 0 ? dx * 16 : dx * 16 + 15);
            int32_t repY = (dy == 0) ? oy : (dy > 0 ? dy * 16 : dy * 16 + 15);
            uint32_t bit = 0x20u << (5 * dy + 12 + dx);
            if (S4R_HexDistance(repX - ox, repY - oy) > radius)
                mask |= bit;
            if ((mask & bit) == 0) {
                uint32_t k = mask & 0x1F;
                out[2 + 2 * k] = static_cast<uint32_t>(bx + dx);
                out[3 + 2 * k] = static_cast<uint32_t>(by + dy);
                mask += 1;
            }
        }
    }

    uint32_t count = mask & 0x1F;
    out[0] = count;
    out[2 + 2 * count] = 0xFFFFFFFFu;
    out[3 + 2 * count] = 0xFFFFFFFFu;
}

