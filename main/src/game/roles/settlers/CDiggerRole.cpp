/* CDiggerRole.cpp - CDiggerRole (CDiggerRole.hpp): 0x4475C0, 0x4475F0, 0x447600, 0x4475E0, 0x447740, 0x447750, 0x447770,
   0x4477A0, 0x4477F0, 0x447A10, 0x447980, 0x447A60. Not rebuilt: the save (0x4476D0), the stream constructor (0x447630),
   the cell check 0x447D70 (boundary: the digger's search of a free cell) and the base functions. */
#include "s4.h"
#include "game/roles/settlers/CDiggerRole.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"

/* role states (the state byte +0x04 of the role; LogicUpdate's jump table: 7, 10, 16, 17, 24 run, the others return) */
#define DIGGER_STATE_GOAL_WALK    6     /* the walk to the goal is done; the base step runs (GetJob) */
#define DIGGER_STATE_WALK_START   7     /* start of the walk to the role's position */
#define DIGGER_STATE_WALK_NEXT    10    /* the same walk start as state 7 (the jump table shares the case) */
#define DIGGER_STATE_FIND_CELL    16    /* the cell of the goal is searched (the walk table at 0x6E803D) */
#define DIGGER_STATE_RELEASED     17    /* SetTaskByManager(1) */
#define DIGGER_STATE_GOAL         24    /* the goal of the target object: the manager's slot 19 and the goal lookup */

/* event types of the role (the event's +0x04) */
#define DIGGER_EVENT_OBJECT       1     /* goal on an object (object id at +0x0C) */
#define DIGGER_EVENT_CLEAR_A      7     /* release with the event's value (+0x14) */
#define DIGGER_EVENT_CLEAR_B      9     /* release with the event's value (+0x14) */

#define DIGGER_GOAL_WORD_OBJECT   0x44  /* the word of the goal lookup of an object goal (HandleEvent) */
#define DIGGER_GOAL_WORD_CELL     0xA1  /* the word of the goal lookup of the cell goal (LogicUpdate state 24) */
#define DIGGER_OBJECT_FLAG_1000   0x1000 /* a flag of the target object (its field at +0x14, the high byte): the object goal */

#define DIGGER_TYPE_ID   GAME_VAR(int, 0x0062963C)      /* the role's type id (slot 0) */
#define DIGGER_CELL_TABLE ((uint8_t *)0x006E803D)       /* the cell table of the search: index = the step of the walk */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_4586C0(s)               ((void (CC_THISCALL *)(void *))0x004586C0)(s)                                      /* ret 0: ISettlerRole constructor */
#define ORIG_459470(s, o, v)         ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))0x00459470)(s, o, v) /* ret 8: base release */
#define ORIG_459020(s, o, v)         ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))0x00459020)(s, o, v)    /* ret 8: base pre-step of the logic */
#define ORIG_479FD0(o, a, b)         ((void (CC_THISCALL *)(void *, int, int))0x00479FD0)(o, a, b)                    /* ret 8: the settler's walk: pos, flag */
#define ORIG_447D70(s, o)            ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x00447D70)(s, o) /* ret 4: the digger's cell check */
#define ORIG_42C3B0(m, id)           ((void (CC_THISCALL *)(void *, int))0x0042C3B0)(m, id)                           /* ret 4: the manager's call with the settler's id */

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

namespace game {
namespace roles {
namespace settlers {

namespace {

uint8_t &ByteAt(void *base, unsigned offset)
{
    return *reinterpret_cast<uint8_t *>(reinterpret_cast<char *>(base) + offset);
}

void *&PtrAt(void *base, unsigned offset)
{
    return *reinterpret_cast<void **>(reinterpret_cast<char *>(base) + offset);
}

/* the manager of a shared object: its pointer at +0x58 */
void *ManagerOf(game::simulation::ObjectBase *object)
{
    return PtrAt(object, 0x58);
}

}

/* 0x4475C0 (thiscall, no arguments; ret 0; returns this) */
CDiggerRole *CDiggerRole::Construct()
{
    ORIG_4586C0(this);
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
int CDiggerRole::Kind()
{
    return 2;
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
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(walk, 2))(walk, -1, 0);
    return walk;
}

/* 0x4477A0 (thiscall, one argument: the settler; ret 4) */
void CDiggerRole::GetJob(game::simulation::ObjectBase *settler)
{
    if (state == DIGGER_STATE_GOAL_WALK) {
        ByteAt(settler, 0x45) = 0;
        BaseStep(settler);
        return;
    }
    if (state != DIGGER_STATE_FIND_CELL)
        return;

    uint8_t job = ByteAt(PtrAt(settler, 0x5C), 0x10);
    byte7 = job;
    if (!ORIG_447D70(this, settler))
        return;
    settler->SetTaskByManager(byte7);
}

/* 0x447A10 (thiscall, one argument: the settler; ret 4). The list at +0x58 is circular: its sentinel is at +0x04 of the
   list head. */
void CDiggerRole::QueueStep(game::simulation::ObjectBase *settler)
{
    void *next = *(void **)PtrAt(settler, 0x5C);
    PtrAt(settler, 0x5C) = next;
    void *owner = PtrAt(settler, 0x58);
    void *current = PtrAt(settler, 0x5C);
    /* bug of the original kept: the sentinel is read (owner + 4) before the test of the owner for null */
    void *sentinel = *(void **)((char *)owner + 4);
    if (current == sentinel) {
        if (owner != 0)
            PtrAt(settler, 0x5C) = *(void **)sentinel;
        else
            PtrAt(settler, 0x5C) = 0;
    }
    LogicStep(settler);
}

/* 0x4477F0 (thiscall, one argument: the settler; ret 4) */
void CDiggerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    ORIG_459020(this, settler, *(int *)((char *)settler + 0x5C) + 8);

    switch (state) {
    case DIGGER_STATE_WALK_START:
    case DIGGER_STATE_WALK_NEXT:
        ByteAt(settler, 0x24) = 1;
        ORIG_479FD0(settler, pos, 0);
        state = DIGGER_STATE_GOAL_WALK;
        ByteAt(settler, 0x46) = 5;
        BaseStep(settler);
        return;

    case DIGGER_STATE_FIND_CELL: {
        Byte2E() = 1;
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[word20];
        void *manager = ManagerOf(target);
        int c1 = target->CellIndex();
        int size = ROLE_MAP_SIZE;
        int x1 = c1 % size;
        int y1 = c1 / size;
        int c2 = settler->CellIndex();
        int x2 = c2 % size;
        int y2 = c2 / size;
        int kind = (uint8_t)settler->byte20 >> 4;
        /* the manager's int at +0x180 is the base of the table rows: 30 per kind; the index is 1025 per row, then
           32 per column of the walk and the two cell rows (the arithmetic of the original, kept as it is) */
        int rows = *(int *)((char *)manager + 0x180) + kind * 30;
        int index = rows * 1025 + (x2 - x1) * 32 + y2 - y1;
        Word2C() = DIGGER_CELL_TABLE[index];
        if (ORIG_447D70(this, settler)) {
            ByteAt(settler, 0x46) = 0xA;
            settler->SetTaskByManager(byte6);
        }
        return;
    }

    case DIGGER_STATE_RELEASED:
        ByteAt(settler, 0x46) = 0;
        settler->SetTaskByManager(1);
        return;

    case DIGGER_STATE_GOAL: {
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[word20];
        void *manager = ManagerOf(target);
        ByteAt(settler, 0x46) = 0xA;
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
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[ev->objectId];
        if ((target->field14 & DIGGER_OBJECT_FLAG_1000) == 0)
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
        if (settler->field14 & 0x20000000)
            return;
        settler->SetTaskByManager(1);
        return;
    }
}

/* 0x447A60 (thiscall, two arguments: the settler, the value; ret 8; returns the base release's result) */
uint8_t CDiggerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (word20 != 0) {
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[word20];
        void *manager = ManagerOf(target);
        if (((int (CC_THISCALL *)(void *))VFUNC(manager, 28))(manager) == 0)
            ORIG_42C3B0(manager, settler->id);
    }
    Byte2E() = 0;
    return ORIG_459470(this, settler, value);
}

/* the word at +0x2C and the byte at +0x2E of the object (see the header) */
uint16_t &CDiggerRole::Word2C()
{
    return *reinterpret_cast<uint16_t *>(reinterpret_cast<char *>(this) + 0x2C);
}

uint8_t &CDiggerRole::Byte2E()
{
    return *reinterpret_cast<uint8_t *>(reinterpret_cast<char *>(this) + 0x2E);
}

}
}
}

CC_THISCALL game::roles::settlers::CDiggerRole *S4R_CDiggerRole_Construct(game::roles::settlers::CDiggerRole *self)
{
    auto result = self->Construct();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CDiggerRole *S4R_CDiggerRole_ScalarDeleting(game::roles::settlers::CDiggerRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDiggerRole_TypeId(game::roles::settlers::CDiggerRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDiggerRole_Kind(game::roles::settlers::CDiggerRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDiggerRole_ReleaseWalk(game::roles::settlers::CDiggerRole *self, game::movement::CWalking *walk)
{
    self->ReleaseWalk(walk);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_ReleaseWalkAndClear(game::roles::settlers::CDiggerRole *self, game::movement::CWalking *walk)
{
    self->ReleaseWalkAndClear(walk);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CDiggerRole_CreateWalk(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDiggerRole_GetJob(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->GetJob(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_LogicUpdate(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_QueueStep(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_HandleEvent(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDiggerRole_Release(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler, int value)
{
    auto result = self->Release(settler, value);
    ROLE_NO_TAIL_JUMP();
    return result;
}
