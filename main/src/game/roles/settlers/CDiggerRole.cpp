/* CDiggerRole.cpp - CDiggerRole (CDiggerRole.hpp): 0x4475C0, 0x4475F0, 0x447600, 0x4475E0, 0x447740, 0x447750, 0x447770,
   0x4477A0, 0x4477F0, 0x447A10, 0x447980, 0x447A60, 0x4476D0 (the dump). Not rebuilt: the stream constructor (0x447630),
   the cell check 0x447D70 (boundary: the digger's search of a free cell) and the base functions. */
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "s4.h"
#include "game/roles/settlers/CDiggerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6_stream.h"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* role states (the state byte +0x04 of the role; LogicUpdate's jump table: 7, 10, 16, 17, 24 run, the others return) */
#define DIGGER_STATE_GOAL_WALK    6     /* the walk to the goal is done; the base step runs (GetJob) */
#define DIGGER_STATE_WALK_START   7     /* start of the walk to the role's position */
#define DIGGER_STATE_WALK_NEXT    10    /* the same walk start as state 7 (the jump table shares the case) */
#define DIGGER_STATE_FIND_CELL    16    /* the cell of the goal is searched (the walk table at 0x6E803D) */
#define DIGGER_STATE_RELEASED     17    /* RegisterForLogicUpdate(1) */
#define DIGGER_STATE_GOAL         24    /* the goal of the target object: the manager's slot 19 and the goal lookup */

/* event types of the role (the event's +0x04) */
#define DIGGER_EVENT_OBJECT       1     /* goal on an object (object id at +0x0C) */
#define DIGGER_EVENT_CLEAR_A      7     /* release with the event's value (+0x14) */
#define DIGGER_EVENT_CLEAR_B      9     /* release with the event's value (+0x14) */

#define DIGGER_GOAL_WORD_OBJECT   0x44  /* the word of the goal lookup of an object goal (HandleEvent) */
#define DIGGER_GOAL_WORD_CELL     0xA1  /* the word of the goal lookup of the cell goal (LogicUpdate state 24) */

#define DIGGER_TYPE_ID   GAME_VAR(int, 0x0062963C)      /* the role's type id (slot 0) */
#define DIGGER_CELL_TABLE ((uint8_t *)0x006E803D)       /* the cell table of the search: index = the step of the walk */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_447D70(s, o)            ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x00447D70)(s, o) /* ret 4: the digger's cell check */
#define ORIG_42C3B0(m, id)           ((void (CC_THISCALL *)(void *, int))0x0042C3B0)(m, id)                           /* ret 4: the manager's call with the settler's id */
#define ORIG_458920(s, st)           ((void (CC_THISCALL *)(void *, void *))0x00458920)(s, st)                        /* ret 4: ISettlerRole's dump (not rebuilt) */

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the manager of a shared object: its pointer at +0x58 */
void *ManagerOf(game::simulation::ObjectBase *object)
{
    return static_cast<game::simulation::CBuilding *>(object)->role;
}

}

/* 0x4476D0 (thiscall, one argument: the stream; ret 4). The base dump runs first; then the three fields, each as
   ' ' value ' ': 1 (unsigned literal), the word +0x2C (16 bits), the byte +0x2E (int). */
void CDiggerRole::Dump(msvc6::OStream &stream)
{
    ORIG_458920(this, &stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<uint16_t>(Word2C()) << ' ';
    stream << ' ' << static_cast<int>(Byte2E()) << ' ';
}

/* 0x4475C0 (thiscall, no arguments; ret 0; returns this) */
CDiggerRole *CDiggerRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *(void **)this = (void *)0x005C6BBC;
    Word2C() = 0;
    Byte2E() = 0;
    return this;
}

/* 0x447600 (thiscall, one argument: the flags; ret 4; returns this). The base destructor 0x447620 only sets the vtable. */
CDiggerRole *CDiggerRole::ScalarDeleting(unsigned flags)
{
    *(void **)this = (void *)0x005C67A8;
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x4475F0 (thiscall, no arguments; ret 0) */
int CDiggerRole::TypeId()
{
    return DIGGER_TYPE_ID;
}

/* 0x4475E0 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CDiggerRole::Kind()
{
    return game::roles::SettlerRoleId::DIGGER;
}

/* 0x447740 (thiscall, one argument: the walk; ret 4) */
void CDiggerRole::ReleaseWalk(game::movement::CWalking *walk)
{
    walk->Reregister();
}

/* 0x447750 (thiscall, one argument: the walk; ret 4) */
void CDiggerRole::ReleaseWalkAndClear(game::movement::CWalking *walk)
{
    walk->Reregister();
    word20 = 0;
    Byte2E() = 0;
}

/* 0x447770 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CDiggerRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->byte20 >> 4;
    game::movement::CWalking *walk = game::movement::CWalking::Create(1, kind);
    walk->SetPosition(-1, 0); /* slot 2 (0x523A20), the same function in all five walker vtables: a direct call */
    return walk;
}

/* 0x4477A0 (thiscall, one argument: the settler; ret 4) */
void CDiggerRole::GetJob(game::simulation::ObjectBase *settler)
{
    if (state == DIGGER_STATE_GOAL_WALK) {
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;
    }
    if (state != DIGGER_STATE_FIND_CELL)
        return;

    uint8_t job = MovingOf(settler).task->record.frames;
    frames = job;
    if (!ORIG_447D70(this, settler))
        return;
    settler->RegisterForLogicUpdate(frames);
}

/* 0x447A10 (thiscall, one argument: the settler; ret 4). The list at +0x58 is circular: its sentinel is at +0x04 of the
   list head. */
void CDiggerRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    game::tasks::EntityTaskList *owner = mover.taskList;
    /* bug of the original kept: the sentinel is read (owner + 4) before the test of the owner for null */
    game::tasks::EntityTaskNode *sentinel = owner->sentinel;
    if (mover.task == sentinel) {
        if (owner != 0)
            mover.task = sentinel->next;
        else
            mover.task = 0;
    }
    LogicStep(settler);
}

/* 0x4477F0 (thiscall, one argument: the settler; ret 4) */
void CDiggerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    switch (state) {
    case DIGGER_STATE_WALK_START:
    case DIGGER_STATE_WALK_NEXT:
        MovingOf(settler).frame = 1;
        game::roles::ISettlerRole::WalkSettler(settler, targetPos, 0);
        state = DIGGER_STATE_GOAL_WALK;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;

    case DIGGER_STATE_FIND_CELL: {
        Byte2E() = 1;
        game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
        void *manager = ManagerOf(target);
        int c1 = target->CellIndex();
        int size = (game::map::Landscape::Get().Size());
        int x1 = c1 % size;
        int y1 = c1 / size;
        int c2 = settler->CellIndex();
        int x2 = c2 % size;
        int y2 = c2 / size;
        int kind = (uint8_t)settler->byte20 >> 4;
        /* the manager's int at +0x180 is the base of the table rows: 30 per kind; the index is 1025 per row, then
           32 per column of the walk and the two cell rows (the arithmetic of the original, kept as it is) */
        int rows = static_cast<game::roles::buildings::CBuildingSiteRole *>(manager)->gridSlot + kind * 30;
        int index = rows * 1025 + (x2 - x1) * 32 + y2 - y1;
        Word2C() = DIGGER_CELL_TABLE[index];
        if (ORIG_447D70(this, settler)) {
            MovingOf(settler).action = game::EntityAction::InPlace;
            settler->RegisterForLogicUpdate(duration);
        }
        return;
    }

    case DIGGER_STATE_RELEASED:
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate(1);
        return;

    case DIGGER_STATE_GOAL: {
        game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
        void *manager = ManagerOf(target);
        MovingOf(settler).action = game::EntityAction::InPlace;
        /* the manager's slot 19 gets the target and the settler's id (the call order of the original) */
        ((void (CC_THISCALL *)(void *, void *, unsigned))VFUNC(manager, 19))(manager, target, settler->id);
        GoalTable::Send(settler, settler->byte20 & 0xF, DIGGER_GOAL_WORD_CELL);
        return;
    }

    default:
        return;
    }
}

/* 0x447980 (thiscall, two arguments: the settler, the event; ret 8) */
void CDiggerRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    switch (ev->type) {
    case DIGGER_EVENT_OBJECT: {
        Byte2E() = 0;
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        if (target->HasNoFlag(ObjectFlags::Bit12))
            return;
        SetTarget(settler, target->pos);
        GoalTable::Send(settler, settler->byte20 & 0xF, DIGGER_GOAL_WORD_OBJECT);
        return;
    }

    case DIGGER_EVENT_CLEAR_A:
    case DIGGER_EVENT_CLEAR_B:
        ReleaseVirtual(settler, ev->flags);
        return;

    default:
        if (settler->HasFlag(ObjectFlags::OnUpdateList))
            return;
        settler->RegisterForLogicUpdate(1);
        return;
    }
}

/* 0x447A60 (thiscall, two arguments: the settler, the value; ret 8; returns the base release's result) */
uint8_t CDiggerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (word20 != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
        void *manager = ManagerOf(target);
        if (((int (CC_THISCALL *)(void *))VFUNC(manager, 28))(manager) == 0)
            ORIG_42C3B0(manager, settler->id);
    }
    Byte2E() = 0;
    return ReleaseBase(settler, value);
}

/* the word at +0x2C and the byte at +0x2E of the object (see the header) */
uint16_t &CDiggerRole::Word2C()
{
    return word2C;
}

uint8_t &CDiggerRole::Byte2E()
{
    return byte2E;
}

}
}
}

CC_THISCALL game::roles::settlers::CDiggerRole *S4R_CDiggerRole_Construct(game::roles::settlers::CDiggerRole *self)
{
    auto result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CDiggerRole *S4R_CDiggerRole_ScalarDeleting(game::roles::settlers::CDiggerRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDiggerRole_TypeId(game::roles::settlers::CDiggerRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDiggerRole_Kind(game::roles::settlers::CDiggerRole *self)
{
    auto result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDiggerRole_ReleaseWalk(game::roles::settlers::CDiggerRole *self, game::movement::CWalking *walk)
{
    self->ReleaseWalk(walk);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_ReleaseWalkAndClear(game::roles::settlers::CDiggerRole *self, game::movement::CWalking *walk)
{
    self->ReleaseWalkAndClear(walk);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CDiggerRole_CreateWalk(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDiggerRole_GetJob(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->GetJob(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_LogicUpdate(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_QueueStep(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_HandleEvent(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDiggerRole_Release(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler, int value)
{
    auto result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDiggerRole_Dump(game::roles::settlers::CDiggerRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
