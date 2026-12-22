/**
 * @file CMushroomFarmerRole.cpp
 * @brief CMushroomFarmerRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CMushroomFarmerRole.cpp` (class CMushroomFarmerRole, vtable 0x5C7B54, role id 0xF = MUSHROOMFARMER)
 *   the mushroom farmer role, partly rebuilt. Rebuilt and hooked: Construct (0x450550, the factory's type 0xF: the base constructor, the vtable, the dword +0x2C cleared), QueueStep (0x450A90, slot 9), Release (0x450CD0, slot 16), TypeId (0x450570, slot 18). Rebuilt, not hooked yet: MakeWalker (0x4506D0, slot 5). Rebuilt, not hooked yet: the scalar deleting destructor (0x450590, slot 2; its body 0x4505B0 is ISettlerRole::SetVtableOnly). Original: the logic step (slot 10, 0x4508D0), the goal handler (slot 14, 0x450AC0), the slots 0, 1, 7, 8, 11, 15. Checked: checkrets 2126 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1, mayans1 (6/6 each, fast start).
 */

/* CMushroomFarmerRole.cpp - CMushroomFarmerRole (CMushroomFarmerRole.hpp): 0x450A90 (QueueStep, slot 9), 0x450CD0 (Release,
   slot 16), 0x450570 (TypeId, slot 18) */
#include "game/roles/SettlerRoleId.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CMushroomFarmerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/movement/CWalking.hpp"

using game::simulation::CObjectList;

#define MUSHROOM_STATE_AT_END   0x11       /* the role state set by the queue step when the list has no next entry */

/* the settler's field the queue step uses (the settler object is larger than ObjectBase) */

/* the settler's virtual slot 26 (0x68): called without arguments by the release */
#define SETTLER_VT_RELEASE_CALLBACK 26

/* the trace of the update's default branch (0x629F6C) */
#define TEXT_MUSHROOM_UPDATE_UNKNOWN ((const char *)0x00629F6C)

namespace game {
namespace roles {
namespace settlers {

/* 0x450550 (thiscall, no arguments; ret 0; returns this) */
CMushroomFarmerRole *CMushroomFarmerRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *(void **)this = (void *)0x005C7B54;
    dword2C = 0;
    return this;
}

/* 0x450A90 (thiscall, one argument: the settler; ret 4). Virtual slot 9. The current node moves to its next node; at the
   end of the list the role's state becomes 0x11, otherwise the logic step runs. No null test of the queue struct. */
void CMushroomFarmerRole::QueueStep(game::simulation::ObjectBase *settler)
{

    game::simulation::MovingEntity &mover = MovingOf(settler);
    game::tasks::EntityTaskNode *next = mover.task->next;
    mover.task = next;

    game::tasks::EntityTaskList *queue = mover.taskList;
    game::tasks::EntityTaskNode *tail = queue->sentinel; /* the list sentinel */
    if (next == tail) {
        state = MUSHROOM_STATE_AT_END;
        return;
    }
    LogicStep(settler);
}

/* 0x450CD0 (thiscall, two arguments: the settler, the value; ret 8). Virtual slot 16. The role's target object (word20,
   CObjectList) gets its slot 16 with the settler's id when the target is set; then the settler's slot 26
   runs with no arguments. Returns 0 (the original's `xor al, al`). */
uint8_t CMushroomFarmerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value; /* the original never reads the value */
    if (word20 != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, 16))(target, settler->id);
    }
    ((void (CC_THISCALL *)(void *))VFUNC(settler, SETTLER_VT_RELEASE_CALLBACK))(settler);
    return 0;
}

/* 0x450570 (thiscall, no arguments; ret 0). Virtual slot 18: the role id. */
int CMushroomFarmerRole::TypeId()
{
    return static_cast<int>(game::roles::SettlerRoleId::MUSHROOM_FARMER);
}

/* 0x450700 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the work step (name from its use). State 6: the
   settler's byte at +0x45 is cleared and the base step (slot 4, 0x458F20) runs. States 0x10 and 0x19: the amount is the
   counter at +0x06 (signed) or the byte at +0x07 (unsigned), whichever is smaller; the counter drops by it. While the counter
   stays above 0 the settler's RegisterForLogicUpdate gets the amount. At 0: state 0x10 damages the object of the id at +0x22 (its
   slot 8 with 1, which is SubHealth), state 0x19 calls the deco pool (0x40E9A0, not rebuilt) with the position, and the dword
   at +0x2C is cleared. The queue step (slot 9) runs last. Other states return at once. */
void CMushroomFarmerRole::WorkStep(game::simulation::ObjectBase *settler)
{
    if (state == 6) {
        MovingOf(settler).stepRemaining = 0;
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(this, 4))(this, settler);
        return;
    }
    if (state != 0x10 && state != 0x19)
        return;

    int8_t counter = duration;
    uint8_t limit = frames;
    uint8_t take = (static_cast<int>(counter) > static_cast<int>(limit)) ? limit : static_cast<uint8_t>(counter);
    int8_t left = static_cast<int8_t>(counter - take);
    duration = left;
    if (left > 0) {
        settler->RegisterForLogicUpdate(take);
        return;
    }

    if (state == 0x10) {
        if (word22 != 0) {
            game::simulation::ObjectBase *target = CObjectList::Instance()[word22];
            ((void (CC_THISCALL *)(void *, int))VFUNC(target, 8))(target, 1); /* SubHealth(1) */
        }
    } else {
        /* the deco pool entry of the settler's kind (+0x20 low nibble) and its word at +0x0C; the table at 0x72E154 */
        uint32_t index = 11u * (settler->type + 70u * (settler->byte20 & 0xF));
        uint8_t *entry = *reinterpret_cast<uint8_t **>(0x0072E154 + index * 4);
        int x = (static_cast<int>(settler->pos) & 0xFFFF) - static_cast<int8_t>(entry[0x0D]);
        int y = (static_cast<int>(settler->pos) >> 16) - static_cast<int8_t>(entry[0x0E]);
        uint32_t old = dword2C;
        game::simulation::CDecoObjects::Instance().RemoveAt(x, y, old, 0, 0); /* 0x40E9A0, original */
        dword2C = 0;
    }
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(this, 9))(this, settler);
}

/* 0x450850 (thiscall, one argument: the settler; ret 4). Virtual slot 8. See the header. */
void CMushroomFarmerRole::Update(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    switch (state) {
    case 0x0D: {
        int value = static_cast<int>(word8) + static_cast<int>(mover.frame);
        int divisor = static_cast<int>(static_cast<uint8_t>(frames));
        mover.frame = static_cast<uint8_t>(value % divisor); /* idiv: the remainder; divisor 0 faults as in the original */
        return;
    }
    case 0x15:
        mover.frame = static_cast<uint8_t>(mover.frame - static_cast<uint8_t>(word8));
        return;
    case 0x16: {
        uint8_t sum = static_cast<uint8_t>(mover.frame + static_cast<uint8_t>(word8));
        mover.frame = sum;
        if (sum < static_cast<uint8_t>(frames))
            return;
        mover.frame = 0;
        return;
    }
    default:
        S4R_Trace(TEXT_MUSHROOM_UPDATE_UNKNOWN);
        return;
    }
}

}
}
}

CC_THISCALL game::roles::settlers::CMushroomFarmerRole *S4R_CMushroomFarmerRole_Construct(game::roles::settlers::CMushroomFarmerRole *self)
{
    return self->Construct();
}

CC_THISCALL void S4R_CMushroomFarmerRole_QueueStep(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL uint8_t S4R_CMushroomFarmerRole_Release(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler, int value)
{
    return self->Release(settler, value);
}

CC_THISCALL int S4R_CMushroomFarmerRole_TypeId(game::roles::settlers::CMushroomFarmerRole *self)
{
    return self->TypeId();
}

CC_THISCALL void S4R_CMushroomFarmerRole_WorkStep(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler)
{
    self->WorkStep(settler);
}

CC_THISCALL void S4R_CMushroomFarmerRole_Update(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler)
{
    self->Update(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x450580 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x629F40 */
int32_t game::roles::settlers::CMushroomFarmerRole::ReturnGlobal629F40()
{
    return GAME_VAR(int32_t, 0x00629F40);
}

int32_t CC_THISCALL S4R_CMushroomFarmerRole_ReturnGlobal629F40(game::roles::settlers::CMushroomFarmerRole *self)
{
    const int32_t result = self->ReturnGlobal629F40();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x450D10 (virtual slot 15; one argument; ret 4): xor al, al: returns false */
bool game::roles::settlers::CMushroomFarmerRole::ReturnFalse(int32_t unused)
{
    (void)unused;
    return false;
}

/* 0x4506B0 (virtual slot 3; thiscall, one argument; ret 4): the cdecl registration of CWalking (0x526010) */
void game::roles::settlers::CMushroomFarmerRole::ReregisterWalker(void *walker)
{
    ((void(CC_CDECL *)(void *))(uintptr_t)0x00526010)(walker);
}

void CC_THISCALL S4R_CMushroomFarmerRole_ReregisterWalker(game::roles::settlers::CMushroomFarmerRole *self, void *walker)
{
    self->ReregisterWalker(walker);
    S4R_NO_TAIL_JUMP();
}

/* 0x4506C0 (virtual slot 11; thiscall, one argument; ret 4): the same registration as slot 3 */
void game::roles::settlers::CMushroomFarmerRole::ReregisterWalkerSlot11(void *walker)
{
    ((void(CC_CDECL *)(void *))(uintptr_t)0x00526010)(walker);
}

void CC_THISCALL S4R_CMushroomFarmerRole_ReregisterWalkerSlot11(game::roles::settlers::CMushroomFarmerRole *self, void *walker)
{
    self->ReregisterWalkerSlot11(walker);
    S4R_NO_TAIL_JUMP();
}
/* walker type of the mushroom farmer (the first argument of 0x5257F0) */
#define MUSHROOM_WALKER_TYPE 0

/* 0x4506D0 (thiscall, one argument: the settler; ret 4; virtual slot 5): creates the settler's walker (0x5257F0 with type 0
   and the settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with (-1, 0) and
   returns the walker. The this pointer is not read. */
void *game::roles::settlers::CMushroomFarmerRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->byte20 >> 4;
    void *walker = S4R_CWalking_Create(MUSHROOM_WALKER_TYPE, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

CC_THISCALL void *S4R_CMushroomFarmerRole_MakeWalker(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler)
{
    void *walker = self->MakeWalker(settler);
    S4R_NO_TAIL_JUMP();
    return walker;
}

int32_t CC_THISCALL S4R_CMushroomFarmerRole_ReturnFalse(game::roles::settlers::CMushroomFarmerRole *self, int32_t unused)
{
    const int32_t result = self->ReturnFalse(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x450590 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   0x4505B0 is ISettlerRole::SetVtableOnly (rebuilt); the object is freed only with bit 0 of the flags. */
game::roles::settlers::CMushroomFarmerRole *game::roles::settlers::CMushroomFarmerRole::ScalarDeleting(unsigned flags)
{
    game::roles::ISettlerRole::SetVtableOnly();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CMushroomFarmerRole *S4R_CMushroomFarmerRole_ScalarDeleting(game::roles::settlers::CMushroomFarmerRole *self, unsigned flags)
{
    game::roles::settlers::CMushroomFarmerRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
