/**
 * @file CObjectList.cpp
 * @brief the ids of the shared object list (CObjectList.hpp)
 * @details
 *   the registration 0x475FE0 (`Register`: serial number at +4 when asked, LastId 0x778A50 and PeakId 0x778A54, the list entry) and the id allocator 0x475F50 (`AllocId`: the first free entry from the last search position; -1 and 0xFFFF as the next search position when there is none; both write a trace entry) and the release 0x4763F0 (`Delete`: the object is deleted, its entry cleared, the search start and LastId lowered). The original's trace lines name its class CMapObjectMgr. Checked: Romans 1 seed trace identical with and without the hooks; 4545 allocations and 664 registrations in a Romans 1 start (temporary counters, removed).
 */
#include "s4.h"
#include "game/CObjectList.hpp"
#include "util/CTraceRing.hpp"

namespace game::simulation {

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
void CObjectList::Register(int id, ObjectBase *obj, bool serial)
{
    if (serial) {
        obj->serial = NextSerial();
        NextSerial() = NextSerial() + 1;
    }
    if (LastId() < id) {
        LastId() = id;
        if (PeakId() < id)
            PeakId() = id;
    }
    entries[id] = obj;
}

/* 0x475F50 (cdecl, no arguments) */
int CObjectList::AllocId()
{
    if (SearchStart() < 0xFFFF) {
        /* the last entry (id 0xFFFF) is never handed out (the original's end address is that entry's) */
        for (int i = SearchStart(); i < static_cast<int>(CAPACITY) - 1; i++) {
            if (entries[i] == nullptr) {
                SearchStart() = i;
                util::STraceEntry *e = TraceNextEntry();
                if (e != 0) {
                    e->format = (const char *)0x0062C998; /* "CMapObjectMgr::GetFreeSlot() : Next free slot %d" */
                    e->a = (unsigned)i;
                }
                return i;
            }
        }
    }
    SearchStart() = 0xFFFF;
    util::STraceEntry *e = TraceNextEntry();
    if (e != 0)
        e->format = (const char *)0x0062C9C8; /* "CMapObjectMgr::GetFreeSlot() : No free slot" */
    return -1;
}

/* 0x4763F0 (ret 4) */
void CObjectList::Delete(int id)
{
    ObjectBase *obj = entries[id];
    if (obj != nullptr)
        reinterpret_cast<void (CC_THISCALL *)(ObjectBase *, unsigned)>(VFUNC(obj, 2))(obj, 1);
    entries[id] = nullptr;
    if (id < SearchStart())
        SearchStart() = id;
    int last = LastId();
    while (last > 0 && entries[last] == nullptr)
        --last;
    LastId() = last;
}

}

/* the hook entries */
void CC_CDECL S4R_CObjectList_Register(int id, game::simulation::ObjectBase *obj, int serial)
{
    game::simulation::CObjectList::Instance().Register(id, obj, serial != 0);
}

int CC_CDECL S4R_CObjectList_AllocId()
{
    return game::simulation::CObjectList::Instance().AllocId();
}

void CC_STDCALL S4R_CObjectList_Delete(int id)
{
    game::simulation::CObjectList::Instance().Delete(id);
}
