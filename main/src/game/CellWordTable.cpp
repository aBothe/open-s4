/**
 * @file CellWordTable.cpp
 * @brief S4R_LookupCellWord (0x508E00), see CellWordTable.hpp.
 */
#include "game/simulation/OwnerTables.hpp"
#include "s4.h"
#include "game/CellWordTable.hpp"

namespace {

/* the word tables of the exe (guesses of their use; the values are read as they are) */
uint16_t WordAt(uint32_t offset, uint32_t index) /* a word of the vehicles' owner tables, from a byte offset */
{
    return reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(&game::simulation::OwnerTables::Instance()) + offset)[index];
}

} /* namespace */

uint32_t CC_CDECL S4R_LookupCellWord(uint32_t row, uint32_t col, uint32_t flag)
{
    /* the original: ecx = col + 6 * row; the index I = 3 * ecx */
    uint32_t cell = col + row * 6u;
    uint32_t index = cell * 3u;
    if (flag != 0) {
        /* ecx = 3 * cell + flag, the word of table 0x731F14 */
        return WordAt(0x1Cu, index + flag);
    }
    /* the word of 0x731EF8 at I + 15, plus the word of 0x731F18 at I */
    uint32_t first = WordAt(0x00u, index + 15u);
    uint32_t second = WordAt(0x20u, index);
    return first + second;
}
