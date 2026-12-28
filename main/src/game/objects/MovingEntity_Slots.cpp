/*
 * game/objects/MovingEntity_Slots.cpp - the destructor of MovingEntity (0x479CD0, body; 0x479CB0, scalar deleting, slot 2), the
 * walker chain setter (0x479FB0, slot 28) and a stub (0x40D740, slot 27) of the IMovingEntity vtable (0x5CC494).
 * Slot 1 (0x479EC0) is the object's Save and stays original; slot 20 (0x471130, the trace ring) stays original for now. Slot 26
 * (0x471340) is ClearEvents, which empties the events vector. The walker's slot 14 (0x479CD0 calls it with 1 when byte +0x50 is set) and the element
 * vtable of the array at +0x38 belong to other classes; their vtables are kept as the original sets them.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/objects/MovingEntity.hpp"
#include "game/tasks/EntityTaskList.hpp"

using game::tasks::CEntityEvent;
using game::tasks::EntityTaskList;

namespace game::simulation {

#define MOV_VTBL          ((void *)EXE_ADDRESS(0x005CC494))   /* IMovingEntity */
#define MOV_INNER_VTBL    ((void *)EXE_ADDRESS(0x005C2530))   /* the vtable the destructor leaves while it frees the array */
#define MOV_ELEMENT_VTBL  ((void *)EXE_ADDRESS(0x005C2524))   /* the vtable of each 0x18-byte element of the array at +0x38 */

/* 0x479CD0 (thiscall, no arguments; ret 0): the destructor body. The vtable is IMovingEntity's; with byte +0x50 set and a
   walker at +0x54 its slot 14 runs with 1; the vtable becomes the inner one, each element of the array (+0x38 to +0x3C, 0x18
   bytes) gets its vtable, the array is freed and its pointers cleared (+0x40 too); then the ObjectBase destructor runs.
   The original's EH frame is not reproduced. */
void MovingEntity::Destruct()
{
    vtbl = MOV_VTBL;
    if (walkerOwned != 0 && walker != 0) {
        void *w = walker;
        ((void (CC_THISCALL *)(void *, int))VFUNC(w, 14))(w, 1);
    }
    vtbl = MOV_INNER_VTBL;
    for (CEntityEvent *element = events.first; element != events.last; ++element)
        element->vtbl = MOV_ELEMENT_VTBL;
    game_delete(events.first);
    events.first = nullptr;
    events.last = nullptr;
    events.end = nullptr;
    ObjectBase::Destruct();
    S4R_NO_TAIL_JUMP();   /* keeps the base destructor's ret 0 in this function (no tail jump) */
}

/* 0x479CB0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with bit 0
   of the flags the object is freed (game_delete). Returns the object. */
MovingEntity *MovingEntity::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x479FB0 (thiscall, two arguments; ret 8): virtual slot 28. The entity takes the task list and starts at its first
   task. The second argument is not used. */
void MovingEntity::SetTaskList(EntityTaskList *list, int unused)
{
    (void)unused;
    taskList = list;
    task = list->sentinel->next;
}

/* 0x479FD0 (thiscall, two arguments: pos, flags; ret 8): the walker at +0x54 gets the goal through its virtual slot 2
   (the walker's own function: the goal pos with the flags). The walker is not checked for NULL, as in the original. */
void MovingEntity::WalkTo(int pos, int flags)
{
    game::movement::CWalking *w = walker;
    w->CallSetPosition(pos, flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function (no tail jump; the callee pops its own two arguments) */
}

/* 0x47A040 (thiscall, one argument; ret 4): the walker at +0x54 gets the argument through its virtual slot 6 (the name is a
   guess). The walker is not checked for NULL, as in the original. */
uint32_t MovingEntity::WalkerSlot6(int arg)
{
    game::movement::CWalking *w = walker;
    const uint32_t result = static_cast<uint32_t>(w->CallCellClosed(arg));   /* the callers test al */
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x47A050 (thiscall, one argument; ret 4): the walker's virtual slot 5 (CellFlagClear) with the argument; eax whole.
   The walker is not checked for NULL, as in the original. */
uint32_t MovingEntity::WalkerSlot5(int arg)
{
    game::movement::CWalking *w = walker;
    /* the slot's whole eax: CWalking::CallCellFlagClear would mask it to the low byte (0x47A050 does not) */
    const uint32_t result = ((uint32_t(CC_THISCALL *)(void *, int))VFUNC(w, 5))(w, arg);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x40D740 (thiscall, one argument; ret 4): virtual slot 27. Nothing (a stub shared with other vtables) */
void MovingEntity::NoOp4d(int unused)
{
    (void)unused;
}

}

/* the hook entry of MovingEntity::WalkTo (0x479FD0) */
void CC_THISCALL S4R_MovingEntity_WalkTo(game::simulation::MovingEntity *self, int pos, int flags)
{
    self->WalkTo(pos, flags);
}

/* 0x479FF0 (thiscall, one argument: the amount; ret 4). See MovingEntity.hpp. The name is a guess. */
void game::simulation::MovingEntity::ReduceStepRemaining(uint32_t amount)
{
    const uint32_t value = stepRemaining;
    if (amount >= value) {
        stepRemaining = 0;
        return;
    }
    if (value == 0xFFu)
        stepRemaining = static_cast<uint8_t>(value - amount + 1u);
    else
        stepRemaining = static_cast<uint8_t>(value - amount);
}

/* the hook entry of MovingEntity::ReduceStepRemaining (0x479FF0) */
void CC_THISCALL S4R_MovingEntity_ReduceStepRemaining(game::simulation::MovingEntity *self, uint32_t amount)
{
    self->ReduceStepRemaining(amount);
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of MovingEntity::WalkerSlot5 (0x47A050) */
uint32_t CC_THISCALL S4R_MovingEntity_WalkerSlot5(game::simulation::MovingEntity *self, int arg)
{
    const uint32_t result = self->WalkerSlot5(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of MovingEntity::WalkerSlot6 (0x47A040) */
uint32_t CC_THISCALL S4R_MovingEntity_WalkerSlot6(game::simulation::MovingEntity *self, int arg)
{
    const uint32_t result = self->WalkerSlot6(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entries (thiscall) */
game::simulation::MovingEntity *CC_THISCALL S4R_MovingEntity_ScalarDeleting(game::simulation::MovingEntity *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}

void CC_THISCALL S4R_MovingEntity_Destruct(game::simulation::MovingEntity *self) { self->Destruct(); }

void CC_THISCALL S4R_MovingEntity_SetTaskList(game::simulation::MovingEntity *self, game::tasks::EntityTaskList *list, int unused)
{
    self->SetTaskList(list, unused);
}

void CC_THISCALL S4R_MovingEntity_NoOp4d(game::simulation::MovingEntity *self, int unused) { self->NoOp4d(unused); }

/* 0x471340 (virtual slot 26 of the vehicle vtables): empties the events vector; see MovingEntity.hpp. The vtable is CEntityEvent's. */
void game::simulation::MovingEntity::ClearEvents()
{
    for (CEntityEvent *p = events.first; p != events.last; p++)
        p->vtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005C2524u)));
    events.last = events.first;
}

void CC_THISCALL S4R_MovingEntity_ClearEvents(game::simulation::MovingEntity *self)
{
    self->ClearEvents();
    S4R_NO_TAIL_JUMP();
}
