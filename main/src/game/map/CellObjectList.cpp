/* game/CellObjectList.cpp - see the header (0x41A690, 0x41A6F0, 0x41AA50, 0x49A9C0, 0x49AA20). */
#include "msvc6.h"
#include "game/map/CellObjectList.hpp"
#include "game/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::map {

namespace {

uint8_t *ObjectAt(uint32_t id)
{
    return reinterpret_cast<uint8_t *>(simulation::CObjectList::Instance()[id]);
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
    const uint16_t *cells = *reinterpret_cast<uint16_t *const *>(0x00681DFC);
    const uint16_t word = cells[cell];
    const uint32_t record = *reinterpret_cast<const uint32_t *>(0x009040FC + 20u * word);
    count = record >> 16;
    if (count == 0)
        return nullptr;
    return *reinterpret_cast<void *const *>(0x007798A4 + 4 * count);
}

}

/* 0x41A690 (thiscall; ret 8) */
void AddToCellList(void *self, uint32_t ignored, uint32_t cell)
{
    (void)ignored;
    uint8_t *obj = static_cast<uint8_t *>(self);
    if (cell == 0)
        cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(self));

    uint32_t count = 0;
    void *table = ListForCell(cell, count);
    if (table == nullptr)
        return;
    const uint32_t id = *reinterpret_cast<uint16_t *>(obj + 0x08);
    const uint32_t index = CallSlot15(self, id);
    CellListInsertHead(table, index, id);
}

/* 0x41A6F0 (thiscall; ret 8) */
void RemoveFromCellList(void *self, uint32_t ignored, uint32_t cell)
{
    (void)ignored;
    uint8_t *obj = static_cast<uint8_t *>(self);
    if (cell == 0)
        cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(self));

    uint32_t count = 0;
    void *table = ListForCell(cell, count);
    if (table == nullptr)
        return;
    const uint32_t id = *reinterpret_cast<uint16_t *>(obj + 0x08);
    const uint32_t index = CallSlot15(self, id);
    CellListRemove(table, index, id);
}

/* 0x41AA50 (thiscall; ret 4) */
void RemoveIfListed(void *self, uint32_t cell)
{
    const uint32_t field14 = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x14);
    if ((field14 & 0x40u) != 0)
        RemoveFromCellList(self, 0xFFFFFFFFu, cell);
}

/* 0x49A9C0 (thiscall on the table; ret 8) */
void CellListInsertHead(void *table, uint32_t index, uint32_t id)
{
    uint8_t *tbl = static_cast<uint8_t *>(table);
    uint8_t *obj = ObjectAt(id);
    *reinterpret_cast<uint16_t *>(obj + 0x28) = 0;

    uint16_t *head = reinterpret_cast<uint16_t *>(tbl + 0x130) + index;
    const uint16_t oldHead = *head;
    if (oldHead != 0)
        *reinterpret_cast<uint16_t *>(ObjectAt(oldHead) + 0x28) = static_cast<uint16_t>(id);
    *reinterpret_cast<uint16_t *>(obj + 0x2A) = oldHead;
    *head = static_cast<uint16_t>(id);

    *reinterpret_cast<uint32_t *>(obj + 0x14) |= 0x40u;
}

/* 0x49AA20 (thiscall on the table; ret 8) */
void CellListRemove(void *table, uint32_t index, uint32_t id)
{
    (void)index;
    uint8_t *tbl = static_cast<uint8_t *>(table);
    uint8_t *obj = ObjectAt(id);
    const uint16_t prev = *reinterpret_cast<uint16_t *>(obj + 0x28);
    const uint16_t next = *reinterpret_cast<uint16_t *>(obj + 0x2A);

    if (prev != 0) {
        *reinterpret_cast<uint16_t *>(ObjectAt(prev) + 0x2A) = next;
    } else {
        void **vtbl = *reinterpret_cast<void ***>(obj);
        const uint32_t slot = ((uint32_t (CC_THISCALL *)(void *))vtbl[15])(obj);
        *(reinterpret_cast<uint16_t *>(tbl + 0x130) + slot) = next;
    }

    if (next != 0)
        *reinterpret_cast<uint16_t *>(ObjectAt(next) + 0x28) = prev;

    *reinterpret_cast<uint32_t *>(obj + 0x14) &= ~0x40u;
    *reinterpret_cast<uint16_t *>(obj + 0x2A) = 0;
    *reinterpret_cast<uint16_t *>(obj + 0x28) = 0;
}

}

CC_THISCALL void S4R_AddToCellList(void *self, uint32_t ignored, uint32_t cell)
{
    game::map::AddToCellList(self, ignored, cell);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_RemoveFromCellList(void *self, uint32_t ignored, uint32_t cell)
{
    game::map::RemoveFromCellList(self, ignored, cell);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_RemoveIfListed(void *self, uint32_t cell)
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
