/* game/tasks/TaskEntryList.cpp - a fixed list of 8 entries (4 bytes each: uint16 id, two bytes; count at +0x20). Owner classes not named.
   VisitEntriesSlot20 (0x41BB60, thiscall, one argument; ret 4): slot 20 of each entry object with the argument.
   VisitEntriesSlot17 (0x41BBA0, thiscall, no arguments): slot 17 with (third byte, 0), then ClearEntries.
   ClearEntries (0x41BBF0): the 32 bytes and the count set to 0.
   ReleaseTaskLists (0x41A790, thiscall, no arguments; ret 0; SEH frame not reproduced): a type-9 task (value = owner id) to the
   list at +0x5C, the list cleared, then slot 8 (byte +0x47) and slot 6 (byte +0x46) of the owner at +0x58 with the owner.
   The owner calls are callee-pop thiscalls, as the original emits no cleanup after them and nothing consumes a leftover argument.
   Checked: checkrets 0 mismatches; romans1 identical (6 of 7 lines, 6 compared, 0 different); the all-hooks run exits normally,
   0 access violations; random-map runs through (27 throw lines, 0 access violations). The release may not run in romans1. */
#include "msvc6.h"
#include "game/tasks/CEntityEvent.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"

using game::simulation::CObjectList;
using game::simulation::CPile;

namespace game::tasks {

namespace {

struct Entry {
    uint16_t id;   /* +0 */
    uint8_t  a;    /* +2 */
    uint8_t  b;    /* +3 */
};

struct EntryList {
    Entry    entries[8]; /* +0x00 */
    uint8_t  count;      /* +0x20 */
};
static_assert(sizeof(Entry) == 4, "entries are 4 bytes");

EntryList *AsList(void *p)
{
    return static_cast<EntryList *>(p);
}

}

/* 0x41BB60 (thiscall, one argument; ret 4) */
void VisitEntriesSlot20(void *list, uint32_t arg)
{
    EntryList *l = AsList(list);
    for (uint32_t i = 0; i < l->count; i++) {
        const uint16_t id = l->entries[i].id;
        void *obj = (id != 0) ? CObjectList::Instance()[id] : nullptr;
        if (obj != nullptr) {
            void **vtbl = *reinterpret_cast<void ***>(obj);
            ((void (CC_THISCALL *)(void *, uint32_t))vtbl[20])(obj, arg);
        }
    }
}

/* 0x41BBF0 (no arguments; plain ret): the 32 bytes and the count set to 0 */
void ClearEntries(void *list)
{
    EntryList *l = AsList(list);
    for (int i = 0; i < 8; i++)
        *reinterpret_cast<uint32_t *>(&l->entries[i]) = 0;
    l->count = 0;
}

/* 0x41BBA0 (thiscall, no arguments; ret 0): slot 17 of each entry's object, then the list is cleared */
void VisitEntriesSlot17(void *list)
{
    EntryList *l = AsList(list);
    for (uint32_t i = 0; i < l->count; i++) {
        const uint16_t id = l->entries[i].id;
        void *obj = (id != 0) ? CObjectList::Instance()[id] : nullptr;
        if (obj != nullptr) {
            void **vtbl = *reinterpret_cast<void ***>(obj);
            ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))vtbl[17])(obj, l->entries[i].b, 0u);
        }
    }
    ClearEntries(list);
}

/* 0x41A790 (thiscall, no arguments; ret 0) */
void ReleaseTaskLists(void *self)
{
    CPile *owner = static_cast<CPile *>(self);

    CEntityEvent task{};
    task.vtbl = reinterpret_cast<void *>(0x005C2524);
    task.event = 9;
    task.type = 0;
    task.data0 = static_cast<int>(owner->id);
    task.data1 = 0;
    task.data2 = 0;

    void *list = owner->subRecord;
    VisitEntriesSlot20(list, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task)));
    VisitEntriesSlot17(list);

    void *child = owner->role;
    if (owner->byte47 > 0) {
        owner->byte47 = 0;
        void **vtbl = *reinterpret_cast<void ***>(child);
        ((void (CC_THISCALL *)(void *, void *))vtbl[8])(child, self);
    }
    if (owner->byte46 > 0) {
        owner->byte46 = 0;
        void **vtbl = *reinterpret_cast<void ***>(child);
        ((void (CC_THISCALL *)(void *, void *))vtbl[6])(child, self);
    }
}

}

CC_THISCALL void S4R_VisitEntriesSlot20(void *self, uint32_t arg)
{
    game::tasks::VisitEntriesSlot20(self, arg);
}

CC_THISCALL void S4R_VisitEntriesSlot17(void *self)
{
    game::tasks::VisitEntriesSlot17(self);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_ClearEntries(void *self)
{
    game::tasks::ClearEntries(self);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_ReleaseTaskLists(void *self)
{
    game::tasks::ReleaseTaskLists(self);
    S4R_NO_TAIL_JUMP();
}
