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
#include "game/ai/AICellKinds.hpp"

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

/* 0x508180 (cdecl): the cell record at 0x6829A0 (4 bytes per cell), its kind byte (+1) equal to 0x20 */
uint32_t MapCellKindIs20(uint32_t cell)
{
    const uint8_t *records = *reinterpret_cast<const uint8_t *const *>(0x006829A0);
    return records[cell * 4 + 1] == static_cast<uint8_t>(CellKind::Rock) ? 1 : 0;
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

uint32_t CC_CDECL S4R_AIMapCell_KindIs20(uint32_t cell)
{
    return game::ai::MapCellKindIs20(cell);
}
