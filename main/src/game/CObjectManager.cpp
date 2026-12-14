/**
 * @file CObjectManager.cpp
 * @brief CObjectManager (guess: the object manager at 0xA32A2C)
 * @details
 *   `src/game/CObjectManager.cpp` (with `CObjectManager.hpp`)
 *   `CObjectManager::ReleaseId` (0x455550, the update of an id with 0) `CObjectManager::RemoveFromTask` (0x476940, thiscall, ret 8: the id is erased from the task's deque list, then the object's flag 0x20000000 is cleared), and `CObjectManager::Update` (0x476070, original: the boundary). Checked: checkrets 0 mismatches (2179 hooks); not yet run in the game.
 */

/* game/CObjectManager.cpp - the object manager's calls of the release path (see CObjectManager.hpp). */
#include "msvc6.h"
#include "game/CObjectManager.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

#define OBJECT_MANAGER_SLOT  ((void **)0x00A32A2C)   /* the pointer to the manager object (s4.h / ObjectBase.cpp) */

void *CObjectManager::Current()
{
    return *OBJECT_MANAGER_SLOT;
}

/* 0x476070: the original (the boundary), called by its address with the manager in ecx */
void CObjectManager::Update(int id, int value)
{
    ((void (CC_THISCALL *)(void *, int, int))0x00476070)(Current(), id, value);
}

/* 0x455550: the update of the id with value 0 */
void CObjectManager::ReleaseId(int id)
{
    Update(id, 0);
}

/* 0x476940: the id is searched in the task's list from begin to end; when it is there, it is erased (the one element,
   0x477A30) and the object's flag 0x20000000 (+0x14) is cleared. The task must be 0..0x1F. */
void CObjectManager::RemoveFromTask(int task, int id)
{
    if (task < 0 || task >= 0x20)
        return;

    msvc6::DequeRecord<uint16_t> *list = taskRecords + task;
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

void CC_THISCALL S4R_CObjectManager_ReleaseId(void *unusedEcx, int id)
{
    (void)unusedEcx;
    game::simulation::CObjectManager::ReleaseId(id);
}

void CC_THISCALL S4R_CObjectManager_RemoveFromTask(game::simulation::CObjectManager *self, int task, int id)
{
    self->RemoveFromTask(task, id);
}
