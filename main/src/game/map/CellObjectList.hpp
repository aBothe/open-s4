/* game/CellObjectList.hpp - the per-cell lists of objects (one per owner table, uint16 heads at table +0x130; links +0x28 prev, +0x2A next
   in the object table 0x738A4C). An object in a list has bit 0x40 of field14 set. The cell lists of the table 0x7798A4 are
   selected by the high word of the 20-byte record at 0x9040FC (by the cell word of 0x681DFC); the object's own index in its list
   comes from virtual slot 15 (+0x3C). The owner class and the names are guesses from the behaviour. Thiscall throughout. */
#pragma once

#include "msvc6.h"

namespace game::simulation {
class ObjectBase;
}

namespace game::map {

/* 0x41A690 (thiscall, two stack arguments: an ignored value and the cell; ret 8). A cell of 0 is the object's own cell (CellIndex).
   When the cell's record has a nonzero high word, the object is put at the head of the list chosen by that count. */
void AddToCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell);

/* 0x41A6F0 (thiscall, two stack arguments; ret 8): the same lookup as AddToCellList, but the object is removed from that list. */
void RemoveFromCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell);

/* 0x41AA50 (thiscall, one stack argument: the cell; ret 4): RemoveFromCellList(self, -1, cell) when field14 bit 0x40 is set. */
void RemoveIfListed(game::simulation::ObjectBase *self, uint32_t cell);

/* 0x49A9C0 (thiscall on the list table, two stack arguments: index, id; ret 8): puts the object at the head of table[index] and sets bit 0x40. */
void CellListInsertHead(void *table, uint32_t index, uint32_t id);

/* 0x49AA20 (thiscall on the list table, two stack arguments: an ignored index and the id; ret 8): unlinks the object; when it is the head,
   the head of the list of its slot-15 index takes the next object; clears bit 0x40 and both links. */
void CellListRemove(void *table, uint32_t index, uint32_t id);

}

CC_THISCALL void S4R_AddToCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell);
CC_THISCALL void S4R_RemoveFromCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell);
CC_THISCALL void S4R_RemoveIfListed(game::simulation::ObjectBase *self, uint32_t cell);
CC_THISCALL void S4R_CellListInsertHead(void *table, uint32_t index, uint32_t id);
CC_THISCALL void S4R_CellListRemove(void *table, uint32_t index, uint32_t id);
