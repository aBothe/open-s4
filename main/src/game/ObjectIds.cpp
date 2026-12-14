/**
 * @file ObjectIds.cpp
 * @brief the ids of the shared object list (CObjectList, 0x738A4C)
 * @details
 *   the registration 0x475FE0 (`RegisterObject`: serial number at +4 when asked, the highest ids at 0x778A50 and 0x778A54, the list entry) and the id allocator 0x475F50 (`AllocObjectId`: the first free slot from the last search position; -1 and 0xFFFF as the next search position when there is none; both write a trace entry), and `FlyingEntityOfId` 0x46F3D0 (stdcall, one argument, ret 4: the object of the id when its `kind` is `ObjectKind::FlyingEntity`, else null; used by the logic step of CSlaveRole 0x45A600). Checked: Romans 1 seed trace identical with and without the hooks; 4545 allocations and 664 registrations in a Romans 1 start (temporary counters, removed); stack check 2171 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, 0 non-probe exceptions. FlyingEntityOfId did not log in that save: verified by the stack check and by reading only. `ReleaseObjectInCell` 0x45B000 (stdcall, one argument, ret 4; a guess of its job: sets flag 0x100 at +0x14 when the flag 0x8000 is clear and the cell word is the object's id, then `CObjectManager::Update(id, 0)`; callers 0x45A7EA in the logic step of CSlaveRole and 0x45ACBD). Checked: stack check 2172 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, 0 non-probe exceptions; not logged in that save, verified by stack check and reading only.
 */

/*
 * ObjectIds.cpp - the ids of the shared object list (ObjectIds.hpp): the registration 0x475FE0 and the id allocator 0x475F50.
 */
#include "s4.h"
#include "game/ObjectIds.hpp"
#include "game/CObjectList.hpp"
#include "game/CObjectManager.hpp"
#include "util/CTraceRing.hpp"
#include "game/objects/ObjectKind.hpp"

namespace game::simulation {

#define OBJ_SERIAL      (*(int *)0x0062C97C)
#define OBJ_SEARCH      (*(int *)0x0062C978)
#define OBJ_MAX_ID      (*(int *)0x00778A50)
#define OBJ_MAX_ID2     (*(int *)0x00778A54)
#define TRACE_RING_PTR  (*(util::CTraceRing **)0x0065D588)

/* the next trace entry, NULL when tracing is off (the same as CGameRun's helper) */
static util::STraceEntry *TraceNextEntry()
{
    util::CTraceRing *ring = TRACE_RING_PTR;
    int i = ring->next;
    if (i < 0)
        return 0;
    ring->next = (i + 1) & 0x7FF;
    return &ring->entries[i];
}

/* 0x475FE0 (cdecl, three arguments) */
void RegisterObject(int id, void *obj, bool serial)
{
    if (serial) {
        ((int *)obj)[1] = OBJ_SERIAL; /* +4 */
        OBJ_SERIAL = OBJ_SERIAL + 1;
    }
    if (OBJ_MAX_ID < id) {
        OBJ_MAX_ID = id;
        OBJ_MAX_ID2 = id;   /* 0x475FFA-0x476021: stored unconditionally (the original compares with the old max) */
    }
    CObjectList::Instance()[id] = static_cast<ObjectBase *>(obj);
}

/* 0x46F3D0 (one argument: the id; ret 4). The object of the table at the id, when its kind byte (+0x0A) is FlyingEntity */
ObjectBase *FlyingEntityOfId(int id)
{
    ObjectBase *obj = CObjectList::Instance()[id];
    if (obj != nullptr && obj->kind == ObjectKind::FlyingEntity)
        return obj;
    return nullptr;
}

/* 0x45B000 (stdcall, one argument; ret 4). The cell word of the object's cell is GAME_VAR at 0x681E08 (one word per cell) */
void ReleaseObjectInCell(ObjectBase *obj)
{
    if ((obj->field14 & 0x8000) == 0) {
        unsigned cell = obj->CellIndex();
        if (GAME_VAR(uint16_t *, 0x00681E08)[cell] == obj->id)
            obj->field14 |= 0x100;
    }
    game::simulation::CObjectManager::Update(obj->id, 0);
}

/* 0x475F50 (cdecl, no arguments) */
int AllocObjectId()
{
    if (OBJ_SEARCH < 0xFFFF) {
        /* the last entry (id 0xFFFF) is never handed out (the original's end address is that entry's) */
        for (int i = OBJ_SEARCH; i < static_cast<int>(CObjectList::CAPACITY) - 1; i++) {
            if (CObjectList::Instance()[i] == nullptr) {
                OBJ_SEARCH = i;
                util::STraceEntry *e = TraceNextEntry();
                if (e != 0) {
                    e->format = (const char *)0x0062C998; /* "CMapObjectMgr::GetFreeSlot() : Next free slot %d" */
                    e->a = (unsigned)i;
                }
                return i;
            }
        }
    }
    OBJ_SEARCH = 0xFFFF;
    util::STraceEntry *e = TraceNextEntry();
    if (e != 0)
        e->format = (const char *)0x0062C9C8; /* "CMapObjectMgr::GetFreeSlot() : No free slot" */
    return -1;
}

}

/* the hook entries */
void CC_CDECL S4R_RegisterObject(int id, void *obj, int serial) { game::simulation::RegisterObject(id, obj, serial != 0); }
int CC_CDECL S4R_AllocObjectId() { return game::simulation::AllocObjectId(); }
void *CC_STDCALL S4R_FlyingEntityOfId(int id) { return game::simulation::FlyingEntityOfId(id); }
void CC_STDCALL S4R_ReleaseObjectInCell(game::simulation::ObjectBase *obj) { game::simulation::ReleaseObjectInCell(obj); }
