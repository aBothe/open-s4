/* game/TaskEntryList.cpp - see the header (0x41BB60, 0x41BBA0, 0x41BBF0, 0x41A790). The owner's slot calls are callee-pop thiscalls
   (the original emits no cleanup after them and nothing consumes a leftover argument there). */
#include "msvc6.h"
#include "game/EntityTask.hpp"
#include "game/TaskEntryList.hpp"

namespace game::simulation {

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

void *ObjectAt(uint32_t id)
{
    return reinterpret_cast<void *const *>(0x00738A4C)[id];
}

}

/* 0x41BB60 (thiscall, one argument; ret 4) */
void VisitEntriesSlot20(void *list, uint32_t arg)
{
    EntryList *l = AsList(list);
    for (uint32_t i = 0; i < l->count; i++) {
        const uint16_t id = l->entries[i].id;
        void *obj = (id != 0) ? ObjectAt(id) : nullptr;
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
        void *obj = (id != 0) ? ObjectAt(id) : nullptr;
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
    uint8_t *owner = static_cast<uint8_t *>(self);

    EntityTask task{};
    task.vtbl = reinterpret_cast<void *>(0x005C2524);
    task.type = 9;
    task.sub = 0;
    task.value = static_cast<int>(*reinterpret_cast<uint16_t *>(owner + 0x08));
    task.pos = 0;
    task.tail = 0;

    void *list = owner + 0x5C;
    VisitEntriesSlot20(list, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task)));
    VisitEntriesSlot17(list);

    void *child = *reinterpret_cast<void **>(owner + 0x58);
    if (owner[0x47] > 0) {
        owner[0x47] = 0;
        void **vtbl = *reinterpret_cast<void ***>(child);
        ((void (CC_THISCALL *)(void *, void *))vtbl[8])(child, self);
    }
    if (owner[0x46] > 0) {
        owner[0x46] = 0;
        void **vtbl = *reinterpret_cast<void ***>(child);
        ((void (CC_THISCALL *)(void *, void *))vtbl[6])(child, self);
    }
}

}

CC_THISCALL void S4R_VisitEntriesSlot20(void *self, uint32_t arg)
{
    game::simulation::VisitEntriesSlot20(self, arg);
}

CC_THISCALL void S4R_VisitEntriesSlot17(void *self)
{
    game::simulation::VisitEntriesSlot17(self);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_ClearEntries(void *self)
{
    game::simulation::ClearEntries(self);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_ReleaseTaskLists(void *self)
{
    game::simulation::ReleaseTaskLists(self);
    S4R_NO_TAIL_JUMP();
}
