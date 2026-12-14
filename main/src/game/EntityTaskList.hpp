/* game/EntityTaskList.hpp - the list of EntityTask records: an intrusive doubly linked list of 0x20-byte nodes (next at +0,
   prev at +4, the 0x18-byte task at +8). The list object's size is the dword at +8. The original's functions: insert before a
   node (0x447470, thiscall, three stack arguments: the out node, the node to insert before, the task; ret 0xC; returns the out
   pointer), erase one (0x447500, thiscall, the out node and the node; ret 8; returns the out pointer; the out node is the
   next one) and erase a range (0x4598A0, thiscall, out, first, last; ret 0xC; returns the out pointer; out = last).
   The element copy (EntityTask::Copy, 0x413E30), the allocator (0x5B0242) and the free (0x5AFEF6) are called at their
   addresses. The names are guesses from the use (the list of the settler's tasks in 0x459260). */
#ifndef S4R_ENTITYTASKLIST_HPP
#define S4R_ENTITYTASKLIST_HPP

#include "msvc6.h"
#include "game/EntityTask.hpp"

namespace game::simulation {

struct EntityTaskNode {
    EntityTaskNode *next;   /* +0x00 */
    EntityTaskNode *prev;   /* +0x04 */
    EntityTask task;        /* +0x08 */
};
static_assert(sizeof(EntityTaskNode) == 0x20, "EntityTaskNode is 0x20 bytes");

struct EntityTaskList {
    char head[8];          /* +0x00: the links of the list head (not used by these functions) */
    uint32_t size;         /* +0x08 */
};
static_assert(offsetof(EntityTaskList, size) == 8, "EntityTaskList size at +8");

/* the insert before `where` (where must be a node): the new node takes the task (copied after the links are set) */
EntityTaskNode *InsertTaskBefore(EntityTaskList *self, EntityTaskNode *where, const EntityTask *value);

/* the erase of one node: its neighbours are linked to each other, the node is freed; returns the node after it */
EntityTaskNode *EraseTask(EntityTaskList *self, EntityTaskNode *where);

/* the erase of the nodes from first up to last (not included); returns last */
EntityTaskNode *EraseTaskRange(EntityTaskList *self, EntityTaskNode *first, EntityTaskNode *last);

}

/* hook thunks (dllmain.cpp): each returns the out pointer, as the original leaves it in eax */
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_Insert(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *where, const game::simulation::EntityTask *value);
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_EraseOne(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *where);
game::simulation::EntityTaskNode **CC_THISCALL S4R_EntityTaskList_EraseRange(game::simulation::EntityTaskList *self, game::simulation::EntityTaskNode **out, game::simulation::EntityTaskNode *first, game::simulation::EntityTaskNode *last);

#endif /* S4R_ENTITYTASKLIST_HPP */
