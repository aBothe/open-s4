/**
 * @file CAIScheduler.cpp
 * @brief CAIScheduler
 * @details
 *   `src/game/ai/CAIScheduler.cpp` (with `CAIScheduler.hpp`)
 *   the scheduler (vtable 0x5F59A8): an agent with its child list (+0x24 count, +0x28 head; the scheduler object of CAIMain at +0x30). Rebuilt: the list helpers Detach (0x5032E0: unlinks the agent when it is on this list), Unlink (0x503300), InsertSorted (0x503280: ordered by the key at +4, then the key at +0x10) and SetKey (0x503370: moves an agent when its key changes). Still original, the boundary: the constructor 0x5031B0 (calls the agent constructor 0x5030A0, then stores 0x5F59A8), Init 0x503240 (ret 0x10), the deleting destructor 0x5031D0 and the body 0x5031F0 (which calls ClearChildren 0x503350), ClearChildren 0x503350, and the tick (slot 1) 0x5033A0. Checked (2026-12-10): the Romans 1 seed trace identical with the ten hooks left out (7 of 7 lines); a mutation of InsertSorted (the list head skipped for the insert) changed all 7 seed lines, so the seed trace sees the list order; in game, Romans 1 and the random map run with 1145 of 1145 installed and no exception line.
 */

/*
 * CAIScheduler.cpp - the list helpers of CAIScheduler (CAIScheduler.hpp): the child list of the scheduler, ordered by
 * key1 then key2. Rebuilt: Detach (0x5032E0, ret 4), Unlink (0x503300, ret 4), InsertSorted (0x503280, ret 4) and
 * SetKey (0x503370, ret 8). The scheduler's constructor, Init, destructors, ClearChildren and tick are original.
 */
#include "s4.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIScheduler.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIScheduler;

namespace game::ai::agents {
/* 0x5032E0 (ret 4): Detach. Unlinks the node when it is on this scheduler's list (node->parent == this). */
void CAIScheduler::Detach(CAIAgent *node)
{
    if (node->parent == this)
        Unlink(node);
}

/* 0x503300 (ret 4): Unlink. Takes the node out of the list (its previous agent, or the head, and its next agent point
   past it), clears its links and its parent, and decrements the count. */
void CAIScheduler::Unlink(CAIAgent *node)
{
    CAIAgent *prev = node->prev;
    CAIAgent *next = node->next;
    if (prev)
        prev->next = next;
    else
        this->head = next;
    if (next)
        next->prev = prev;
    node->prev = nullptr;
    node->next = nullptr;
    node->parent = nullptr;
    this->count--;
}

/* 0x503280 (ret 4): InsertSorted. Walks the list from the head while the node is not before the current agent: it
   passes an agent when the node's key1 is greater, or equal with the node's key2 below the agent's key2 (unsigned
   compares, as the original's jb / jae). Then it links the node before the stopping agent (or at the end), sets its
   parent and increments the count. */
void CAIScheduler::InsertSorted(CAIAgent *node)
{
    uint32_t key1 = node->key1;
    uint32_t key2 = node->key2;
    CAIAgent *prev = nullptr;
    CAIAgent *cur = this->head;
    while (cur) {
        if (key1 < cur->key1)
            break;
        if (key1 == cur->key1 && key2 >= cur->key2)
            break;
        prev = cur;
        cur = cur->next;
    }
    node->prev = prev;
    node->next = cur;
    node->parent = this;
    if (prev)
        prev->next = node;
    else
        this->head = node;
    if (cur)
        cur->prev = node;
    this->count++;
}

/* 0x503370 (ret 8): SetKey. When the node is on this scheduler's list and its key1 changes: it is taken out, gets the
   new key1, and is inserted again in its place. An equal key leaves the list alone. */
void CAIScheduler::SetKey(CAIAgent *node, uint32_t key)
{
    if (node->parent != this)
        return;
    if (node->key1 == key)
        return;
    Unlink(node);
    node->key1 = key;
    InsertSorted(node);
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
void CC_THISCALL S4R_CAIScheduler_Detach(CAIScheduler *self, CAIAgent *node) { self->Detach(node); }
void CC_THISCALL S4R_CAIScheduler_Unlink(CAIScheduler *self, CAIAgent *node) { self->Unlink(node); }
void CC_THISCALL S4R_CAIScheduler_InsertSorted(CAIScheduler *self, CAIAgent *node) { self->InsertSorted(node); }
void CC_THISCALL S4R_CAIScheduler_SetKey(CAIScheduler *self, CAIAgent *node, uint32_t key) { self->SetKey(node, key); }
