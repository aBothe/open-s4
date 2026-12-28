/**
 * @file CMapObjectMgr.cpp
 * @brief CMapObjectMgr (CMapObjectMgr.hpp): the object manager at 0xA32A2C (the name is in the game's trace lines); the release path
 * @details
 *   `RegisterForLogicUpdate` (0x4767E0, thiscall, ret 8), `ReleaseId` (0x455550, Kill of an id without an attacker) and
 *   `UnregisterFromLogicUpdate` (0x476940, thiscall, ret 8: the id is erased from the slot's update list, then the object's
 *   flag 0x20000000 is cleared). The update lists are deques; their front growth is `DequeRecord::BuyFront` (0x477F00).
 *   Checked: checkrets 0 mismatches.
 */

/* game/simulation/CMapObjectMgr.cpp - the object manager's calls of the release path (see CMapObjectMgr.hpp). */
#include "msvc6.h"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "util/CTraceRing.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

/* 0x4767E0 (thiscall, delta and id; ret 8). The trace texts are the game's (they name the two functions). */
int CMapObjectMgr::RegisterForLogicUpdate(int delta, int id)
{
    if (delta <= 0)
        delta = 1;
    else if (delta >= 0x20)
        delta = 0x1F;
    const int slot = (currentSlot + delta) & 0x1F;

    util::CTraceRing &ring = util::CTraceRing::Instance();
    ObjectBase *object = CObjectList::Instance()[id];
    const unsigned kind = static_cast<uint8_t>(object->kind);
    const unsigned word = object->type;

    /* when the last trace line is the logic update of this id, it is replaced by one that says both */
    const char *format = "RegisterForLogicUpdate(): id %u, type %u / %u, delta ticks %u"; /* "RegisterForLogicUpdate(): id %u, type %u / %u, delta ticks %u" */
    if (ring.next >= 0) {
        const int last = (ring.next - 1) & 0x7FF;
        const util::STraceEntry &entry = ring.entries[last];
        if (entry.format == reinterpret_cast<const char *>(EXE_ADDRESS(0x005CC398)) /* "LogicUpdate(): id %u, type %u / %u" */
            && entry.a == static_cast<unsigned>(id)) {
            ring.next = last;
            format = "LogicUpdate() + RegisterForLogicUpdate(): id %u, type %u / %u, delta ticks %u"; /* "LogicUpdate() + RegisterForLogicUpdate(): ..." */
        }
    }
    if (util::STraceEntry *entry = ring.Next()) {
        entry->format = format;
        entry->a = static_cast<unsigned>(id);
        entry->b = kind;
        entry->c = word;
        entry->d = static_cast<unsigned>(delta);
    }

    /* the slot the object is in, -1 for none */
    const int old = object->LogicUpdateSlot();
    if (old != -1 && old != currentSlot)
        UnregisterFromLogicUpdate(old, id);

    updateLists[slot].PushFront(static_cast<uint16_t>(id));
    object->AddFlag(ObjectFlags::OnUpdateList);
    return slot;
}

/* 0x455550 */
void CMapObjectMgr::ReleaseId(int id)
{
    Current()->Kill(id, 0);
}

/* 0x476940: the id is searched in the slot's list from begin to end; when it is there, it is erased (the one element,
   0x477A30) and the object's flag 0x20000000 (+0x14) is cleared. The slot must be 0..0x1F. */
/* The eax of the original at its ret 8 (see the header): found -> the object pointer CObjectList[id] (table at 0x738A4C);
   not found -> the end cursor of the list (the original compares the begin cursor with it on each step and leaves its value
   in eax). A slot outside 0..0x1F: the original does not write eax, so the value is the caller's entry eax. The one caller
   that reads it (CAnimal::CallObjectUpdateAndGetFlags, 0x413DC6) loads its slot into eax right before the call, so the slot
   is returned; other callers' entry eax is not reproduced. */
uint32_t CMapObjectMgr::UnregisterFromLogicUpdate(int slot, int id)
{
    if (slot < 0 || slot >= 0x20)
        return static_cast<uint32_t>(slot);

    msvc6::DequeRecord<uint16_t> *list = updateLists + slot;
    msvc6::DequeIterator<uint16_t> it = list->begin;
    while (it.cur != list->end.cur) {
        if (static_cast<int>(*it.cur) == id) {
            msvc6::DequeIterator<uint16_t> last = it;
            last.Add(1);
            msvc6::DequeIterator<uint16_t> removed;
            list->Erase(&removed, it, last);
            ObjectBase *object = CObjectList::Instance()[id];
            object->RemoveFlag(ObjectFlags::OnUpdateList);
            return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(object));
        }
        it.Increment();
    }
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list->end.cur));
}

}

int CC_THISCALL S4R_CMapObjectMgr_RegisterForLogicUpdate(game::simulation::CMapObjectMgr *self, int delta, int id)
{
    return self->RegisterForLogicUpdate(delta, id);
}

void CC_THISCALL S4R_CMapObjectMgr_ReleaseId(void *unusedEcx, int id)
{
    (void)unusedEcx;
    game::simulation::CMapObjectMgr::ReleaseId(id);
}

uint32_t CC_THISCALL S4R_CMapObjectMgr_UnregisterFromLogicUpdate(game::simulation::CMapObjectMgr *self, int slot, int id)
{
    const uint32_t eax = self->UnregisterFromLogicUpdate(slot, id);
    S4R_NO_TAIL_JUMP();
    return eax;
}
