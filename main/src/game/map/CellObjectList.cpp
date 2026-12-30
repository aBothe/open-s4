/* game/map/CellObjectList.cpp - the per-cell object lists (0x41A690, 0x41A6F0, 0x41AA50, 0x49A9C0, 0x49AA20). Owner class not named.
   AddToCellList (0x41A690), RemoveFromCellList (0x41A6F0), RemoveIfListed (0x41AA50, bit 0x40 of field14), CellListInsertHead
   (0x49A9C0) and CellListRemove (0x49AA20). The cell list is chosen by the count in the high word of the cell's 20-byte record
   (table 0x7798A4); the index inside it comes from virtual slot 15 of the object
   (EntitySlot15, which takes no argument; the original pushes the id and the slot does not read or pop it). */
#include "game/map/TileRecord.hpp"
#include "msvc6.h"
#include "game/map/CellObjectList.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::ObjectFlags;

namespace game::map {

namespace {

/* the list links (+0x28, +0x2A) are MovingEntity's sector list ids */
simulation::MovingEntity *ObjectAt(uint32_t id)
{
    return static_cast<simulation::MovingEntity *>(simulation::CObjectList::Instance()[id]);
}

/* the eco sector of the cell's tile, whose words130 are the list heads; eco sector 0 means no list (returns null) */
game::ecosector::CEcoSector *ListForCell(uint32_t cell, uint32_t &count)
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
    game::ecosector::CEcoSector *table = ListForCell(cell, count);
    if (table == nullptr)
        return;
    const uint32_t id = self->id;
    const uint32_t index = self->EntitySlot15();
    CellListInsertHead(table, index, id);
}

/* 0x41A6F0 (thiscall; ret 8) */
void RemoveFromCellList(game::simulation::ObjectBase *self, uint32_t ignored, uint32_t cell)
{
    (void)ignored;
    if (cell == 0)
        cell = self->CellIndex();

    uint32_t count = 0;
    game::ecosector::CEcoSector *table = ListForCell(cell, count);
    if (table == nullptr)
        return;
    const uint32_t id = self->id;
    const uint32_t index = self->EntitySlot15();
    CellListRemove(table, index, id);
}

/* 0x41AA50 (thiscall; ret 4) */
void RemoveIfListed(game::simulation::ObjectBase *self, uint32_t cell)
{
    if (self->HasFlag(ObjectFlags::InCellList))
        RemoveFromCellList(self, 0xFFFFFFFFu, cell);
}

/* 0x49A9C0 (thiscall on the table; ret 8) */
void CellListInsertHead(void *table, uint32_t index, uint32_t id)
{
    game::ecosector::CEcoSector *const sector = static_cast<game::ecosector::CEcoSector *>(table);
    simulation::MovingEntity *obj = ObjectAt(id);
    obj->previousListId = 0;

    uint16_t *head = &sector->words130[index];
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
    game::ecosector::CEcoSector *const sector = static_cast<game::ecosector::CEcoSector *>(table);
    simulation::MovingEntity *obj = ObjectAt(id);
    const uint16_t prev = obj->previousListId;
    const uint16_t next = obj->nextListId;

    if (prev != 0) {
        ObjectAt(prev)->nextListId = next;
    } else {
        const uint32_t slot = obj->EntitySlot15();
        sector->words130[slot] = next;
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
