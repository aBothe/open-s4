/**
 * @file CFreeWorkerRole.cpp
 * @brief CFreeWorkerRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CFreeWorkerRole.cpp` (class CFreeWorkerRole, vtable 0x5C715C, role id 5 = FREE_WORKER)
 *   the free worker role, partly rebuilt. Rebuilt and hooked: Construct (0x44A1D0, the factory's case 5: the base constructor, the vtable, the bytes +0x2C and +0x2D, the word +0x2E and the dwords +0x30 and +0x34 cleared, the last two not named yet), GlobalValue (0x44A210, slot 0), RoleId (0x44A200, slot 18), Unlink (0x44A510, slot 3), MakeWalker (0x44A550, slot 5), ClearWalk (0x44A520, slot 11), the scalar deleting destructor (0x44A220, slot 2). Original: the dump (slot 1, 0x44A3A0), the load constructor (0x44A240), the logic step (0x44A580, slot 7), slots 8, 9, 10, 14 and 16 (0x44AA70, 0x44B0B0, 0x44AB80, 0x44B0E0, 0x44B330). Checked: checkrets 2124 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1 and mayans1 (7/7 each in the menu route; the fast route 6/6 each).
 */

/* CFreeWorkerRole.cpp - CFreeWorkerRole (CFreeWorkerRole.hpp), partial: 0x44A210, 0x44A200, 0x44A510, 0x44A550, 0x44A520, 0x44B0B0.
   Not rebuilt yet: the dump (0x44A3A0, slot 1), the load constructor (0x44A240),
   the logic step (0x44A580, slot 7), 0x44AA70 (slot 8), 0x44AB80 (slot 10), 0x44B0E0 (slot 14),
   0x44B330 (slot 16). */
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CFreeWorkerRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"

/* the role id of the free worker (the value of slot 18) */

/* walker type of the free worker (the first argument of 0x5257F0) */
#define FREE_WORKER_WALKER    1

/* the global of slot 0 (the owner is not known) */
#define FREE_WORKER_GLOBAL    GAME_VAR(int, 0x00629750)

/* original functions still called */

namespace game {
namespace roles {
namespace settlers {

/* 0x44A1D0 (thiscall, no arguments; ret 0; returns this) */
CFreeWorkerRole *CFreeWorkerRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *(void **)this = (void *)0x005C715C;
    byte2C = 0;
    byte2D = 0;
    word2E = 0;
    field30 = 0;
    field34 = 0;
    return this;
}

/* 0x44A210 (thiscall, no arguments; ret 0) */
int CFreeWorkerRole::GlobalValue()
{
    return FREE_WORKER_GLOBAL;
}

/* 0x44A200 (thiscall, no arguments; ret 0) */
int CFreeWorkerRole::RoleId()
{
    return static_cast<int>(game::roles::SettlerRoleId::FREE_WORKER);
}

/* 0x44A510 (thiscall, one argument: the settler; ret 4) */
void CFreeWorkerRole::Unlink(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
}

/* 0x44A550 (thiscall, one argument: the settler; ret 4). The this pointer is not read. */
void *CFreeWorkerRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->byte20 >> 4;
    void *walker = S4R_CWalking_Create(FREE_WORKER_WALKER, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

/* 0x44A520 (thiscall, one argument: the settler; ret 4) */
void CFreeWorkerRole::ClearWalk(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
    walkX = 0.0f;
    walkY = 0.0f;
    byte2D = 0;   /* the byte inside the base interface's walkStepX (+0x2C) */
    byte2C = 0;
}

/* 0x44B0B0 (thiscall, one argument: the settler; ret 4). Virtual slot 9: the queue step. The settler's current node
   moves to its next node (the settler's +0x5C). When that node is not the list's sentinel (the list at the settler's +0x58,
   its sentinel at +4) the logic step (virtual slot 10) runs; otherwise the state (+4) becomes 0x11. No null test: a settler
   without a list faults in the sentinel read, as in the original. */
void CFreeWorkerRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    if (mover.task != mover.taskList->sentinel) {
        LogicStep(settler);
        return;
    }
    state = 0x11;
}

}
}
}

CC_THISCALL game::roles::settlers::CFreeWorkerRole *S4R_CFreeWorkerRole_Construct(game::roles::settlers::CFreeWorkerRole *self)
{
    return self->Construct();
}

CC_THISCALL int S4R_CFreeWorkerRole_GlobalValue(game::roles::settlers::CFreeWorkerRole *self)
{
    return self->GlobalValue();
}

CC_THISCALL int S4R_CFreeWorkerRole_RoleId(game::roles::settlers::CFreeWorkerRole *self)
{
    return self->RoleId();
}

CC_THISCALL void S4R_CFreeWorkerRole_Unlink(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->Unlink(settler);
}

CC_THISCALL void *S4R_CFreeWorkerRole_MakeWalker(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    return self->MakeWalker(settler);
}

CC_THISCALL void S4R_CFreeWorkerRole_ClearWalk(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->ClearWalk(settler);
}

CC_THISCALL void S4R_CFreeWorkerRole_QueueStep(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x44A220 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   0x44A1C0 is ISettlerRole::SetVtableOnly (rebuilt, the base part of the interface); the object is freed only with bit 0. */
game::roles::settlers::CFreeWorkerRole *game::roles::settlers::CFreeWorkerRole::ScalarDeleting(unsigned flags)
{
    game::roles::ISettlerRole::SetVtableOnly();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CFreeWorkerRole *S4R_CFreeWorkerRole_ScalarDeleting(game::roles::settlers::CFreeWorkerRole *self, unsigned flags)
{
    game::roles::settlers::CFreeWorkerRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
