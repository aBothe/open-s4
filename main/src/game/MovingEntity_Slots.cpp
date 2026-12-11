/*
 * game/MovingEntity_Slots.cpp - the destructor of MovingEntity (0x479CD0, body; 0x479CB0, scalar deleting, slot 2), the
 * walker chain setter (0x479FB0, slot 28) and a stub (0x40D740, slot 27) of the IMovingEntity vtable (0x5CC494).
 * Slot 1 (0x479EC0) is the object's Save and stays original; slot 20 (0x471130, the trace ring) and slot 26 (0x471340, the node
 * list) stay original for now. The walker's slot 14 (0x479CD0 calls it with 1 when byte +0x50 is set) and the element
 * vtable of the array at +0x38 belong to other classes; their vtables are kept as the original sets them.
 */
#include "s4.h"
#include "game/MovingEntity.hpp"

namespace game::simulation {

#define MOV_VTBL          ((void *)0x005CC494)   /* IMovingEntity */
#define MOV_INNER_VTBL    ((void *)0x005C2530)   /* the vtable the destructor leaves while it frees the array */
#define MOV_ELEMENT_VTBL  ((void *)0x005C2524)   /* the vtable of each 0x18-byte element of the array at +0x38 */

/* 0x479CD0 (thiscall, no arguments; ret 0): the destructor body. The vtable is IMovingEntity's; with byte +0x50 set and a
   walker at +0x54 its slot 14 runs with 1; the vtable becomes the inner one, each element of the array (+0x38 to +0x3C, 0x18
   bytes) gets its vtable, the array is freed and its pointers cleared (+0x40 too); then the ObjectBase destructor runs.
   The original's EH frame is not reproduced. */
void MovingEntity::Destruct()
{
    vtbl = MOV_VTBL;
    if (byte50 != 0 && walker != 0) {
        void *w = walker;
        ((void (CC_THISCALL *)(void *, int))VFUNC(w, 14))(w, 1);
    }
    vtbl = MOV_INNER_VTBL;
    uint8_t *element = (uint8_t *)(uintptr_t)dword38;
    uint8_t *end = (uint8_t *)(uintptr_t)dword3C;
    while (element != end) {
        *(void **)element = MOV_ELEMENT_VTBL;
        element += 0x18;
    }
    game_delete((void *)(uintptr_t)dword38);
    dword38 = 0;
    dword3C = 0;
    dword40 = 0;
    ObjectBase::Destruct();
    __asm__ __volatile__("" ::: "memory");   /* keeps the base destructor's ret 0 in this function (no tail jump) */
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

/* 0x479FB0 (thiscall, two arguments; ret 8): virtual slot 28. The first argument becomes the walker chain's head (+0x58);
   the dword that its second link holds ([[A+4]]) goes to +0x5C. The second argument is not used. */
void MovingEntity::SetWalkerChain(void *head, int unused)
{
    (void)unused;
    *(void **)((uint8_t *)this + 0x58) = head;
    void *second = *(void **)((uint8_t *)head + 4);
    *(uint32_t *)((uint8_t *)this + 0x5C) = *(uint32_t *)second;
}

/* 0x479FD0 (thiscall, two arguments: pos, flags; ret 8): the walker at +0x54 gets the goal through its virtual slot 2
   (the walker's own function: the goal pos with the flags). The walker is not checked for NULL, as in the original. */
void MovingEntity::WalkTo(int pos, int flags)
{
    game::movement::CWalking *w = walker;
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(w, 2))(w, pos, flags);
    __asm__ __volatile__("" ::: "memory");   /* keeps the ret 8 of this function (no tail jump; the callee pops its own two arguments) */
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

/* the hook entries (thiscall) */
game::simulation::MovingEntity *CC_THISCALL S4R_MovingEntity_ScalarDeleting(game::simulation::MovingEntity *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}

void CC_THISCALL S4R_MovingEntity_Destruct(game::simulation::MovingEntity *self) { self->Destruct(); }

void CC_THISCALL S4R_MovingEntity_SetWalkerChain(game::simulation::MovingEntity *self, void *head, int unused)
{
    self->SetWalkerChain(head, unused);
}

void CC_THISCALL S4R_MovingEntity_NoOp4d(game::simulation::MovingEntity *self, int unused) { self->NoOp4d(unused); }
