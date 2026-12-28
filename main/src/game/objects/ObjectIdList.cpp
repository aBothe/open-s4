/**
 * @file ObjectIdList.cpp
 * @brief ObjectIdList
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/objects/ObjectIdList.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/persistence/EntityLoad.hpp"

namespace game::simulation {

/* 0x47A340 (thiscall, one argument: the stream; ret 4; returns this): see the header. The EH frame (handler 0x5B4938) has no
   catch block and is not reproduced. The erase loop runs on the list that was just made empty, so it never takes a step; it
   is kept (0x47A550 steps the iterator, 0x420500 erases one node). */
ObjectIdList *ObjectIdList::Load(msvc6::IStream &stream)
{
    using AllocFn = void *(CC_CDECL *)(uint32_t);
    AllocFn const alloc = reinterpret_cast<AllocFn>(static_cast<uintptr_t>(EXE_ADDRESS(0x005B0242u)));

    *reinterpret_cast<uint8_t *>(&unused0) = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&stream));
    Node *const head = static_cast<Node *>(alloc(12u));
    head->next = head;
    head->prev = head;
    sentinel = head;
    count = 0;

    /* The original's clear loop (0x47A381..0x47A3B1: pop front with 0x47A550, then 0x420500(this, &out, node)) is
       not run: right after the allocation head->next == head (stored at 0x47A376), so the loop test is false at once.
       The loop and its helpers are left out; the listing's loop never changes the list in this function. */

    unsigned version = 0;
    stream >> &version;
    if (version != 1) {
        game::persistence::ThrowInvalidEntityVersion();
    }
    unsigned total = 0;
    stream >> &total;
    uint16_t value = 0;
    for (unsigned index = 0; index < total; index++) {
        stream >> &value;
        Node *const end = sentinel;
        Node *const tail = end->prev;
        Node *const node = static_cast<Node *>(alloc(12u));
        node->next = (end != nullptr) ? end : node;
        node->prev = (tail != nullptr) ? tail : node;
        end->prev = node;
        node->prev->next = node;
        node->id = value;
        count = count + 1;
    }
    return this;
}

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
            reinterpret_cast<FreeFn>(static_cast<uintptr_t>(EXE_ADDRESS(0x005AFEF6u)))(node);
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

/* 0x47A0E0 (thiscall, two stack arguments: the value, then the id; ret 8): the node is allocated (0x5B0242, cdecl, 12 bytes) and
   linked at the tail; the id goes into its word +8; the count goes up. The object of the id then gets virtual slot 17 with
   (0, value): the value is the last push, so it is the second argument. The original links the node with the sentinel and the old tail; a null link points at the node itself. */
void ObjectIdList::AppendIdAndNotify(uint32_t value, uint32_t id)
{
    using AllocFn = void *(CC_CDECL *)(uint32_t);
    Node *const head = sentinel;
    Node *const tail = head->prev;
    Node *const node = static_cast<Node *>(reinterpret_cast<AllocFn>(static_cast<uintptr_t>(EXE_ADDRESS(0x005B0242u)))(12u));
    node->next = head;
    node->prev = (tail != nullptr) ? tail : node;
    head->prev = node;
    node->prev->next = node;
    node->id = static_cast<uint16_t>(id);
    count = count + 1;
    ObjectBase *const obj = CObjectList::Instance()[id];
    void *const *const vtable = *reinterpret_cast<void *const *const *>(obj);
    using NotifyFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t);
    reinterpret_cast<NotifyFn>(vtable[17])(obj, 0u, value);
}

/* 0x47A270 (thiscall, two stack arguments: the value, then the filter; ret 8): the filter's slot 0 gets (filter, object) and
   returns a flag (al); when the flag is set, the object's slot 20 gets the value. The walk is the same as NotifyEach's. */
void ObjectIdList::NotifyWhere(uint32_t value, void *filter)
{
    Node *const head = sentinel;
    Node *node = head->next;
    while (node != head) {
        ObjectBase *const obj = CObjectList::Instance()[node->id];
        void *const *const filterVtable = *reinterpret_cast<void *const *const *>(filter);
        using TestFn = bool(CC_THISCALL *)(void *, void *);
        if (reinterpret_cast<TestFn>(filterVtable[0])(filter, obj)) {
            void *const *const vtable = *reinterpret_cast<void *const *const *>(obj);
            using NotifyFn = void(CC_THISCALL *)(void *, uint32_t);
            reinterpret_cast<NotifyFn>(vtable[20])(obj, value);
        }
        node = node->next;
    }
}

/* 0x47A1D0 (thiscall, no arguments; ret 0): see the header. The next node is read after the virtual call, as the original does. */
void ObjectIdList::RemoveNotPilesAndNotify()
{
    using FreeFn = void(CC_CDECL *)(void *);
    Node *node = sentinel->next;
    while (node != sentinel) {
        ObjectBase *obj = nullptr;
        if (node->id != 0) {
            obj = CObjectList::Instance()[node->id];
        }
        if (obj != nullptr && obj->kind != ObjectKind::Pile) {
            void *const *const vtable = *reinterpret_cast<void *const *const *>(obj);
            using NotifyFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t);
            reinterpret_cast<NotifyFn>(vtable[17])(obj, 0u, 0u);
            Node *const next = node->next;
            node->prev->next = node->next;
            node->next->prev = node->prev;
            reinterpret_cast<FreeFn>(static_cast<uintptr_t>(EXE_ADDRESS(0x005AFEF6u)))(node);
            count = count - 1;
            node = next;
        } else {
            node = node->next;
        }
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

void CC_THISCALL S4R_ObjectIdList_AppendIdAndNotify(game::simulation::ObjectIdList *self, uint32_t value, uint32_t id)
{
    self->AppendIdAndNotify(value, id);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_ObjectIdList_NotifyWhere(game::simulation::ObjectIdList *self, uint32_t value, void *filter)
{
    self->NotifyWhere(value, filter);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_ObjectIdList_RemoveNotPilesAndNotify(game::simulation::ObjectIdList *self)
{
    self->RemoveNotPilesAndNotify();
    S4R_NO_TAIL_JUMP();
}

game::simulation::ObjectIdList *CC_THISCALL S4R_ObjectIdList_Load(game::simulation::ObjectIdList *self, void *stream)
{
    game::simulation::ObjectIdList *const result = self->Load(*static_cast<msvc6::IStream *>(stream));
    S4R_NO_TAIL_JUMP();
    return result;
}
