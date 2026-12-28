/* game/tasks/TaskEntryList.cpp - the walks and the clear of CTaskEntryList, and the release of a pile's list.
   CTaskEntryList::VisitSlot20 (0x41BB60, thiscall, one argument; ret 4): slot 20 of each entry object with the argument.
   CTaskEntryList::VisitSlot17 (0x41BBA0, thiscall, no arguments): slot 17 with (the flag byte, 0), then Clear.
   CTaskEntryList::Clear (0x41BBF0): the 32 bytes and the count set to 0.
   ReleaseTaskLists (0x41A790, thiscall, no arguments; ret 0; SEH frame not reproduced): a type-9 task (value = owner id) to the
   list at +0x5C, the list cleared, then slot 8 (byte +0x47) and slot 6 (byte +0x46) of the owner at +0x58 with the owner.
   The owner calls are callee-pop thiscalls, as the original emits no cleanup after them and nothing consumes a leftover argument.
   Checked: checkrets 0 mismatches; romans1 identical (6 of 7 lines, 6 compared, 0 different); the all-hooks run exits normally,
   0 access violations; random-map runs through (27 throw lines, 0 access violations). The release may not run in romans1. */
#include "msvc6.h"
#include "game/tasks/CEntityEvent.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/tasks/CTaskEntryList.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"

using game::simulation::CObjectList;
using game::simulation::CPile;

namespace game::tasks {

/* 0x41BB60 (thiscall, one argument; ret 4) */
void CTaskEntryList::VisitSlot20(uint32_t arg)
{
    for (uint32_t i = 0; i < count; i++) {
        const uint16_t id = entries[i].ObjectId();
        void *obj = (id != 0) ? CObjectList::Instance()[id] : nullptr;
        if (obj != nullptr)
            ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(obj, 20))(obj, arg);
    }
}

/* 0x41BBF0 (no arguments; plain ret): the 32 bytes and the count set to 0 */
void CTaskEntryList::Clear()
{
    __builtin_memset(entries, 0, sizeof(entries));
    count = 0;
}

/* 0x41BBA0 (thiscall, no arguments; ret 0): slot 17 of each entry's object, then the list is cleared */
void CTaskEntryList::VisitSlot17()
{
    for (uint32_t i = 0; i < count; i++) {
        const uint16_t id = entries[i].ObjectId();
        void *obj = (id != 0) ? CObjectList::Instance()[id] : nullptr;
        if (obj != nullptr)
            ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))VFUNC(obj, 17))(obj, entries[i].flag, 0u);
    }
    Clear();
}

/* 0x41A790 (thiscall, no arguments; ret 0) */
void ReleaseTaskLists(void *self)
{
    CPile *owner = static_cast<CPile *>(self);

    CEntityEvent task{};
    task.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524));
    task.event = 9;
    task.type = 0;
    task.data0 = static_cast<int>(owner->id);
    task.data1 = 0;
    task.data2 = 0;

    owner->subRecord.VisitSlot20(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task)));
    owner->subRecord.VisitSlot17();

    void *child = owner->role;
    if (owner->reservedRoomCount > 0) {
        owner->reservedRoomCount = 0;
        void **vtbl = *reinterpret_cast<void ***>(child);
        ((void (CC_THISCALL *)(void *, void *))vtbl[8])(child, self);
    }
    if (owner->claimedItemCount > 0) {
        owner->claimedItemCount = 0;
        void **vtbl = *reinterpret_cast<void ***>(child);
        ((void (CC_THISCALL *)(void *, void *))vtbl[6])(child, self);
    }
}

}

CC_THISCALL void S4R_VisitEntriesSlot20(void *self, uint32_t arg)
{
    static_cast<game::tasks::CTaskEntryList *>(self)->VisitSlot20(arg);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_VisitEntriesSlot17(void *self)
{
    static_cast<game::tasks::CTaskEntryList *>(self)->VisitSlot17();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_ClearEntries(void *self)
{
    static_cast<game::tasks::CTaskEntryList *>(self)->Clear();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_ReleaseTaskLists(void *self)
{
    game::tasks::ReleaseTaskLists(self);
    S4R_NO_TAIL_JUMP();
}
