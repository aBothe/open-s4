/* game/MapCells.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_MAPCELLS_HPP
#define S4R_MAPCELLS_HPP

#include "msvc6.h"

namespace game::simulation {
/* 0x40fc80: whether the object on a map cell is of type 0x20 with its word at +0x0C in 0xC1..0xD0 (the meaning of the
 * range is not known). The cell's word indexes the object table (0x738A4C); index 0 is no object. */
bool CC_STDCALL S4R_CellObjectInRange(int cell);
}

#endif