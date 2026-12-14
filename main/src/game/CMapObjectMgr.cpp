/**
 * @file CMapObjectMgr.cpp
 * @brief CMapObjectMgr (CMapObjectMgr.hpp): the release path
 * @details
 *   `ReleaseId` (0x455550, Kill of an id without an attacker) and `UnregisterFromLogicUpdate` (0x476940, thiscall, ret 8: the id is erased from the slot's update list, then the object's flag 0x20000000 is cleared). Checked: checkrets 0 mismatches (2179 hooks).
 */

/* game/CMapObjectMgr.cpp - the object manager's calls of the release path (see CMapObjectMgr.hpp). */
#include "msvc6.h"
#include "game/CMapObjectMgr.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

/* 0x455550 */
void CMapObjectMgr::ReleaseId(int id)
{
    Current()->Kill(id, 0);
}

/* 0x476940: the id is searched in the slot's list from begin to end; when it is there, it is erased (the one element,
   0x477A30) and the object's flag 0x20000000 (+0x14) is cleared. The slot must be 0..0x1F. */
void CMapObjectMgr::UnregisterFromLogicUpdate(int slot, int id)
{
    if (slot < 0 || slot >= 0x20)
        return;

    msvc6::DequeRecord<uint16_t> *list = updateLists + slot;
    msvc6::DequeIterator<uint16_t> it = list->begin;
    while (it.cur != list->end.cur) {
        if (static_cast<int>(*it.cur) == id) {
            msvc6::DequeIterator<uint16_t> last = it;
            last.Add(1);
            msvc6::DequeIterator<uint16_t> removed;
            list->Erase(&removed, it, last);
            CObjectList::Instance()[id]->field14 &= ~0x20000000;
            return;
        }
        it.Increment();
    }
}

}

void CC_THISCALL S4R_CMapObjectMgr_ReleaseId(void *unusedEcx, int id)
{
    (void)unusedEcx;
    game::simulation::CMapObjectMgr::ReleaseId(id);
}

void CC_THISCALL S4R_CMapObjectMgr_UnregisterFromLogicUpdate(game::simulation::CMapObjectMgr *self, int slot, int id)
{
    self->UnregisterFromLogicUpdate(slot, id);
}
