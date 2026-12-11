/* CBuilderRole.cpp - CBuilderRole (CBuilderRole.hpp): 0x444A60, 0x444B30, 0x444B40, 0x444B20, 0x444CB0, 0x444CC0,
   0x444CE0, 0x444D10, 0x444E60, 0x444DB0, 0x444F70, 0x444EB0. Not rebuilt: the save (0x444C40), the stream constructor
   (0x444B90) and the base functions (ISettlerRole.hpp, base release 0x459470, base step 0x458F20). */
#include "s4.h"
#include "game/roles/settlers/CBuilderRole.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"

/* role states (the state byte +0x04 of the role) */
#define BUILDER_STATE_GOAL_WALK   6     /* the walk to the goal is done; the base step runs */
#define BUILDER_STATE_WALK_START  7     /* start of the walk to the role's position (LogicUpdate) */
#define BUILDER_STATE_GET_JOB     16    /* the job is taken from the queue entry (GetJob, LogicUpdate) */
#define BUILDER_STATE_RELEASED    17    /* the release state: SetTaskByManager(1) (LogicUpdate) or the failed base release */

/* event types of the role (the event's +0x04) */
#define BUILDER_EVENT_OBJECT      1     /* goal on an object (object id at +0x0C) */
#define BUILDER_EVENT_CLEAR_A     7     /* release with the event's value (+0x14) */
#define BUILDER_EVENT_CLEAR_B     9     /* release with the event's value (+0x14) */

#define BUILDER_GOAL_WORD         0x95  /* the word of the goal lookup of an object goal (HandleEvent) */
#define BUILDER_OBJECT_FLAG_1000  0x1000 /* a flag of the target object (its field at +0x14, high byte): the object goal */
#define BUILDER_SETTLER_FLAG_GOAL 0x2000 /* SETTLER_FLAG_GOAL in RoleConstants.hpp (the walk of the release) */

/* the type info of the dynamic_cast of the release: the source and the target type of the manager (RTTI names not known) */
#define BUILDER_TI_MANAGER_SRC    ((const void *)0x00627AE0)
#define BUILDER_TI_MANAGER_DST    ((const void *)0x00628928)

#define BUILDER_TYPE_ID  GAME_VAR(int, 0x0062947C)   /* the role's type id (slot 0) */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_4586C0(s)                  ((void (CC_THISCALL *)(void *))0x004586C0)(s)                       /* ret 0: ISettlerRole constructor */
#define ORIG_459470(s, o, v)           ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))0x00459470)(s, o, v) /* ret 8: base release */
#define ORIG_459020(s, o, v)           ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))0x00459020)(s, o, v)    /* ret 8: base pre-step of the logic */
#define ORIG_459000(s, o, x, y)        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int, int, int))0x00459000)(s, o, x, y, 0) /* ret 0x10: pos = (y << 16) + x */
#define ORIG_479FD0(o, a, b)           ((void (CC_THISCALL *)(void *, int, int))0x00479FD0)(o, a, b)     /* ret 8: the settler's walk: pos, flag */
#define ORIG_42C740(m)                 ((uint8_t (CC_THISCALL *)(void *))0x0042C740)(m)                    /* ret 0: the manager's test (true/false) */
#define ORIG_42BB50(m, job)            ((void (CC_THISCALL *)(void *, int))0x0042BB50)(m, job)            /* ret 4: the manager's job call */
#define ORIG_42C3B0(t, id)             ((void (CC_THISCALL *)(void *, int))0x0042C3B0)(t, id)              /* ret 4: the call of the cast manager */
#define ORIG_42BF30(m, xy)             ((uint8_t (CC_THISCALL *)(void *, int *))0x0042BF30)(m, xy)         /* ret 4: writes x and y (xy[0], xy[1]) */
#define ORIG_RTDYNAMICCAST(p, s, d)    ((void *(CC_CDECL *)(void *, long, const void *, const void *, int))0x005B03B0)((p), 0, (s), (d), 0)

/* no tail jump in the hook thunks: each ends in its own ret N (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

namespace game {
namespace roles {
namespace settlers {

namespace {

/* a byte or a pointer at a byte offset of an object whose size is larger than its named part (the settler: the queue at
   +0x58 and +0x5C, the job bytes at +0x44..+0x46; the object at +0x58: its manager) */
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

/* 0x444A60 (thiscall, no arguments; ret 0; returns this) */
CBuilderRole *CBuilderRole::Construct()
{
    ORIG_4586C0(this);
    *(void **)this = (void *)0x005C6720;
    Byte2D() = 0;
    byte2C = 0;
    return this;
}

/* 0x444B40 (thiscall, one argument: the flags; ret 4; returns this). The base destructor 0x444B60 only sets the vtable. */
CBuilderRole *CBuilderRole::ScalarDeleting(unsigned flags)
{
    *(void **)this = (void *)0x005C67A8;
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x444B30 (thiscall, no arguments; ret 0) */
int CBuilderRole::TypeId()
{
    return BUILDER_TYPE_ID;
}

/* 0x444B20 (thiscall, no arguments; ret 0) */
int CBuilderRole::Kind()
{
    return 3;
}

/* 0x444CB0 (thiscall, one argument: the walk; ret 4) */
void CBuilderRole::ReleaseWalk(game::movement::CWalking *walk)
{
    walk->Reregister();
}

/* 0x444CC0 (thiscall, one argument: the walk; ret 4) */
void CBuilderRole::ReleaseWalkAndClear(game::movement::CWalking *walk)
{
    walk->Reregister();
    Byte2D() = 0;
}

/* 0x444CE0 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CBuilderRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->byte20 >> 4;
    game::movement::CWalking *walk = game::movement::CWalking::Create(1, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(walk, 2))(walk, -1, 0);
    return walk;
}

/* 0x444D10 (thiscall, one argument: the settler; ret 4) */
void CBuilderRole::GetJob(game::simulation::ObjectBase *settler)
{
    if (state == BUILDER_STATE_GOAL_WALK) {
        ByteAt(settler, 0x45) = 0;
        BaseStep(settler);
        return;
    }
    if (state != BUILDER_STATE_GET_JOB)
        return;
    if (!CheckGoal(settler))
        return;

    /* the job of the settler's queue entry (+0x5C, its byte +0x10) goes to the settler and to this role */
    uint8_t job = ByteAt(PtrAt(settler, 0x5C), 0x10);
    byte7 = job;
    settler->SetTaskByManager(job);
    byte7 = 1;

    game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[word20];
    void *manager = ManagerOf(target);
    if (ORIG_42C740(manager)) {
        job = ByteAt(PtrAt(settler, 0x5C), 0x10);
        byte7 = job;
        ORIG_42BB50(manager, job);
        return;
    }
    ReleaseVirtual(settler, -1);
}

/* 0x444E60 (thiscall, one argument: the settler; ret 4). The list at +0x58 is circular: its sentinel is at +0x04 of the
   list head. */
void CBuilderRole::QueueStep(game::simulation::ObjectBase *settler)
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

/* 0x444DB0 (thiscall, one argument: the settler; ret 4) */
void CBuilderRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    ORIG_459020(this, settler, *(int *)((char *)settler + 0x5C) + 8);

    switch (state) {
    case BUILDER_STATE_WALK_START:
        ByteAt(settler, 0x24) = 1;
        ORIG_479FD0(settler, pos, 0);
        state = BUILDER_STATE_GOAL_WALK;
        ByteAt(settler, 0x46) = 5;
        BaseStep(settler);
        return;

    case BUILDER_STATE_GET_JOB: {
        if (!CheckGoal(settler))
            return;
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[word20];
        void *manager = ManagerOf(target);
        /* the manager's slot 19 gets the target and the settler's id (the call order of the original) */
        ((void (CC_THISCALL *)(void *, void *, unsigned))VFUNC(manager, 19))(manager, target, settler->id);
        ByteAt(settler, 0x46) = 0xA;
        settler->SetTaskByManager(byte7);
        ByteAt(settler, 0x44) = byte2C;
        Byte2D() = 1;
        return;
    }

    case BUILDER_STATE_RELEASED:
        ByteAt(settler, 0x46) = 0;
        settler->SetTaskByManager(1);
        return;

    default:
        return;
    }
}

/* 0x444F70 (thiscall, two arguments: the settler, the event; ret 8) */
void CBuilderRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    switch (ev->type) {
    case BUILDER_EVENT_OBJECT: {
        Byte2D() = 0;
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[ev->objectId];
        if ((target->field14 & BUILDER_OBJECT_FLAG_1000) == 0 || word20 == 0) {
            ReleaseVirtual(settler, -1);
            return;
        }
        prevPos = settler->pos;
        int xy[3];
        /* the manager writes x and y; the third word of the original's stack frame is never written by it
           (bug of the original kept: byte2C takes its low byte, the stale word of this frame) */
        ORIG_42BF30(ManagerOf(target), xy);
        ORIG_459000(this, settler, xy[0], xy[1]);
        GoalTable::Send(settler, settler->byte20 & 0xF, BUILDER_GOAL_WORD);
        byte2C = (uint8_t)xy[2];
        return;
    }

    case BUILDER_EVENT_CLEAR_A:
    case BUILDER_EVENT_CLEAR_B:
        ReleaseVirtual(settler, ev->flags);
        return;

    default:
        if (settler->field14 & 0x20000000)
            return;
        settler->SetTaskByManager(1);
        return;
    }
}

/* 0x444EB0 (thiscall, two arguments: the settler, the value; ret 8; returns true when the base release did) */
uint8_t CBuilderRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (word20 != 0) {
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[word20];
        void *manager = ManagerOf(target);
        void *cast = ORIG_RTDYNAMICCAST(manager, BUILDER_TI_MANAGER_SRC, BUILDER_TI_MANAGER_DST);
        if (cast != 0)
            ORIG_42C3B0(cast, settler->id);
    }

    bool wasOne = Byte2D() == 1;
    if (ORIG_459470(this, settler, value))
        return 1;

    if (wasOne && ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))VFUNC(this, 30))(this, settler, 3)) {
        ByteAt(settler, 0x24) = 1;
        ORIG_479FD0(settler, prevPos, BUILDER_SETTLER_FLAG_GOAL);
        state = BUILDER_STATE_GOAL_WALK;
        ByteAt(settler, 0x46) = 5;
        return 0;
    }
    ByteAt(settler, 0x24) = 1;
    state = BUILDER_STATE_RELEASED;
    return 0;
}

/* the byte at +0x2D of the object (see the header) */
uint8_t &CBuilderRole::Byte2D()
{
    return *reinterpret_cast<uint8_t *>(reinterpret_cast<char *>(this) + 0x2D);
}

}
}
}

CC_THISCALL game::roles::settlers::CBuilderRole *S4R_CBuilderRole_Construct(game::roles::settlers::CBuilderRole *self){
    auto result = self->Construct();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CBuilderRole *S4R_CBuilderRole_ScalarDeleting(game::roles::settlers::CBuilderRole *self, unsigned flags){
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBuilderRole_TypeId(game::roles::settlers::CBuilderRole *self){
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBuilderRole_Kind(game::roles::settlers::CBuilderRole *self){
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuilderRole_ReleaseWalk(game::roles::settlers::CBuilderRole *self, game::movement::CWalking *walk){
    self->ReleaseWalk(walk);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuilderRole_ReleaseWalkAndClear(game::roles::settlers::CBuilderRole *self, game::movement::CWalking *walk){
    self->ReleaseWalkAndClear(walk);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CBuilderRole_CreateWalk(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler){
    auto result = self->CreateWalk(settler);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuilderRole_GetJob(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler){
    self->GetJob(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuilderRole_QueueStep(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler){
    self->QueueStep(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuilderRole_LogicUpdate(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler){
    self->LogicUpdate(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuilderRole_HandleEvent(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev){
    self->HandleEvent(settler, ev);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBuilderRole_Release(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler, int value){
    auto result = self->Release(settler, value);
    ROLE_NO_TAIL_JUMP();
    return result;
}
