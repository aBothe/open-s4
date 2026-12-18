/* game/EntityTaskList.cpp - the task list functions (see EntityTaskList.hpp): the list of CEntityTask records
   (`game::simulation::EntityTaskList`, the size at +8; nodes of 0x20 bytes: next, prev, and the 0x18-byte record at +8).
   `InsertBefore` (0x447470, thiscall, out, where, value; ret 0xC; returns out) links a new node before `where` and copies the record
   with CEntityTask::Copy (0x413E30, rebuilt). The original's order of the link stores is kept (the insert stores the node's own next
   last when the node has no previous one).
   `Erase` (0x447500, thiscall, out, node; ret 8) unlinks and frees the node and returns the next one.
   `EraseRange` (0x4598A0, thiscall, out, first, last; ret 0xC) erases up to last.
   The allocator 0x5B0242 and the free 0x5AFEF6 are called at their addresses. The names are guesses from the use in 0x459260 (the
   settler base). Checked: checkrets 0 mismatches; romans1 identical with the three hooks skipped (6 of 6), and the run with them
   installed goes through; random-map runs through (27 throw lines as before). */

#include "s4.h"
#include "game/EntityTaskList.hpp"
#include "game/EntityTaskNode.hpp"

namespace game::simulation {

/* 0x5B0242 (cdecl, the size; returns the block: operator new) and 0x5AFEF6 (cdecl, the block: operator delete) are the
   original's; they are called at their addresses. */
static EntityTaskNode *AllocateNode()
{
    using AllocFn = void *(CC_CDECL *)(size_t);
    return static_cast<EntityTaskNode *>(reinterpret_cast<AllocFn>(0x005B0242)(sizeof(EntityTaskNode)));
}

static void FreeNode(EntityTaskNode *node)
{
    using FreeFn = void(CC_CDECL *)(void *);
    reinterpret_cast<FreeFn>(0x005AFEF6)(node);
}

/* 0x447470 */
EntityTaskNode *EntityTaskList::InsertBefore(EntityTaskNode *where, const CEntityTask *value)
{
    EntityTaskNode *before = where->prev;
    EntityTaskNode *node = AllocateNode();
    node->next = where;
    node->prev = (before != nullptr) ? before : node;
    where->prev = node;
    node->prev->next = node;
    S4R_CEntityTask_Copy(&node->record, value);
    size += 1;
    return node;
}

/* 0x447500, with the unlink and the free shared with the range erase */
static void Unlink(EntityTaskList &list, EntityTaskNode *node)
{
    node->prev->next = node->next;
    node->next->prev = node->prev;
    FreeNode(node);
    list.size -= 1;
}

/* 0x447500 */
EntityTaskNode *EntityTaskList::Erase(EntityTaskNode *where)
{
    EntityTaskNode *following = where->next;
    Unlink(*this, where);
    return following;
}

/* 0x4598A0 */
EntityTaskNode *EntityTaskList::EraseRange(EntityTaskNode *first, EntityTaskNode *last)
{
    while (first != last) {
        EntityTaskNode *node = first;
        first = node->next;
        Unlink(*this, node);
    }
    return last;
}

} /* namespace game::simulation */

/* hook entry: 0x447470 (thiscall; out, where, value; ret 0xC; returns out) */
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_Insert(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *where, const game::simulation::CEntityTask *value)
{
    *out = self->InsertBefore(where, value);
    S4R_NO_TAIL_JUMP();
    return out;
}

/* hook entry: 0x447500 (thiscall; out, where; ret 8; returns out) */
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_EraseOne(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *where)
{
    *out = self->Erase(where);
    S4R_NO_TAIL_JUMP();
    return out;
}

/* hook entry: 0x4598A0 (thiscall; out, first, last; ret 0xC; returns out) */
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_EraseRange(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *first, game::simulation::EntityTaskNode *last)
{
    *out = self->EraseRange(first, last);
    S4R_NO_TAIL_JUMP();
    return out;
}
