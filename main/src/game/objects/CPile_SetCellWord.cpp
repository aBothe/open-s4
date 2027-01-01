/**
 * @file CPile_SetCellWord.cpp
 * @brief CPile::SetCellWord (0x401C40), cdecl, two arguments, ret 0; namespace game::simulation.
 */
#include "msvc6.h"
#include "game/objects/CPile.hpp"
#include "game/map/Landscape.hpp"

namespace game::simulation {

/* 0x401C40 (cdecl, two arguments: the cell index, the object id; ret 0): SetCellWord. The id goes to the object store (the pointer at
   0x6829A4, one word per cell). A positive id sets the cell flags with 0x7 (0x681E04) and 0x2 (0x681CF0); otherwise the flags become
   (flags & 0xFA) | 2 and bit 0x2 of 0x681CF0 is cleared. */
void CPile::SetCellWord(unsigned cell, int id)
{
    uint16_t *const store = game::map::Landscape::Get().ObjectStore();
    store[cell] = static_cast<uint16_t>(id);

    uint8_t *const flags = game::map::Landscape::Get().StepFlags();
    uint8_t *const bits2 = game::map::Landscape::Get().CellFlags();
    if (id > 0) {
        flags[cell] = static_cast<uint8_t>(flags[cell] | 0x07);
        bits2[cell] = static_cast<uint8_t>(bits2[cell] | 0x02);
    } else {
        flags[cell] = static_cast<uint8_t>((flags[cell] & 0xFA) | 0x02);
        bits2[cell] = static_cast<uint8_t>(bits2[cell] & 0xFD);
    }
}

} /* namespace game::simulation */

void CC_CDECL S4R_CPile_SetCellWord(unsigned cell, int id)
{
    game::simulation::CPile::SetCellWord(cell, id);
    S4R_NO_TAIL_JUMP();
}
