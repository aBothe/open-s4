/**
 * @file CFleeRole.cpp
 * @brief CFleeRole
 * @details
 *   `src/game/roles/settlers/CFleeRole.cpp` (the constructor, with `CFleeRole.hpp`)
 *   `CFleeRole::Construct` (0x449C20, fastcall): the base constructor 0x4586C0 (`ISettlerRole::Construct`), then the flee vtable 0x5C7000 at +0. Checked: checkrets 0 mismatches (2116 hooks); romans1 seed trace identical with the constructor skipped and on (7 of 7). Not reached by romans1.
 */

/* CFleeRole.cpp - CFleeRole (CFleeRole.hpp): 0x44A0C0 (QueueStep, slot 9), 0x44A090 (LogicStep, slot 10), 0x44A0F0
   (HandleEvent, slot 14), 0x449D60 (Begin, slot 11), 0x449DA0 (CreateTask, slot 5), 0x449C70 (ScalarDelete, slot 2),
   0x449D50 (WalkRegister, slot 3), 0x449C60 (Slot0Value, slot 0), 0x44A0E0 (Slot15), 0x44A0D0 (Release, slot 16),
   0x449D20 (Dump, slot 1) */
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CFleeRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "msvc6_stream.h"

using game::simulation::ObjectFlags;

/* original functions still called (their calling convention and stack cleanup as in the disassembly) */

/* 0x458920 (thiscall, one argument: the stream; ret 4): ISettlerRole's dump (slot 1 of its vtable), not rebuilt */
#define ORIG_458920(s, st) ((void (CC_THISCALL *)(void *, void *))0x00458920)(s, st)

#define FLEE_STATE_LOGIC_END   0x11   /* the state whose logic step clears the settler's byte +0x46 */

namespace game {
namespace roles {
namespace settlers {

/* 0x449C60 (thiscall, no arguments; ret 0) */
uint32_t CFleeRole::Slot0Value() const
{
    return GAME_VAR(uint32_t, 0x00629730);
}

/* 0x449C70 (thiscall, one argument: the flags; ret 4): the base destructor (0x449C90) only writes the ISettlerRole vtable */
CFleeRole *CFleeRole::ScalarDelete(unsigned flags)
{
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x449D50 (thiscall, one argument; ret 4) */
void CFleeRole::WalkRegister(void *arg)
{
    reinterpret_cast<game::movement::CWalking *>(arg)->Reregister();
}

/* 0x449DA0 (thiscall, one argument: the settler; ret 4) */
void *CFleeRole::CreateTask(game::simulation::ObjectBase *settler)
{
    int kind = settler->byte20 >> 4;
    void *task = S4R_CWalking_Create(0, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(task, 2))(task, -1, 0);
    return task;
}

/* 0x449D60 (thiscall, one argument: the settler; ret 4) */
void CFleeRole::Begin(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
    CreateTask(settler);
    game::roles::GoalTable::SendOwnGoal(settler);
    settler->RegisterForLogicUpdate(1);
    duration = 1;
}

/* 0x44A0C0 (thiscall, one argument: the settler; ret 4): the step after a release is the logic step (slot 10) */
void CFleeRole::QueueStep(game::simulation::ObjectBase *settler)
{
    LogicStep(settler);
}

/* 0x44A090 (thiscall, one argument: the settler; ret 4) */
void CFleeRole::LogicStep(game::simulation::ObjectBase *settler)
{
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);
    if (state == FLEE_STATE_LOGIC_END)
        MovingOf(settler).action = game::EntityAction::None;
}

/* 0x449D20 (thiscall, one argument: the stream; ret 4). The base dump runs first, then ' ', 1 (unsigned), ' '. */
void CFleeRole::Dump(msvc6::OStream &stream)
{
    ORIG_458920(this, &stream);
    stream << ' ' << 1u << ' ';
}

/* 0x44A0F0 (thiscall, two arguments: the settler, the event; ret 8) */
void CFleeRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    (void)ev;
    if (settler->HasNoFlag(ObjectFlags::EventHandled))
        settler->RegisterForLogicUpdate(1);
}

}
}
}

CC_THISCALL int S4R_CFleeRole_RoleId(game::roles::settlers::CFleeRole *self)
{
    return self->RoleId();
}

CC_THISCALL void S4R_CFleeRole_Stub7(game::roles::settlers::CFleeRole *self, void *arg)
{
    self->Stub7(arg);
}

CC_THISCALL void S4R_CFleeRole_Stub8(game::roles::settlers::CFleeRole *self, void *arg)
{
    self->Stub8(arg);
}

CC_THISCALL uint32_t S4R_CFleeRole_Slot0Value(game::roles::settlers::CFleeRole *self)
{
    return self->Slot0Value();
}

CC_THISCALL game::roles::settlers::CFleeRole *S4R_CFleeRole_ScalarDelete(game::roles::settlers::CFleeRole *self, unsigned flags)
{
    return self->ScalarDelete(flags);
}

CC_THISCALL void S4R_CFleeRole_WalkRegister(game::roles::settlers::CFleeRole *self, void *arg)
{
    self->WalkRegister(arg);
}

CC_THISCALL void *S4R_CFleeRole_CreateTask(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    return self->CreateTask(settler);
}

CC_THISCALL void S4R_CFleeRole_Begin(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    self->Begin(settler);
}

CC_THISCALL void S4R_CFleeRole_QueueStep(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL void S4R_CFleeRole_LogicStep(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
}

CC_THISCALL void S4R_CFleeRole_HandleEvent(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}

CC_THISCALL bool S4R_CFleeRole_Slot15(game::roles::settlers::CFleeRole *self, void *arg)
{
    return self->Slot15(arg);
}

CC_THISCALL void S4R_CFleeRole_Dump(game::roles::settlers::CFleeRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CFleeRole_Release(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler, int value)
{
    return self->Release(settler, value);
}

namespace game::roles::settlers {

/* 0x449C20 (fastcall, this in ecx; ret 0; returns this): the base constructor, then the flee role's vtable (0x5C7000) at +0 */
CFleeRole *CFleeRole::Construct()
{
    ISettlerRole::Construct();
    vtable = (void *)0x005C7000;
    return this;
}

}

game::roles::settlers::CFleeRole *CC_THISCALL S4R_CFleeRole_Construct(game::roles::settlers::CFleeRole *self)
{
    return self->Construct();
}
