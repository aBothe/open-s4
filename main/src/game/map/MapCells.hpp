/* game/map/MapCells.hpp - queries of the map cells, part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_MAPCELLS_HPP
#define S4R_MAPCELLS_HPP

#include "msvc6.h"
#include "game/map/CellIndex.hpp"

namespace game::simulation {
class ObjectBase;
}

namespace game::map {

/* the object on a cell: the cell's id in the object store (Landscape::ObjectStore) indexes the object table (CObjectList).
   Returns null when the cell has no object (id 0). */
simulation::ObjectBase *ObjectOnCell(CellIndex cell);

/* 0x40fc80: whether the object on a map cell is a deco object (kind DecoObject, 0x20) with its word at +0x0C in 0xC1..0xD0
 * (the meaning of the range is not known). */
bool CC_STDCALL S4R_CellObjectInRange(int cell);

}

#endif
