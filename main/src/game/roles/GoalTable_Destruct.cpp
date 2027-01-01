/* game/roles/GoalTable_Destruct.cpp - the destructor body of the goal table object (0x474150). */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/roles/GoalTable.hpp"
#include "game/tasks/EntityTaskList.hpp"

namespace game {
namespace roles {

namespace {

using game::tasks::EntityTaskList;
using game::tasks::EntityTaskNode;

/* the inline destructor of one list: every node is erased (0x447500), then the same walk runs again on the then empty list
   (its iterator post-increment is 0x419290), the head node and the list object are freed */
void DestroyList(EntityTaskList *&slot)
{
    EntityTaskList *list = slot;
    EntityTaskNode *head = list->sentinel;
    for (EntityTaskNode *node = head->next; node != head;) {
        EntityTaskNode *current = node;
        node = node->next;
        list->Erase(current);
    }
    list = slot; /* read again, as the original does */
    if (list != nullptr) {
        head = list->sentinel;
        for (EntityTaskNode *node = head->next; node != head;) {
            EntityTaskNode *current = node;
            node = node->next;
            list->Erase(current);
        }
        game_delete(list->sentinel);
        list->sentinel = nullptr;
        list->size = 0;
        game_delete(list);
    }
    slot = nullptr;
}

}

/* 0x474150: the rows from 4 down to 0 (row 0 skips all of its own entries there), then row 0. The entries of rows 1 to 4 that
   share a list of row 0 keep their pointer. */
void GoalTable::Destruct()
{
    EntityTaskList **lists = reinterpret_cast<EntityTaskList **>(this);
    for (int row = kRows - 1; row >= 0; --row) {
        for (int column = 0; column < kColumns; ++column) {
            EntityTaskList *&slot = lists[row * kColumns + column];
            if (slot != nullptr && slot != lists[column])
                DestroyList(slot);
        }
    }
    for (int column = 0; column < kColumns; ++column) {
        if (lists[column] != nullptr)
            DestroyList(lists[column]);
    }
}

}
}

void CC_THISCALL S4R_GoalTable_Destruct(game::roles::GoalTable *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}
