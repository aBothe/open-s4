/**
 * @file CAIScheduler.cpp
 * @brief CAIScheduler (namespace game::ai::agents): vtable 0x5F59A8; the child list helpers, the tick and the destructors.
 * @details
 *   The scheduler is an agent with its child list (+0x24 count, +0x28 head; the scheduler object of CAIMain at +0x30).
 *   Rebuilt: the list helpers Detach (0x5032E0: unlinks the agent when it is on this list), Unlink (0x503300), InsertSorted
 *   (0x503280: ordered by the key at +4, then the key at +0x10) and SetKey (0x503370: moves an agent when its key changes).
 *   Tick (slot 1, 0x5033A0, thiscall, now and budget, ret 8): walks the child list while the child is due (key1 <= now) and its cost
 *   (reserved08[1]) fits the budget; calls each child's slot 1 with (now, budget); takes the delay (result >> 12) and units
 *   (result & 0xFFF), with reserved08[0] and reserved08[1] as the fallbacks; unlinks, re-times and re-inserts the child; returns the
 *   packed next due time. The fields reserved08[0] and [1] keep their base name because three agents read them.
 *   ScalarDtor (slot 0, 0x5031D0, thiscall): the deleting destructor; it calls DtorBody.
 *   DtorBody (0x5031F0): stores the scheduler vtable 0x5F59A8, calls ClearChildren (0x503350), which detaches every child (Detach),
 *   then runs the agent body (0x5030F0). The original SEH frame of the body is not modelled.
 *   Construct (0x5031B0) calls the agent constructor 0x5030A0 (rebuilt: CAIAgent::Construct), then stores 0x5F59A8, and Init (0x503240, ret 0x10).
 */

/*
 * CAIScheduler.cpp - the list helpers of CAIScheduler (CAIScheduler.hpp): the child list of the scheduler, ordered by
 * key1 then key2. Rebuilt: Detach (0x5032E0, ret 4), Unlink (0x503300, ret 4), InsertSorted (0x503280, ret 4) and
 * SetKey (0x503370, ret 8). The constructor and Init are original; the destructors, ClearChildren and the tick are rebuilt too (see the Doxygen block).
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
/* 0x503350 (ret 0): ClearChildren. Detaches the head until the list is empty. */
void CAIScheduler::ClearChildren()
{
    while (head != nullptr)
        Detach(head);
}

/* 0x5031B0 (thiscall, no arguments; ret 0; returns this): the constructor. The agent constructor (0x5030A0, rebuilt as
   CAIAgent::Construct) runs with the name "Scheduler" first; then the vtable 0x5F59A8, count 0 and head null. */
CAIScheduler *CAIScheduler::Construct()
{
    CAIAgent::Construct("Scheduler");
    *reinterpret_cast<uint32_t *>(this) = 0x005F59A8;
    this->count = 0;
    this->head = nullptr;
    return this;
}

/* 0x503240 (thiscall, a node and three arguments; ret 0x10): the node leaves the list of its parent (Detach on the parent, when
   it has one); then key1 = 0, reserved08[0] = a, reserved08[1] = b, key2 = c, and the node is inserted into this list. */
void CAIScheduler::Init(CAIAgent *node, uint32_t a, uint32_t b, uint32_t c)
{
    if (node->parent != nullptr)
        node->parent->Detach(node);
    node->key1 = 0;
    node->reserved08[0] = a;
    node->reserved08[1] = b;
    node->key2 = c;
    InsertSorted(node);
}

/* 0x5031F0 (ret 0): the scheduler body. Stores the scheduler vtable, clears the children, then runs the agent body.
   The original SEH frame (fs:[0]) around this body is not modelled: nothing in this path throws. */
void CAIScheduler::DtorBody()
{
    *reinterpret_cast<uint32_t *>(this) = 0x005F59A8;
    ClearChildren();
    CAIAgent::DtorBody();
}

/* 0x5031D0 (slot 0, thiscall, flags, ret 4): the deleting destructor. Frees the object when bit 0 of flags is set. */
CAIScheduler *CAIScheduler::ScalarDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}
/* 0x5033A0 (slot 1, thiscall, now and budget, ret 8): the tick of the scheduler. Each due child (key1 <= now, cost within the
   budget) runs its slot 1 with (now, budget); the child is unlinked, re-timed and re-inserted, and the budget is spent. The return
   packs the next due time (see CAIScheduler.hpp). The loop is the original's; it has no SEH frame. */
uint32_t CAIScheduler::Tick(uint32_t now, uint32_t budget)
{
    uint32_t low = 1;   /* the low 12 bits of the result: the used units (capped at 0xFFF), 1 when nothing ran */
    uint32_t used = 0;  /* the units spent in this tick */
    CAIAgent *child = head;
    while (child != nullptr) {
        if (child->key1 > now)
            break;
        if (child->reserved08[1] > budget)
            break;
        uint32_t result = ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t))VFUNC(child, 1))(child, now, budget);
        uint32_t delay = result >> 12;
        uint32_t units = result & 0xFFF;
        if (delay == 0) {
            delay = child->reserved08[0];
            if (delay == 0)
                delay = 1;
        }
        if (units == 0)
            units = child->reserved08[1];
        if (units < 1)
            units = 1;
        Unlink(child);
        child->key1 = now + delay;
        InsertSorted(child);
        budget = (units >= budget) ? 0 : budget - units;
        used += units;
        child = head;
    }
    if (used > 0xFFF)
        low = 0xFFF;
    if (head == nullptr)
        return low | 0xFFFFF000u;
    uint32_t next;
    if (head->key1 > now) {
        next = head->key1;
        if (next - now > 0xFFFFF)
            next = now + 0xFFFFF;
    } else {
        next = now + 1;
    }
    key1 = next;
    return ((((now << 20) - now) + next) << 12) | low;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
void CC_THISCALL S4R_CAIScheduler_Detach(CAIScheduler *self, CAIAgent *node) { self->Detach(node); }
void CC_THISCALL S4R_CAIScheduler_Unlink(CAIScheduler *self, CAIAgent *node) { self->Unlink(node); }
void CC_THISCALL S4R_CAIScheduler_InsertSorted(CAIScheduler *self, CAIAgent *node) { self->InsertSorted(node); }
void CC_THISCALL S4R_CAIScheduler_SetKey(CAIScheduler *self, CAIAgent *node, uint32_t key) { self->SetKey(node, key); }
void CC_THISCALL S4R_CAIScheduler_ClearChildren(CAIScheduler *self) { self->ClearChildren(); }
void CC_THISCALL S4R_CAIScheduler_DtorBody(CAIScheduler *self) { self->DtorBody(); }
CAIScheduler *CC_THISCALL S4R_CAIScheduler_Construct(CAIScheduler *self) {
    CAIScheduler *r = self->Construct();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
void CC_THISCALL S4R_CAIScheduler_Init(CAIScheduler *self, CAIAgent *node, uint32_t a, uint32_t b, uint32_t c) {
    self->Init(node, a, b, c);
    /* not a tail call: a jump at the end would hide this slot's ret 0x10 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
uint32_t CC_THISCALL S4R_CAIScheduler_Tick(CAIScheduler *self, uint32_t now, uint32_t budget) {
    uint32_t r = self->Tick(now, budget);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
CAIScheduler *CC_THISCALL S4R_CAIScheduler_ScalarDtor(CAIScheduler *self, uint32_t flags) {
    CAIScheduler *r = self->ScalarDtor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
