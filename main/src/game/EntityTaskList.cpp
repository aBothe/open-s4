/* game/EntityTaskList.cpp - the EntityTask list functions (EntityTaskList.hpp): insert before a node (0x447470), erase one
   (0x447500) and erase a range (0x4598A0). Rebuilt here; checked by reading the disassembly, checkrets and the romans1 seed
   trace (see the README row). The original's order of the link stores is kept (the insert stores the node's own next last
   when the node has no previous one). */

#include "s4.h"
#include "game/EntityTaskList.hpp"
#include "game/EntityTaskNode.hpp"

namespace game::simulation {

/* 0x5B0242 (cdecl, the size; returns the block: operator new), 0x5AFEF6 (cdecl, the block: operator delete) and 0x413E30
   (cdecl, the destination and the source: EntityTask::Copy) are the original's; they are called at their addresses. */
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

static void CopyTask(void *destination, const void *source)
{
    using CopyFn = void(CC_CDECL *)(void *, const void *);
    reinterpret_cast<CopyFn>(0x00413E30)(destination, source);
}

/* 0x447470 */
EntityTaskNode *InsertTaskBefore(EntityTaskList *self, EntityTaskNode *where, const EntityTask *value)
{
    EntityTaskNode *before = where->prev;
    EntityTaskNode *node = AllocateNode();
    node->next = where;
    node->prev = (before != nullptr) ? before : node;
    where->prev = node;
    node->prev->next = node;
    CopyTask(&node->task, value);
    self->size += 1;
    return node;
}

/* 0x447500, with the unlink and the free shared with the range erase */
static void Unlink(EntityTaskList *self, EntityTaskNode *node)
{
    node->prev->next = node->next;
    node->next->prev = node->prev;
    FreeNode(node);
    self->size -= 1;
}

/* 0x447500 */
EntityTaskNode *EraseTask(EntityTaskList *self, EntityTaskNode *where)
{
    EntityTaskNode *following = where->next;
    Unlink(self, where);
    return following;
}

/* 0x4598A0 */
EntityTaskNode *EraseTaskRange(EntityTaskList *self, EntityTaskNode *first, EntityTaskNode *last)
{
    while (first != last) {
        EntityTaskNode *node = first;
        first = node->next;
        Unlink(self, node);
    }
    return last;
}

} /* namespace game::simulation */

/* hook entry: 0x447470 (thiscall; out, where, value; ret 0xC; returns out) */
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_Insert(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *where, const game::simulation::EntityTask *value)
{
    *out = game::simulation::InsertTaskBefore(self, where, value);
    S4R_NO_TAIL_JUMP();
    return out;
}

/* hook entry: 0x447500 (thiscall; out, where; ret 8; returns out) */
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_EraseOne(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *where)
{
    *out = game::simulation::EraseTask(self, where);
    S4R_NO_TAIL_JUMP();
    return out;
}

/* hook entry: 0x4598A0 (thiscall; out, first, last; ret 0xC; returns out) */
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_EraseRange(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *first, game::simulation::EntityTaskNode *last)
{
    *out = game::simulation::EraseTaskRange(self, first, last);
    S4R_NO_TAIL_JUMP();
    return out;
}
