/* game/map/CellObjectRecord.hpp - CellObjectRecord (the name is a guess from the readers): one 20-byte entry per cell of the 64-wide
   grid at 0x9A4698 (index = (y << 6) + x, or by * 64 + bx for a 16x16 block). Its first word is the id of the first object of the
   cell's chain; each object's next id is its nextId (+0x1E) and the chain is looked up in CObjectList.
   Overlap (not settled): the walkers read the same memory as game::movement::WalkCellList entries (0x9A4690, 4 bytes each, 5 per cell),
   so this word is entry 2's head there; the field at +6 is read as a count by CAnimalManager_Update (the walkers' group 3 count).
   Namespace game::map. */
#ifndef S4R_GAME_MAP_CELLOBJECTRECORD_HPP
#define S4R_GAME_MAP_CELLOBJECTRECORD_HPP

#include "game/movement/WalkTables.hpp"
#include "game/movement/WalkCellList.hpp"
#include <stdint.h>
#include <stddef.h>

namespace game::map {

struct CellObjectRecord {
    /* the table at 0x9A4698: the entry of one cell (20 bytes; the cell index times 20) */
    static CellObjectRecord &At(uint32_t index) { return reinterpret_cast<CellObjectRecord *>(&::game::movement::WalkTables::CellLists()[2])[index]; }

    uint16_t firstObjectId;   /* +0x00: the first object id of the cell's chain; 0 when none */
    uint8_t  pad02[4];        /* +0x02 */
    uint16_t count06;         /* +0x06: read as a count by CAnimalManager_Update (name is a guess) */
    uint8_t  pad08[12];       /* +0x08 */
};

static_assert(sizeof(CellObjectRecord) == 0x14, "CellObjectRecord size");
static_assert(offsetof(CellObjectRecord, firstObjectId) == 0x00, "firstObjectId");
static_assert(offsetof(CellObjectRecord, count06) == 0x06, "count06");

} /* namespace game::map */

#endif
