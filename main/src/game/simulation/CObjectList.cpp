/**
 * @file CObjectList.cpp
 * @brief the ids of the shared object list (CObjectList.hpp)
 * @details
 *   the registration 0x475FE0 (`Register`: serial number at +4 when asked, LastId 0x778A50 and PeakId 0x778A54, the list entry) and the id allocator 0x475F50 (`AllocId`: the first free entry from the last search position; -1 and 0xFFFF as the next search position when there is none; both write a trace entry) and the release 0x4763F0 (`Delete`: the object is deleted, its entry cleared, the search start and LastId lowered). The original's trace lines name its class CMapObjectMgr. Checked: Romans 1 seed trace identical with and without the hooks; 4545 allocations and 664 registrations in a Romans 1 start (temporary counters, removed).
 */
#include "msvc6.h"
#include "game/simulation/CObjectList.hpp"
#include "util/CTraceRing.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

CObjectList CObjectList::s_instance;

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
                util::STraceEntry *e = util::CTraceRing::Instance().Next();
                if (e != 0) {
                    e->format = "CMapObjectMgr::GetFreeSlot(): New free slot %i"; /* "CMapObjectMgr::GetFreeSlot() : Next free slot %d" */
                    e->a = (unsigned)i;
                }
                return i;
            }
        }
    }
    SearchStart() = 0xFFFF;
    util::STraceEntry *e = util::CTraceRing::Instance().Next();
    if (e != 0)
        e->format = "CMapObjectMgr::GetFreeSlot(): No new free slot"; /* "CMapObjectMgr::GetFreeSlot() : No free slot" */
    return -1;
}

/* 0x4763F0 (ret 4) */
void CObjectList::Delete(int id)
{
    ObjectBase *obj = entries[id];
    if (obj != nullptr)
        obj->CallScalarDeleting(1);
    entries[id] = nullptr;
    if (id < SearchStart())
        SearchStart() = id;
    int last = LastId();
    while (last > 0 && entries[last] == nullptr)
        --last;
    LastId() = last;
}

/* 0x476030 (cdecl, one argument; ret 0). The signed compares: an id of 0 or less, or 0xFFFF or more, does nothing. The serial
   (+4) is tested with bit 0x20000000 (jne skips), then it takes the counter (0x62C97C, NextSerial) and the counter goes up. */
void CObjectList::AssignSerialIfUnmarked(int id)
{
    if (id <= 0 || id >= 0xFFFF)
        return;
    ObjectBase *const obj = Instance()[static_cast<unsigned>(id)];
    if (obj == nullptr)
        return;
    if ((static_cast<uint32_t>(obj->serial) & 0x20000000u) != 0)
        return;
    obj->serial = NextSerial();
    NextSerial() = NextSerial() + 1;
}

/* 0x402D90 (cdecl, one id, plain ret): the id when the object of that id has the kind Building (+0x0A = 8), else 0 */
uint32_t CObjectList::KindEightIdOrZero(uint32_t id)
{
    const ObjectBase *object = Instance()[id];
    if (object == nullptr || object->kind != ObjectKind::Building)
        return 0;
    return id;
}

/* 0x402D70 (cdecl, one id, plain ret): the id when the object of that id has the kind Settler (+0x0A = 1), else 0 */
uint32_t CObjectList::KindOneIdOrZero(uint32_t id)
{
    const ObjectBase *object = Instance()[id];
    if (object == nullptr || object->kind != ObjectKind::Settler)
        return 0;
    return id;
}

/* 0x4B7A00 (cdecl, one id, plain ret): the settler of the id when bit 0x02000000 of field14 (+0x14) is set, else null */
ObjectBase *CObjectList::SettlerWithField14Bit2000000(uint32_t id)
{
    ObjectBase *object = Instance()[id];
    if (object == nullptr || object->kind != ObjectKind::Settler || object->HasNoFlag(ObjectFlags::Bit25))
        return nullptr;
    return object;
}

/* 0x4B7A90 (cdecl, two arguments, plain ret): the building of the id when bit 0x04000000 of field14 is clear and the high
   nibble of playerAndRace (+0x20) is the group; null otherwise */
ObjectBase *CObjectList::BuildingOfGroupWithoutField14Bit4000000(uint32_t id, uint32_t group)
{
    ObjectBase *object = Instance()[id];
    if (object == nullptr || object->kind != ObjectKind::Building || object->HasFlag(ObjectFlags::OutOfAction))
        return nullptr;
    if ((object->Player()) != group)
        return nullptr;
    return object;
}

/* 0x4B7A60 (cdecl, one argument, plain ret): the building of the id when bit 0x04000000 (OutOfAction) of field14 is clear; null
   otherwise. The listing has no owner check (the group test of 0x4B7A90 is not in it). */
ObjectBase *CObjectList::BuildingWithoutField14Bit4000000(uint32_t id)
{
    ObjectBase *object = Instance()[id];
    if (object == nullptr || object->kind != ObjectKind::Building || object->HasFlag(ObjectFlags::OutOfAction))
        return nullptr;
    return object;
}

/* 0x4B7AD0 (cdecl, one argument, plain ret): the object of the id when its kind is 2 or 4 (vehicle kinds) and bit 0x02000000
   (Bit25) of field14 is set; null otherwise */
ObjectBase *CObjectList::VehicleWithField14Bit2000000(uint32_t id)
{
    ObjectBase *object = Instance()[id];
    if (object == nullptr || (object->kind != ObjectKind::Vehicle && object->kind != ObjectKind::VehicleAlt) ||
        object->HasNoFlag(ObjectFlags::Bit25))
        return nullptr;
    return object;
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

uint32_t CC_CDECL S4R_CObjectList_KindEightIdOrZero(uint32_t id)
{
    const uint32_t result = game::simulation::CObjectList::KindEightIdOrZero(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_CObjectList_KindOneIdOrZero(uint32_t id)
{
    const uint32_t result = game::simulation::CObjectList::KindOneIdOrZero(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

game::simulation::ObjectBase *CC_CDECL S4R_CObjectList_SettlerWithField14Bit2000000(uint32_t id)
{
    game::simulation::ObjectBase *const result = game::simulation::CObjectList::SettlerWithField14Bit2000000(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

game::simulation::ObjectBase *CC_CDECL S4R_CObjectList_BuildingOfGroupWithoutField14Bit4000000(uint32_t id, uint32_t group)
{
    game::simulation::ObjectBase *const result = game::simulation::CObjectList::BuildingOfGroupWithoutField14Bit4000000(id, group);
    S4R_NO_TAIL_JUMP();
    return result;
}

game::simulation::ObjectBase *CC_CDECL S4R_CObjectList_BuildingWithoutField14Bit4000000(uint32_t id)
{
    game::simulation::ObjectBase *const result = game::simulation::CObjectList::BuildingWithoutField14Bit4000000(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

game::simulation::ObjectBase *CC_CDECL S4R_CObjectList_VehicleWithField14Bit2000000(uint32_t id)
{
    game::simulation::ObjectBase *const result = game::simulation::CObjectList::VehicleWithField14Bit2000000(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x476030 (see CObjectList::AssignSerialIfUnmarked); eax is not kept (see the header) */
void CC_CDECL S4R_CObjectList_AssignSerialIfUnmarked(int id)
{
    game::simulation::CObjectList::AssignSerialIfUnmarked(id);
    S4R_NO_TAIL_JUMP();
}
