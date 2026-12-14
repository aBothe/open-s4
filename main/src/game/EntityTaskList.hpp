/* game/EntityTaskList.hpp - the list of CEntityTask records: an intrusive doubly linked list of 0x20-byte nodes (next at +0,
   prev at +4, the 0x18-byte task at +8). The list object's size is the dword at +8. The original's functions: insert before a
   node (0x447470, thiscall, three stack arguments: the out node, the node to insert before, the task; ret 0xC; returns the out
   pointer), erase one (0x447500, thiscall, the out node and the node; ret 8; returns the out pointer; the out node is the
   next one) and erase a range (0x4598A0, thiscall, out, first, last; ret 0xC; returns the out pointer; out = last).
   The element copy (CEntityTask::Copy, 0x413E30), the allocator (0x5B0242) and the free (0x5AFEF6) are called at their
   addresses. The names are guesses from the use (the list of the settler's tasks in 0x459260). */
#ifndef S4R_ENTITYTASKLIST_HPP
#define S4R_ENTITYTASKLIST_HPP

#include "msvc6.h"
#include "game/CEntityTask.hpp"
#include "game/EntityTaskNode.hpp"

namespace game::simulation {

struct EntityTaskList {
    /* 0x447470 (thiscall: out, where, value; ret 0xC): a new node with a copy of value goes before where (a node or
       the sentinel); returns it */
    EntityTaskNode *InsertBefore(EntityTaskNode *where, const CEntityTask *value);

    /* InsertBefore the sentinel: the new node is the last one (as the settler roles' loaders do) */
    void PushBack(const CEntityTask *value) { InsertBefore(sentinel, value); }

    /* 0x447500 (thiscall: out, where; ret 8): the node is unlinked and freed; returns the node after it */
    EntityTaskNode *Erase(EntityTaskNode *where);

    /* 0x4598A0 (thiscall: out, first, last; ret 0xC): the nodes from first up to last (not included) are erased;
       returns last */
    EntityTaskNode *EraseRange(EntityTaskNode *first, EntityTaskNode *last);

    uint8_t allocator;        /* +0x00: the MSVC6 std::list's allocator, a byte of no use (the original often leaves it
                                 unset, BUGS.md rows 138 and 140) */
    uint8_t pad01[3];
    EntityTaskNode *sentinel; /* +0x04: its head node: next is the first task, prev the last */
    uint32_t size;         /* +0x08 */
};
static_assert(offsetof(EntityTaskList, sentinel) == 4, "EntityTaskList sentinel at +4");
static_assert(offsetof(EntityTaskList, size) == 8, "EntityTaskList size at +8");

}

/* hook thunks (dllmain.cpp): each returns the out pointer, as the original leaves it in eax */
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_Insert(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *where, const game::simulation::CEntityTask *value);
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_EraseOne(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *where);
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_EraseRange(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *first, game::simulation::EntityTaskNode *last);

#endif /* S4R_ENTITYTASKLIST_HPP */
