/* CBuilderRole.cpp - CBuilderRole (CBuilderRole.hpp): 0x444A60, 0x444B30, 0x444B40, 0x444B20, 0x444CB0, 0x444CC0,
   0x444CE0, 0x444D10, 0x444E60, 0x444DB0, 0x444F70, 0x444EB0, 0x444C40 (the dump). Not rebuilt: the stream constructor
   (0x444B90) and the base functions (ISettlerRole.hpp, base release 0x459470, base step 0x458F20, base dump 0x458920). */
#include "engine/ExeImage.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "s4.h"
#include "game/RttiTypes.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/settlers/CBuilderRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "msvc6_stream.h"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* role states (the state byte +0x04 of the role) */
#define BUILDER_STATE_GOAL_WALK   6     /* the walk to the goal is done; the base step runs */
#define BUILDER_STATE_WALK_START  7     /* start of the walk to the role's position (LogicUpdate) */
#define BUILDER_STATE_GET_JOB     16    /* the job is taken from the queue entry (GetJob, LogicUpdate) */
#define BUILDER_STATE_RELEASED    17    /* the release state: RegisterForLogicUpdate(1) (LogicUpdate) or the failed base release */

/* event types of the role (the event's +0x04) */
#define BUILDER_EVENT_OBJECT      1     /* goal on an object (object id at +0x0C) */
#define BUILDER_EVENT_CLEAR_A     7     /* release with the event's value (+0x14) */
#define BUILDER_EVENT_CLEAR_B     9     /* release with the event's value (+0x14) */

#define BUILDER_GOAL_WORD         0x95  /* the word of the goal lookup of an object goal (HandleEvent) */

/* the type info of the dynamic_cast of the release: the source and the target type of the manager (RTTI names not known) */


/* original functions still called (their stack cleanup as in the disassembly) */
#define CallRtDynamicCast(p, s, d)    msvc6::RTDynamicCast((p), 0, (s), (d), 0)

/* no tail jump in the hook thunks: each ends in its own ret N (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* a byte or a pointer at a byte offset of an object whose size is larger than its named part (the settler: the queue at
   +0x58 and +0x5C, the job bytes at +0x44..+0x46; the object at +0x58: its manager) */
/* the manager of a shared object: its pointer at +0x58 */
void *ManagerOf(game::simulation::ObjectBase *object)
{
    return static_cast<game::simulation::CBuilding *>(object)->role;
}

}

/* 0x444A60 (thiscall, no arguments; ret 0; returns this) */
CBuilderRole *CBuilderRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *(void **)this = (void *)EXE_ADDRESS(0x005C6720);
    AtSite() = 0;
    byte2C = 0;
    return this;
}

/* 0x444B40 (thiscall, one argument: the flags; ret 4; returns this). The base destructor 0x444B60 only sets the vtable. */
CBuilderRole *CBuilderRole::ScalarDeleting(unsigned flags)
{
    *(void **)this = (void *)EXE_ADDRESS(0x005C67A8);
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x444B30 (thiscall, no arguments; ret 0) */
int CBuilderRole::TypeId()
{
    return CBuilderRole::GlobalTypeId();
}

/* 0x444B20 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CBuilderRole::Kind()
{
    return game::roles::SettlerRoleId::BUILDER;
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
    AtSite() = 0;
}

/* 0x444CE0 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CBuilderRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->Player();
    game::movement::CWalking *walk = game::movement::CWalking::Create(1, kind);
    walk->SetPosition(-1, 0); /* slot 2 (0x523A20), the same function in all five walker vtables: a direct call */
    return walk;
}

/* 0x444D10 (thiscall, one argument: the settler; ret 4) */
void CBuilderRole::GetJob(game::simulation::ObjectBase *settler)
{
    if (state == BUILDER_STATE_GOAL_WALK) {
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;
    }
    if (state != BUILDER_STATE_GET_JOB)
        return;
    if (!CheckGoal(settler))
        return;

    /* the job of the settler's queue entry (+0x5C, its byte +0x10) goes to the settler and to this role */
    uint8_t job = MovingOf(settler).task->record.frames;
    frames = job;
    settler->RegisterForLogicUpdate(job);
    frames = 1;

    game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
    void *manager = ManagerOf(target);
    if (reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(manager)->AnyPileHasAvailable()) { /* 0x42C740 */
        job = MovingOf(settler).task->record.frames;
        frames = job;
        reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(manager)->AddWork(job);
        return;
    }
    ReleaseVirtual(settler, -1);
}

/* 0x444E60 (thiscall, one argument: the settler; ret 4). The list at +0x58 is circular: its sentinel is at +0x04 of the
   list head. */
void CBuilderRole::QueueStep(game::simulation::ObjectBase *settler)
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

/* 0x444DB0 (thiscall, one argument: the settler; ret 4) */
void CBuilderRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    switch (state) {
    case BUILDER_STATE_WALK_START:
        MovingOf(settler).frame = 1;
        game::roles::ISettlerRole::WalkSettler(settler, targetPos, 0);
        state = BUILDER_STATE_GOAL_WALK;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;

    case BUILDER_STATE_GET_JOB: {
        if (!CheckGoal(settler))
            return;
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        void *manager = ManagerOf(target);
        /* the manager's slot 19 gets the target and the settler's id (the call order of the original) */
        ((void (CC_THISCALL *)(void *, void *, unsigned))VFUNC(manager, 19))(manager, target, settler->id);
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(frames);
        MovingOf(settler).heading = static_cast<game::map::Heading>(byte2C);
        AtSite() = 1;
        return;
    }

    case BUILDER_STATE_RELEASED:
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate(1);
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
        AtSite() = 0;
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        if (target->HasNoFlag(ObjectFlags::Working) || targetId == 0) {
            ReleaseVirtual(settler, -1);
            return;
        }
        prevPos = settler->pos;
        int xy[3];
        /* the site's next offset: x, y and the third word (byte2C takes its low byte) */
        reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(ManagerOf(target))->NextOffset(xy);
        game::roles::ISettlerRole::SetTargetPos(settler, xy[0], xy[1]);
        GoalTable::Send(settler, settler->Race(), BUILDER_GOAL_WORD);
        byte2C = (uint8_t)xy[2];
        return;
    }

    case BUILDER_EVENT_CLEAR_A:
    case BUILDER_EVENT_CLEAR_B:
        ReleaseVirtual(settler, ev->flags);
        return;

    default:
        if (settler->HasFlag(ObjectFlags::OnUpdateList))
            return;
        settler->RegisterForLogicUpdate(1);
        return;
    }
}

/* 0x444EB0 (thiscall, two arguments: the settler, the value; ret 8; returns true when the base release did) */
uint8_t CBuilderRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (targetId != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        void *manager = ManagerOf(target);
        void *siteRole = CallRtDynamicCast(manager, game::RttiTypes::RoleSource(), game::RttiTypes::RoleTarget928());
        if (siteRole != 0)
            reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(siteRole)->DecrementCountersOf(settler->id);
    }

    bool wasAtSite = AtSite() == 1;
    if (ReleaseBase(settler, value))
        return 1;

    if (wasAtSite && FindCellNear(settler, 3)) {
        MovingOf(settler).frame = 1;
        game::roles::ISettlerRole::WalkSettler(settler, prevPos, static_cast<int>(Bits(ObjectFlags::SettlerGoal)));
        state = BUILDER_STATE_GOAL_WALK;
        MovingOf(settler).action = game::EntityAction::Walk;
        return 0;
    }
    MovingOf(settler).frame = 1;
    state = BUILDER_STATE_RELEASED;
    return 0;
}

/* 0x444C40 (thiscall, one argument: the stream; ret 4). The base dump runs first (ISettlerRole's, 0x458920), then ' ',
   1 (unsigned), ' '; then the byte +0x2C as a signed int (movsx) and the byte +0x2D as a signed int, each as ' ' value ' '. */
void CBuilderRole::Dump(msvc6::OStream &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(static_cast<int8_t>(byte2C)) << ' ';
    stream << ' ' << static_cast<int>(static_cast<int8_t>(AtSite())) << ' ';
}

/* the byte at +0x2D of the object (see the header) */
uint8_t &CBuilderRole::AtSite()
{
    return byte2D;
}

}
}
}

CC_THISCALL game::roles::settlers::CBuilderRole *S4R_CBuilderRole_Construct(game::roles::settlers::CBuilderRole *self){
    auto result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CBuilderRole *S4R_CBuilderRole_ScalarDeleting(game::roles::settlers::CBuilderRole *self, unsigned flags){
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBuilderRole_TypeId(game::roles::settlers::CBuilderRole *self){
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBuilderRole_Kind(game::roles::settlers::CBuilderRole *self){
    auto result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuilderRole_ReleaseWalk(game::roles::settlers::CBuilderRole *self, game::movement::CWalking *walk){
    self->ReleaseWalk(walk);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuilderRole_ReleaseWalkAndClear(game::roles::settlers::CBuilderRole *self, game::movement::CWalking *walk){
    self->ReleaseWalkAndClear(walk);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CBuilderRole_CreateWalk(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler){
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuilderRole_GetJob(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler){
    self->GetJob(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuilderRole_QueueStep(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler){
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuilderRole_LogicUpdate(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler){
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuilderRole_HandleEvent(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev){
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBuilderRole_Release(game::roles::settlers::CBuilderRole *self, game::simulation::ObjectBase *settler, int value){
    auto result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x444B90 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the vtable 0x5C6720, the version (must be 1),
   the byte at +0x2C and the byte at +0x2D (each read as a short, the low byte kept). */
game::roles::settlers::CBuilderRole *game::roles::settlers::CBuilderRole::ConstructForLoad(msvc6::IStream &stream)
{
    ISettlerRole::Load(stream);
    msvc6::UnwindGuard onThrow([this] { ISettlerRole::SetVtableOnly(); });
    vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005C6720u));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    short raw = 0;
    stream >> (&raw);
    byte2C = static_cast<uint8_t>(raw);
    stream >> (&raw);
    byte2D = static_cast<uint8_t>(raw);
    onThrow.Dismiss();
    return this;
}

game::roles::settlers::CBuilderRole *CC_THISCALL S4R_CBuilderRole_ConstructForLoad(game::roles::settlers::CBuilderRole *self, void *stream)
{
    game::roles::settlers::CBuilderRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CBuilderRole_Dump(game::roles::settlers::CBuilderRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
