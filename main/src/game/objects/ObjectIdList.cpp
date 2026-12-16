/**
 * @file ObjectIdList.cpp
 * @brief ObjectIdList
 */

#include "s4.h"
#include "game/objects/ObjectIdList.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

/* 0x47A2F0 (thiscall, one argument: the id; ret 4): the list is walked from the first node until the sentinel is reached. The
   first node with the id is unlinked and freed with 0x5AFEF6 (cdecl, the node as its argument), and the count goes down by one.
   The result is always true, whether or not the id was found. */
bool ObjectIdList::RemoveId(uint32_t id)
{
    using FreeFn = void(CC_CDECL *)(void *);

    Node *const head = sentinel;
    Node *node = head->next;
    if (node == head) {
        return true;
    }
    do {
        if (static_cast<uint32_t>(node->id) == id) {
            node->prev->next = node->next;
            node->next->prev = node->prev;
            reinterpret_cast<FreeFn>(static_cast<uintptr_t>(0x005AFEF6u))(node);
            count = count - 1;
            return true;
        }
        node = node->next;
    } while (node != head);
    return true;
}

/* 0x47A140 (thiscall, one argument: the id; ret 4): the id leaves the list first (RemoveId), then the object of the id gets virtual
   slot 17 with two zero arguments. The original does this for every id, found or not; the object entry is read the same way. */
void ObjectIdList::RemoveIdAndNotify(uint32_t id)
{
    RemoveId(id);
    ObjectBase *const obj = CObjectList::Instance()[id];
    void *const *const vtable = *reinterpret_cast<void *const *const *>(obj);
    using NotifyFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t);
    reinterpret_cast<NotifyFn>(vtable[17])(obj, 0u, 0u);
}

/* 0x47A240 (thiscall, one argument: the value; ret 4): every node's object gets virtual slot 20 with the value. The walk starts
   at the first node and ends at the sentinel, as in RemoveId. */
void ObjectIdList::NotifyEach(uint32_t arg)
{
    Node *const head = sentinel;
    Node *node = head->next;
    while (node != head) {
        ObjectBase *const obj = CObjectList::Instance()[node->id];
        void *const *const vtable = *reinterpret_cast<void *const *const *>(obj);
        using NotifyFn = void(CC_THISCALL *)(void *, uint32_t);
        reinterpret_cast<NotifyFn>(vtable[20])(obj, arg);
        node = node->next;
    }
}

}

bool CC_THISCALL S4R_ObjectIdList_RemoveId(game::simulation::ObjectIdList *self, uint32_t id)
{
    auto result = self->RemoveId(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_ObjectIdList_RemoveIdAndNotify(game::simulation::ObjectIdList *self, uint32_t id)
{
    self->RemoveIdAndNotify(id);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_ObjectIdList_NotifyEach(game::simulation::ObjectIdList *self, uint32_t arg)
{
    self->NotifyEach(arg);
    S4R_NO_TAIL_JUMP();
}
