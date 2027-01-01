/**
 * @file CellWordTable.cpp
 * @brief S4R_LookupCellWord (0x508E00), see CellWordTable.hpp.
 */
#include "game/simulation/OwnerTables.hpp"
#include "msvc6.h"
#include "game/CellWordTable.hpp"

uint32_t CC_CDECL S4R_LookupCellWord(uint32_t row, uint32_t col, uint32_t flag)
{
    /* the original: ecx = col + 6 * row; the index I = 3 * ecx */
    uint32_t cell = col + row * 6u;
    uint32_t index = cell * 3u;
    if (flag != 0) {
        /* ecx = 3 * cell + flag, the word of table 0x731F14 */
        return game::simulation::OwnerTables::Instance().counters[index + flag];
    }
    /* the word of 0x731EF8 at I + 15, plus the word of 0x731F18 at I */
    /* 0x731EF8 + 2 * (I + 15) is counters[I + 1], 0x731F18 + 2 * I is counters[I + 2] */
    uint32_t first = game::simulation::OwnerTables::Instance().counters[index + 1u];
    uint32_t second = game::simulation::OwnerTables::Instance().counters[index + 2u];
    return first + second;
}
