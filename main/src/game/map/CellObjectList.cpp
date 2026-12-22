/* game/map/CellObjectList.cpp - the per-cell object lists (0x41A690, 0x41A6F0, 0x41AA50, 0x49A9C0, 0x49AA20). Owner class not named.
   AddToCellList (0x41A690), RemoveFromCellList (0x41A6F0), RemoveIfListed (0x41AA50, bit 0x40 of field14), CellListInsertHead
   (0x49A9C0) and CellListRemove (0x49AA20). The cell list is chosen by the count in the high word of the cell's 20-byte record
   (table 0x7798A4); the index inside it comes from virtual slot 15 of the object. Slot 15 does NOT pop its id argument (the
   original leaves it on the stack for the next call), so the rebuild pushes and removes it itself in CallSlot15. A first version
   cast slot 15 to a callee-pops thiscall type, which shifted the stack on every call: the map start crashed in the pile release
   (CPileManager::Create, CPile.cpp:96). Found by bisecting the five hook names (IsListed matches whole names).
   Checked after the fix: checkrets 0 mismatches; romans1 identical (6 of 6, hook on vs off); random-map runs through (27 throw
   lines, 0 access violations). */
#include "game/map/TileRecord.hpp"
#include "msvc6.h"
#include "game/map/CellObjectList.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::ObjectFlags;

namespace game::map {

namespace {

/* the list links (+0x28, +0x2A) are MovingEntity's sector list ids */
simulation::MovingEntity *ObjectAt(uint32_t id)
{
    return static_cast<simulation::MovingEntity *>(simulation::CObjectList::Instance()[id]);
}

/* virtual slot 15 of the object, called as the original does: `this` in ecx, the id pushed as the one stack argument. The slot does
   NOT pop that argument (its ret takes nothing), so the caller removes it here (the original leaves it for the next call instead).
   A CC_THISCALL cast would make the callee pop it and shift the stack by 4 bytes on every call (the crash of this unit). */
uint32_t CallSlot15(void *self, uint32_t id)
{
    void *fn = VFUNC(self, 15);
    uint32_t result;
    __asm__ __volatile__("pushl %[id]\n\t"
                         "call *%[fn]\n\t"
                         "addl $4, %%esp"
                         : "=&a"(result), "+c"(self)
                         : [id] "r"(id), [fn] "r"(fn)
                         : "edx", "memory", "cc");
    return result;
}

/* the list table for a cell: the record of the cell word's 20 bytes; a zero count means no list (returns null) */
void *ListForCell(uint32_t cell, uint32_t &count)
{
    const uint16_t *cells = game::map::Landscape::Get().TileIds();
    const uint16_t word = cells[cell];
    count = ::game::map::TileRecord::At(word).EcoSector();
    if (count == 0)
        return nullptr;
    return game::ecosector::CEcoSectorManager::Instance().slots[count];
}

}

/* 0x41A690 (thiscall; ret 8) */
void AddToCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell)
{
    (void)ignored;
    if (cell == 0)
        cell = self->CellIndex();

    uint32_t count = 0;
    void *table = ListForCell(cell, count);
    if (table == nullptr)
        return;
    const uint32_t id = self->id;
    const uint32_t index = CallSlot15(self, id);
    CellListInsertHead(table, index, id);
}

/* 0x41A6F0 (thiscall; ret 8) */
void RemoveFromCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell)
{
    (void)ignored;
    if (cell == 0)
        cell = self->CellIndex();

    uint32_t count = 0;
    void *table = ListForCell(cell, count);
    if (table == nullptr)
        return;
    const uint32_t id = self->id;
    const uint32_t index = CallSlot15(self, id);
    CellListRemove(table, index, id);
}

/* 0x41AA50 (thiscall; ret 4) */
void RemoveIfListed(game::simulation::ObjectBase *self, uint32_t cell)
{
    const ObjectFlags field14 = self->flags;
    if (Any(field14 & ObjectFlags::InCellList))
        RemoveFromCellList(self, 0xFFFFFFFFu, cell);
}

/* 0x49A9C0 (thiscall on the table; ret 8) */
void CellListInsertHead(void *table, uint32_t index, uint32_t id)
{
    uint8_t *tbl = static_cast<uint8_t *>(table);
    simulation::MovingEntity *obj = ObjectAt(id);
    obj->previousListId = 0;

    uint16_t *head = reinterpret_cast<uint16_t *>(tbl + 0x130) + index;
    const uint16_t oldHead = *head;
    if (oldHead != 0)
        ObjectAt(oldHead)->previousListId = static_cast<uint16_t>(id);
    obj->nextListId = oldHead;
    *head = static_cast<uint16_t>(id);

    obj->AddFlag(ObjectFlags::InCellList);
}

/* 0x49AA20 (thiscall on the table; ret 8) */
void CellListRemove(void *table, uint32_t index, uint32_t id)
{
    (void)index;
    uint8_t *tbl = static_cast<uint8_t *>(table);
    simulation::MovingEntity *obj = ObjectAt(id);
    const uint16_t prev = obj->previousListId;
    const uint16_t next = obj->nextListId;

    if (prev != 0) {
        ObjectAt(prev)->nextListId = next;
    } else {
        void **vtbl = static_cast<void **>(obj->vtbl);
        const uint32_t slot = ((uint32_t (CC_THISCALL *)(void *))vtbl[15])(obj);
        *(reinterpret_cast<uint16_t *>(tbl + 0x130) + slot) = next;
    }

    if (next != 0)
        ObjectAt(next)->previousListId = prev;

    obj->RemoveFlag(ObjectFlags::InCellList);
    obj->nextListId = 0;
    obj->previousListId = 0;
}

}

CC_THISCALL void S4R_AddToCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell)
{
    game::map::AddToCellList(self, ignored, cell);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_RemoveFromCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell)
{
    game::map::RemoveFromCellList(self, ignored, cell);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_RemoveIfListed(game::simulation::ObjectBase *self, uint32_t cell)
{
    game::map::RemoveIfListed(self, cell);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CellListInsertHead(void *table, uint32_t index, uint32_t id)
{
    game::map::CellListInsertHead(table, index, id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CellListRemove(void *table, uint32_t index, uint32_t id)
{
    game::map::CellListRemove(table, index, id);
    S4R_NO_TAIL_JUMP();
}
