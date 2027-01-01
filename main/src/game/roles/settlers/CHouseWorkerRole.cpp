/**
 * @file CHouseWorkerRole.cpp
 * @brief CHouseWorkerRole (RTTI)
 * @details
 *   `src/game/roles/CHouseWorkerRole.cpp` (class CHouseWorkerRole, vtable 0x5C7890)
 *   the shared house worker role (stone cutter, woodworker, sawmill worker and others, per the game; the planter is a candidate, unconfirmed): all vtable functions, slot 1 (0x44EEF0, Dump, the debug dump through the stream library) included. Rebuilt: LogicUpdate (0x44F3D0, slot 10: the states 0, 1, 3, 4, 5, 0xA, 0x11, 0x18, with the walk), HandleEvent (0x44F720, slot 14: events 1, 3, 4, 9), PopAndUpdate (0x44F6F0, slot 9), TickStep (0x44F070, slot 7), WalkAdvance (0x44F300, slot 8), UnregisterWalk (0x44F010), ClearWalk (0x44F020), MakeWalker (0x44F040), Kind (0x44EEB0), TypeId (0x44EEC0, slot 0), scalar destructor (0x44EED0). Boundary (original): 0x459020, 0x479FD0, 0x526010, 0x5257F0, 0x41A560, 0x469AC0, the base release and steps, the debug dump. Checked: 899 hooks, 0 mismatches; hunt map 60 s with the house worker hooks on and off: 363 of 363 trace lines identical, no crash. Logic states 0, 1, 3, 4, 5, 0xA, 0x11, 0x18 ran; state 2 did not run on this map (unverified).
 */

/* CHouseWorkerRole.cpp - CHouseWorkerRole (CHouseWorkerRole.hpp): 0x44F3D0 (LogicUpdate), 0x44F720 (HandleEvent),
   0x44F6F0 (PopAndUpdate), and the walk of the state 7 (WalkTarget, 0x44F449) */
#include "game/roles/TypedBuildingRole.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/objects/MovingEntity.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/net/CNetGame.hpp"
#include "util/Traces.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/CGameClock.hpp"
#include "game/roles/settlers/CHouseWorkerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/CGameType.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/CSettler.hpp"

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* states of the role (its byte at +0x04): the case labels of the original; the names are guesses */
#define HOUSE_STATE_WALK      0      /* walk: target from the walk computation (0x44F449) */
#define HOUSE_STATE_WALK_B    1      /* 1 and 3: task from the role's byte at +7, minus 1 */
#define HOUSE_STATE_STEP      2      /* task from the role's byte at +6 (capped at 0x1F) */
#define HOUSE_STATE_HALF      4      /* 4 and 5: task from the role's byte at +6, halved */
#define HOUSE_STATE_STEP_OFF  0xA    /* one walk step by the stored offsets (0x44F618) */
#define HOUSE_STATE_RANDOM    0x11   /* a random task of 1 to 4 (0x44F412) */
#define HOUSE_STATE_OBJECT    0x18   /* the object's manager call (0x44F660) */

/* event types of the role (the event's +0x04) */
#define HOUSE_EVENT_OBJECT    1      /* goal on an object (object id at +0x0C) */
#define HOUSE_EVENT_WORK      3      /* goal with the entity (+0x10), then the task setter with the flags (+0x14) */
#define HOUSE_EVENT_WORK2     4      /* the task setter with the flags, then the goal with the entity */
#define HOUSE_EVENT_RELEASE   9      /* release with the flags (+0x14) */

/* the walk constants: stored as floats in the exe (12.0, 24.0, 1/12, 1/24, 0.5); the x87 code multiplies in extended precision */
#define HOUSE_WALK_Y_SCALE    12.0
#define HOUSE_WALK_X_SCALE    24.0
#define HOUSE_WALK_INV_Y      0.0833333358168602   /* 1/12 as the float stored at 0x5C7918 */
#define HOUSE_WALK_INV_X      0.0416666679084301   /* 1/24 as the float stored at 0x5C7914 */
#define HOUSE_WALK_ROUND      0.5

/* the walk step's floats (role offsets, raw: the base interface names the byte at +0x2C) and the settler's raw fields */

/* original functions still called (their stack cleanup as in the disassembly) */

#define TEXT_UNKNOWN_EVENT  ("ConvertEventIntoGoal HouseWorker - unknown event %u")   /* "ConvertEventIntoGoal HouseWorker - unknown event %u" */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the goal of a settler: the lookup (kind, word) goes to the settler's slot 0x70 */
void SendGoal(game::simulation::ObjectBase *settler, game::RaceKind kind, uint16_t word)
{
    GoalTable::Send(settler, kind, word);
}

}

/* 0x44EEC0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id */
int CHouseWorkerRole::TypeId()
{
    return CHouseWorkerRole::GlobalTypeId();
}

/* 0x44F3D0 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    MovingOf(settler).lastStepTick = static_cast<int>(game::CGameClock::Instance().GetTick());
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    /* the state indexes the jump table directly (the original has no -7 here: `movsx eax, [esi+4]; cmp eax, 0x18`) */
    int stateValue = (int8_t)state;
    if ((unsigned)stateValue > 0x18)
        return;

    switch (stateValue) {
    case HOUSE_STATE_WALK:                 /* 0 (0x44F449) */
        WalkTarget(settler);
        return;

    case HOUSE_STATE_WALK_B:               /* 1 (0x44F549) and 3 (0x44F5F1): the task from the role's byte at +7, minus 1 */
    case 3:
        if (!CheckGoal(settler))
            return;
        settler->RegisterForLogicUpdate((int)(uint8_t)(frames - 1));
        return;

    case HOUSE_STATE_STEP:                 /* 2 (0x44F570): the task from the role's byte at +6, capped at 0x1F */
    {
        if (!CheckGoal(settler))
            return;
        uint8_t remainingTicks = (uint8_t)duration;
        settler->RegisterForLogicUpdate(remainingTicks > 0x1F ? 0x1F : (int)(int8_t)remainingTicks);
        return;
    }

    case HOUSE_STATE_HALF:                 /* 4 (0x44F5AD) and 5 (0x44F5C7): the task is half of the role's byte at +6 */
    case 5: {
        if (!CheckGoal(settler))
            return;
        if (stateValue == HOUSE_STATE_HALF)
            MovingOf(settler).frame = (uint8_t)(frames - 1);   /* the role's byte at +7 */
        int durationValue = (int8_t)duration;
        settler->RegisterForLogicUpdate((durationValue - (durationValue >> 31)) >> 1);   /* signed division by 2, rounded toward zero */
        return;
    }

    case HOUSE_STATE_STEP_OFF: {           /* 0xA (0x44F618): one walk step by the stored offsets */
        MovingOf(settler).frame = 1;
        int targetPacked = targetPos;
        int newTargetPacked = (targetPacked & 0xFFFF) + ((((targetPacked >> 16) + (int)stepY) << 16) + (int)stepX);
        targetPos = newTargetPacked;
        game::roles::ISettlerRole::WalkSettler(settler, newTargetPacked, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case HOUSE_STATE_RANDOM: {
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate((int)((game::CGameType::Running().random.Next() & 3) + 1));
        return;
    }

    case HOUSE_STATE_OBJECT: {
        if (!CheckGoal(settler))
            return;
        MovingOf(settler).RemoveFlag(ObjectFlags::Visible);   /* and bh, 0xfe: bit 0x100 of the settler's flags */
        MovingOf(settler).action = game::EntityAction::InPlace;
        walkX = 0.0f;
        walkY = 0.0f;
        game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
        void *manager = static_cast<game::simulation::CBuilding *>(obj)->role;
        static_cast<game::roles::IBuildingRole *>(manager)->VirtualSlot19(obj, settler->id);
        return;
    }

    default:
        return;
    }
}

/* the walk target of the state 7 (0x44F449, the x87 code in the original): the x and y offsets of the role (+0x0E, +0x10)
   and the stored floats (+0x24, +0x28) give two distances; the larger step count n = 9 * max(R1, R2) divides the walk
   vector, which is stored as the floats +0x2C and +0x30. */
void CHouseWorkerRole::WalkTarget(game::simulation::ObjectBase *settler)
{
    if (!CheckGoal(settler))
        return;
    MovingOf(settler).action = game::EntityAction::InPlace;

    double y = (double)(int)stepY;
    double x = (double)(int)stepX;
    float currentWalkX = walkX;
    float currentWalkY = walkY;

    /* x87: y*12 and x*24 - y*12, the first distance is stored as a float (distanceX) */
    double yScaled = y * HOUSE_WALK_Y_SCALE;
    float distanceX = (float)((x * HOUSE_WALK_X_SCALE - yScaled) - (double)currentWalkX);
    /* distanceY is kept in extended precision in the original (no store) */
    double distanceY = yScaled - (double)currentWalkY;

    int absoluteDistanceY = (int)distanceY;   /* _ftol: truncation */
    if (absoluteDistanceY < 0) absoluteDistanceY = -absoluteDistanceY;
    double scaledDistanceY = (double)absoluteDistanceY * HOUSE_WALK_INV_Y + HOUSE_WALK_ROUND;
    int stepCountY = (int)scaledDistanceY;

    double distanceDifference = (double)distanceX - distanceY;
    int absoluteDistanceX = (int)distanceDifference;
    if (absoluteDistanceX < 0) absoluteDistanceX = -absoluteDistanceX;
    double scaledDistanceX = (double)absoluteDistanceX * HOUSE_WALK_INV_X + HOUSE_WALK_ROUND;
    int stepCountX = (int)scaledDistanceX;

    int largerStepCount = (stepCountX < stepCountY) ? stepCountY : stepCountX;
    int stepCount = 9 * largerStepCount;
    duration = (uint8_t)stepCount;

    if (stepCount <= 0) {
        walkStepX = 0.0f;
        walkStepY = 0.0f;
        settler->RegisterForLogicUpdate(1);
        return;
    }

    double stepFraction = 1.0 / (double)stepCount;
    walkStepX = (float)(stepFraction * (double)distanceX);
    walkStepY = (float)(stepFraction * distanceY);
    settler->RegisterForLogicUpdate(9);
}

/* 0x44F720 (thiscall, two arguments: the settler, the event; ret 8) */
void CHouseWorkerRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    const game::RaceKind kind = settler->Race();
    unsigned settlerType = settler->type;

    switch (ev->type) {
    case HOUSE_EVENT_OBJECT: {
        if (!CheckGoal(settler))
            return;
        game::roles::SettlerTypeEntry *entry = GoalTable::Entry(kind, settlerType);
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        targetId = target->id;
        SetTarget(settler, static_cast<game::simulation::CBuilding *>(target)->point48);
        SendGoal(settler, kind, GoalTable::Word(entry, 0));
        return;
    }

    case HOUSE_EVENT_WORK:
        if (!CheckGoal(settler))
            return;
        SendGoal(settler, kind, (uint16_t)ev->entity);
        SetTask((int)ev->flags);
        return;

    case HOUSE_EVENT_WORK2:
        if (!CheckGoal(settler))
            return;
        SetTask((int)ev->flags);
        SendGoal(settler, kind, (uint16_t)ev->entity);
        return;

    case HOUSE_EVENT_RELEASE:
        ReleaseVirtual(settler, (int)ev->flags);
        return;

    default:
        /* other events: the settler is passed on unless it was already converted into a goal */
        if (settler->HasNoFlag(ObjectFlags::EventHandled)) {
            S4R_Trace(TEXT_UNKNOWN_EVENT, ev->type);
            settler->RegisterForLogicUpdate(1);
        }
        return;
    }
}

/* 0x44F6F0 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::PopAndUpdate(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    if (mover.task != mover.taskList->sentinel) {
        LogicStep(settler);   /* the logic step (slot 10) */
    } else {
        state = 0x11;
    }
}

/* 0x44F010 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::UnregisterWalk(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
}

/* 0x44F020 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::ClearWalk(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
    walkX = 0.0f;
    walkY = 0.0f;
}

/* 0x44F040 (thiscall, one argument: the settler; ret 4): the walker of the settler's player; the walker's slot 2 gets (-1, 0) */
void *CHouseWorkerRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    int player = (int)(MovingOf(settler).Player());
    void *walker = S4R_CWalking_Create(1, player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

/* 0x44EEF0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump (0x458920) runs first; then
   ' ' 1 ' ' (the stream's operator<< on the char and the unsigned), the float bits of +0x2C (through OutFloatBits, which writes
   ' ' float ' ' and zeroes the bits of NaN and the infinities as the original does) and the float bits of +0x30 the same way. */
void CHouseWorkerRole::Dump(io::stream::TextWriter &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 1u << ' ';
    stream.PutFloatBits(__builtin_bit_cast(uint32_t, walkStepX));
    stream.PutFloatBits(__builtin_bit_cast(uint32_t, walkStepY));
}

/* 0x44F300 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::WalkAdvance(game::simulation::ObjectBase *settler)
{
    int stateValue = (int8_t)state;
    uint8_t *framePointer = &static_cast<game::simulation::MovingEntity *>(settler)->frame;
    unsigned elapsedCount = elapsedTicks;

    if (stateValue == 0) {
        unsigned framesCycle = frames;
        /* bug of the original fixed: a frame count of 0 divided by zero */
        unsigned wrappedFrame = framesCycle != 0 ? ((unsigned)*framePointer + elapsedCount) % framesCycle : 0;
        *framePointer = (uint8_t)wrappedFrame;
        if (wrappedFrame == 0 && framesCycle > 1)
            *framePointer = 1;
        float currentWalkX = walkX;
        float currentWalkY = walkY;
        float stepWalkX = walkStepX;
        float stepWalkY = walkStepY;
        for (unsigned i = 0; i < elapsedCount; ++i) {
            currentWalkX = (float)((double)currentWalkX + (double)stepWalkX);
            currentWalkY = (float)((double)currentWalkY + (double)stepWalkY);
        }
        walkX = currentWalkX;
        walkY = currentWalkY;
        return;
    }

    if (stateValue == 4) {
        unsigned currentFrame = *framePointer;
        if (currentFrame <= elapsedCount)
            *framePointer = 0;
        else
            *framePointer = (uint8_t)(currentFrame - elapsedCount);
        return;
    }

    if (stateValue == 5) {
        unsigned frameSum = (unsigned)*framePointer + elapsedCount;
        unsigned framesCycle = frames;
        if (frameSum < framesCycle)
            *framePointer = (uint8_t)frameSum;
        else if (framesCycle != 0)
            *framePointer = (uint8_t)(framesCycle - 1);
        else
            *framePointer = 0;
    }
}

/* the release step: virtual slot 9 (0x24) with the settler */
void CHouseWorkerRole::ReleaseStep(game::simulation::ObjectBase *settler)
{
    PopAndUpdate(settler);   /* the slot 9 target, 0x44F6F0 */
}

/* 0x44F070 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::TickStep(game::simulation::ObjectBase *settler)
{
    if (!CheckGoal(settler))
        return;
    WalkStep(settler);

    int stateValue = (int8_t)state;
    if ((unsigned)stateValue > 6)
        return;

    switch (stateValue) {
    case 0: {                          /* 0x44F2B0: byte +6 minus 9; a positive result is a task of 9, else the release step */
        uint8_t dutyAfterNine = (uint8_t)(duration + 0xF7);
        duration = (int8_t)dutyAfterNine;
        if ((int8_t)dutyAfterNine > 0)
            settler->RegisterForLogicUpdate(9);
        else
            ReleaseStep(settler);
        return;
    }

    case 1:                            /* 0x44F1B3: the min of the two counters is taken off +6 and given as the task */
    case 3: {                          /* 0x44F21E: the same, with the settler's queue node byte (+0x10) to the role's +7 */
        uint8_t framesLimit = (uint8_t)frames;
        int dutyValue = (int8_t)duration;
        uint8_t ticksTaken = (dutyValue > (int)framesLimit) ? framesLimit : (uint8_t)duration;
        uint8_t dutyRest = (uint8_t)(duration - ticksTaken);
        duration = (int8_t)dutyRest;
        if ((int8_t)dutyRest > 0) {
            if (stateValue == 3) {
                frames = (int8_t)MovingOf(settler).task->record.frames;
            }
            settler->RegisterForLogicUpdate((int)ticksTaken);
            return;
        }
        if (stateValue == 1) {
            if (settler->settlerKind == SettlerKind::Healer) {
                game::simulation::CSettler *obj = CObjectList::Instance().Get<game::simulation::CSettler>(taskObjectId);
                if (obj != NULL)
                    obj->CallAddHealthCapped(-1);
            }
            ReleaseStep(settler);
            return;
        }
        /* state 3, the rest: the object of the work place (taskObjectId) gets the role's byte +0xB when its kind is 2 or 4 */
        uint32_t maxId = static_cast<uint32_t>(CObjectList::PeakId());
        if ((uint32_t)taskObjectId > maxId) {
            ReleaseStep(settler);
            return;
        }
        game::simulation::ObjectBase *obj = CObjectList::Instance()[taskObjectId];
        if (obj != NULL) {
            game::simulation::ObjectKind kind = obj->kind;
            if (kind == game::simulation::ObjectKind::VehicleAlt || kind == game::simulation::ObjectKind::Vehicle)
                static_cast<game::simulation::CVehicle *>(obj)->DecrementCounter((uint32_t)entity);
        }
        entity = 0;
        ReleaseStep(settler);
        return;
    }

    case 2: {                          /* 0x44F0A3: byte +6 minus 0x1F; a task of at most 0x1F, else the release step */
        uint8_t remainingAfterTask = (uint8_t)(duration - 0x1F);
        duration = (int8_t)remainingAfterTask;
        if ((int8_t)remainingAfterTask <= 0) {
            ReleaseStep(settler);
            return;
        }
        settler->RegisterForLogicUpdate(remainingAfterTask > 0x1F ? 0x1F : (int)(int8_t)remainingAfterTask);
        return;
    }

    case 4:                            /* 0x44F0EC: half of the counter +7 (unsigned) is taken off +6 */
    case 5: {                          /* 0x44F162: the same, with no decrement of the task */
        uint8_t half = (uint8_t)((uint8_t)frames >> 1);
        uint8_t dutyRest = (uint8_t)(duration - half);
        duration = (int8_t)dutyRest;
        if ((int)(int8_t)dutyRest < (int)half) {
            ReleaseStep(settler);
            return;
        }
        if (stateValue == 4 && settler->settlerKind == SettlerKind::Smith) {
            game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
            void *mgr = static_cast<game::simulation::CBuilding *>(obj)->role;
            entity = static_cast<game::roles::TypedBuildingRole *>(mgr)->byte17C;
        }
        game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
        void *mgr = static_cast<game::simulation::CBuilding *>(obj)->role;
        int id = static_cast<int>(static_cast<game::roles::IBuildingRole *>(mgr)->VirtualSlot14((int)entity));
        game::simulation::ObjectBase *target = CObjectList::Instance()[id];
        if (stateValue == 4) {
            static_cast<game::simulation::CPile *>(target)->AddAmount(1);
            int taskTicks = (int)half - 1;
            entity = 0;
            settler->RegisterForLogicUpdate(taskTicks);
        } else {
            static_cast<game::simulation::CPile *>(target)->TakeAmount(1);
            settler->RegisterForLogicUpdate((int)half);
        }
        return;
    }

    case 6:                            /* 0x44F0DA: clears the settler's byte +0x45 and runs the base step */
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;

    default:
        return;
    }
}

/* 0x44EEB0 (thiscall, no arguments): the constant 4 */
game::roles::SettlerRoleId CHouseWorkerRole::Kind()
{
    return game::roles::SettlerRoleId::HOUSE_WORKER;
}

/* 0x44EED0 (thiscall, one argument: the flags; ret 4): the base destructor 0x44ED70 sets the vtable back to the base interface;
   bit 0 of the flags frees the object (0x5AFEF6) */
void CHouseWorkerRole::Destroy(unsigned flags)
{
    this->CHouseWorkerRole::~CHouseWorkerRole();
    if (flags & 1)
        game_delete(this);
}

}
}
}

CC_THISCALL void S4R_CHouseWorkerRole_UnregisterWalk(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->UnregisterWalk(settler);
}

CC_THISCALL void S4R_CHouseWorkerRole_ClearWalk(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->ClearWalk(settler);
}

CC_THISCALL void *S4R_CHouseWorkerRole_MakeWalker(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    return self->MakeWalker(settler);
}

CC_THISCALL int S4R_CHouseWorkerRole_Kind(game::roles::settlers::CHouseWorkerRole *self)
{
    return static_cast<int>(self->Kind());
}

CC_THISCALL void S4R_CHouseWorkerRole_TickStep(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->TickStep(settler);
}

CC_THISCALL void S4R_CHouseWorkerRole_WalkAdvance(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->WalkAdvance(settler);
}

CC_THISCALL void S4R_CHouseWorkerRole_Dump(game::roles::settlers::CHouseWorkerRole *self, io::stream::TextWriter *stream)
{
    self->Dump(*stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::settlers::CHouseWorkerRole *S4R_CHouseWorkerRole_ScalarDeleting(game::roles::settlers::CHouseWorkerRole *self, unsigned flags)
{
    self->Destroy(flags);
    return self;
}

CC_THISCALL int S4R_CHouseWorkerRole_TypeId(game::roles::settlers::CHouseWorkerRole *self)
{
    int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CHouseWorkerRole_LogicUpdate(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
}

CC_THISCALL void S4R_CHouseWorkerRole_HandleEvent(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}

CC_THISCALL void S4R_CHouseWorkerRole_PopAndUpdate(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->PopAndUpdate(settler);
}

/* the factory case HOUSE_WORKER of CreateRole: the base constructor, then the walk step is zeroed */
game::roles::settlers::CHouseWorkerRole::CHouseWorkerRole(Created)
{
    ISettlerRole::Construct();
    dword2C = 0;      /* walkStepX */
    walkStepY = 0.0f;
}

/* 0x44ED80 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CHouseWorkerRole.hpp). */
game::roles::settlers::CHouseWorkerRole *game::roles::settlers::CHouseWorkerRole::ConstructForLoad(io::stream::TextReader &stream)
{
    ISettlerRole::Load(stream);


    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    walkStepX = ReadFloatToken(stream);
    walkStepY = ReadFloatToken(stream);
    return this;
}

game::roles::settlers::CHouseWorkerRole *CC_THISCALL S4R_CHouseWorkerRole_ConstructForLoad(game::roles::settlers::CHouseWorkerRole *self, void *stream)
{
    game::roles::settlers::CHouseWorkerRole *result = (::new (self) game::roles::settlers::CHouseWorkerRole)->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
