/**
 * @file CFreeWorkerRole.cpp
 * @brief CFreeWorkerRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CFreeWorkerRole.cpp` (class CFreeWorkerRole, vtable 0x5C715C, role id 5 = FREE_WORKER)
 *   the free worker role, partly rebuilt. Rebuilt and hooked: Construct (0x44A1D0, the factory's case 5: the base constructor, the vtable, the bytes +0x2C and +0x2D, the word +0x2E and the dwords +0x30 and +0x34 cleared, the last two not named yet), GlobalValue (0x44A210, slot 0), RoleId (0x44A200, slot 18), Unlink (0x44A510, slot 3), MakeWalker (0x44A550, slot 5), ClearWalk (0x44A520, slot 11), the scalar deleting destructor (0x44A220, slot 2). Also rebuilt and hooked: HandleEvent (0x44B0E0, slot 14) and Release (0x44B330, slot 16). Original: the dump (slot 1, 0x44A3A0), the load constructor (0x44A240), the logic step (0x44A580, slot 7), slots 8 (0x44AA70) and 10 (0x44AB80). Checked: checkrets 2124 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1 and mayans1 (7/7 each in the menu route; the fast route 6/6 each).
 */

/* CFreeWorkerRole.cpp - CFreeWorkerRole (CFreeWorkerRole.hpp), partial: 0x44A210, 0x44A200, 0x44A510, 0x44A550, 0x44A520, 0x44B0B0.
   Not rebuilt yet: the dump (0x44A3A0, slot 1), the load constructor (0x44A240),
   the logic step (0x44A580, slot 7), 0x44AA70 (slot 8), 0x44AB80 (slot 10). HandleEvent (0x44B0E0) and Release (0x44B330)
   are rebuilt below. */
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CFreeWorkerRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/BuildOverRule.hpp"

/* the role id of the free worker (the value of slot 18) */

/* walker type of the free worker (the first argument of 0x5257F0) */
#define FREE_WORKER_WALKER    1

/* the global of slot 0 (the owner is not known) */
#define FREE_WORKER_GLOBAL    GAME_VAR(int, 0x00629750)

/* the trace of an unknown event (0x44B2D9 path, the event type as %u) */
#define FREE_WORKER_TEXT_UNKNOWN_EVENT  ((const char *)0x006299C4)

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

/* 0x44B0E0 (thiscall, two arguments: the settler, the event; ret 8). The jump table of the event type (type - 1, 9 entries):
   1 object goal, 5 GATHER, 6 entity goal, 9 release; 2, 3, 4, 7, 8 and the others are the default. */
void CFreeWorkerRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    const unsigned kind = settler->byte20 & 0xF;

    if (ev->type == 9) {
        if (state == 0x11)
            ReleaseVirtual(settler, static_cast<int>(ev->flags));
        if (!settler->HasFlag(game::simulation::ObjectFlags::EventHandled))
            settler->RegisterForLogicUpdate(1);
        return;
    }

    if (ev->type == 1) {
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[ev->objectId];
        word20 = target->id;
        if (!CheckGoal(settler))
            return;
        SetTarget(settler, static_cast<game::simulation::CBuilding *>(target)->point48);
        game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 0));
        return;
    }

    if (ev->type == 5) {
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
        if (!CheckGoal(settler))
            return;
        SetTarget(settler, static_cast<int>(ev->flags));
        if (settler->type != 9 && settler->type != 0xA)
            SetTask(static_cast<int>(ev->entity));
        game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 2));
        return;
    }

    if (ev->type == 6) {
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
        if (!CheckGoal(settler))
            return;
        word2E = static_cast<uint16_t>(ev->entity);
        SetTarget(settler, static_cast<int>(ev->flags));
        game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 4));
        return;
    }

    /* the default: traced and passed on (no goal check here, as in the original) */
    if (!settler->HasFlag(game::simulation::ObjectFlags::EventHandled)) {
        S4R_Trace(FREE_WORKER_TEXT_UNKNOWN_EVENT, static_cast<int>(ev->type));
        settler->RegisterForLogicUpdate(1);
    }
}

/* 0x44B330 (thiscall, two arguments: the settler, the value; ret 8). Returns the base release's result (al). */
uint8_t CFreeWorkerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (byte2D == 0) {
        if (word22 != 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word22];
            if (obj != nullptr && obj->kind == game::simulation::ObjectKind::DecoObject
                && static_cast<game::simulation::CDecoObject *>(obj)->buildOver == game::simulation::BuildOverRule::TooBig) {
                const int x = obj->pos.X();
                const int y = obj->pos.Y();
                const int type = obj->type;
                const int mark = reinterpret_cast<int (CC_THISCALL *)(game::simulation::ObjectBase *)>(VFUNC(obj, 10))(obj);
                game::simulation::CDecoObjects::Instance().SetCellMarks(x, y, type, mark);
            }
            word22 = 0;
        }
        settler->AddFlag(game::simulation::ObjectFlags::Visible);
    }

    if (word2E != 0) {
        /* the goal table record of the settler (the pointer at 0x72E154 + 44 * n, n = the entry of the kind and type) holds the
           signed x and y offsets of the deco object at +0xD and +0xE */
        const unsigned kind = settler->byte20 & 0xF;
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
        uint8_t *record = *reinterpret_cast<uint8_t **>(entry + 0xC);
        const int xOffset = static_cast<int8_t>(record[0xD]);
        const int yOffset = static_cast<int8_t>(record[0xE]);
        const int x = targetPos.X() - xOffset;
        const int y = targetPos.Y() - yOffset;
        reinterpret_cast<void (CC_THISCALL *)(game::simulation::CDecoObjects *, int, int, int, int)>(0x0040ECA0)(
            &game::simulation::CDecoObjects::Instance(), x, y, word2E, 0);
        word2E = 0;
    }

    if (byte2C != 0) {
        if (byte2C < 0x2B)
            game::simulation::CPileManager::Instance()->DepositNear(settler->pos.X(), settler->pos.Y(), byte2C, 1);
        byte2C = 0;
    }

    return ReleaseBase(settler, value);
}

}
}
}

/* the hook entries (thiscall, the original's ret 8) */
CC_THISCALL void S4R_CFreeWorkerRole_HandleEvent(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CFreeWorkerRole_Release(game::roles::settlers::CFreeWorkerRole *self, game::simulation::ObjectBase *settler, int value)
{
    uint8_t result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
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
