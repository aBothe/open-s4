/**
 * @file CMushroomFarmerRole.cpp
 * @brief CMushroomFarmerRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CMushroomFarmerRole.cpp` (class CMushroomFarmerRole, vtable 0x5C7B54, role id 0xF = MUSHROOMFARMER)
 *   the mushroom farmer role, partly rebuilt. Rebuilt and hooked: Construct (0x450550, the factory's type 0xF: the base constructor, the vtable, the dword +0x2C cleared), QueueStep (0x450A90, slot 9), Release (0x450CD0, slot 16), TypeId (0x450570, slot 18). Rebuilt, not hooked yet: MakeWalker (0x4506D0, slot 5). Rebuilt, not hooked yet: the scalar deleting destructor (0x450590, slot 2; its body 0x4505B0 is ISettlerRole::SetVtableOnly). Also rebuilt and hooked: the logic step (slot 10, 0x4508D0) and the goal handler (slot 14, 0x450AC0). Original: the slots 0, 1, 7, 8, 11, 15. Checked: checkrets 2126 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1, mayans1 (6/6 each, fast start).
 */

/* CMushroomFarmerRole.cpp - CMushroomFarmerRole (CMushroomFarmerRole.hpp): 0x450A90 (QueueStep, slot 9), 0x450CD0 (Release,
   slot 16), 0x450570 (TypeId, slot 18) */
#include "game/CDarkTribe.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "msvc6.h"
#include "game/net/CNetGame.hpp"
#include "util/Traces.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/GoalFinder.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CMushroomFarmerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/EntityAction.hpp"
#include "util/CRandom.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/CGameType.hpp"
#include "game/states/CStateGame.hpp"

using game::simulation::CObjectList;

/* the trace of the logic step's default branch (0x629F98) */
static inline const char * MushroomTextTakejobUnknown() { return "MushroomFarmerRole - TakeJob unknown task"; }
static inline const char * TextMushroomUpdateUnknown() { return "MushroomfarmerRole - Update unknown task"; }

#define MUSHROOM_STATE_AT_END   0x11       /* the role state set by the queue step when the list has no next entry */

/* the settler's field the queue step uses (the settler object is larger than ObjectBase) */

/* the settler's slot 26 is MovingEntity::ClearEvents (0x471340, DIRECT in the IMovingEntity family): the release calls it through CallClearEvents */

/* the trace of the update's default branch (0x629F6C) */

namespace game {
namespace roles {
namespace settlers {

/* 0x450550 (thiscall, no arguments; ret 0; returns this) */
CMushroomFarmerRole *CMushroomFarmerRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    dword2C = 0;
    return this;
}

/* 0x450650 (thiscall, one argument: the stream; ret 4). The base dump 0x458920 (ISettlerRole, not rebuilt) runs first, with
   this (ecx is still the object). Then ' ' 2 ' ', ' ' the dword +0x2C (unsigned) ' '. */
void CMushroomFarmerRole::Dump(io::stream::TextWriter &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 2u << ' ';
    stream << ' ' << static_cast<unsigned>(dword2C) << ' ';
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
    game::roles::ISettlerRole::LogicStep(settler); /* the base wrapper: dispatches through the vtable slot 10 */
}

/* 0x450CD0 (thiscall, two arguments: the settler, the value; ret 8). Virtual slot 16. The role's target object (targetId,
   CObjectList) gets its slot 16 with the settler's id when the target is set; then the settler's slot 26
   runs with no arguments. Returns 0 (the original's `xor al, al`). */
uint8_t CMushroomFarmerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value; /* the original never reads the value */
    if (targetId != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        target->EntitySlot16(settler->id);
    }
    MovingOf(settler).CallClearEvents();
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
        BaseStep(settler);
        return;
    }
    if (state != 0x10 && state != 0x19)
        return;

    int8_t remainingDuration = duration;
    uint8_t framesLimit = frames;
    uint8_t ticksTaken = (static_cast<int>(remainingDuration) > static_cast<int>(framesLimit)) ? framesLimit : static_cast<uint8_t>(remainingDuration);
    int8_t remainingAfterTake = static_cast<int8_t>(remainingDuration - ticksTaken);
    duration = remainingAfterTake;
    if (remainingAfterTake > 0) {
        settler->RegisterForLogicUpdate(ticksTaken);
        return;
    }

    if (state == 0x10) {
        if (taskObjectId != 0) {
            game::simulation::ObjectBase *target = CObjectList::Instance()[taskObjectId];
            target->ApplyDamage(1); /* SubHealth(1) */
        }
    } else {
        /* the deco pool entry of the settler's kind (+0x20 low nibble) and its word at +0x0C; the table at 0x72E154 */
        const game::roles::SettlerSearchEntry *typeRecord = game::roles::SettlerTypeEntry::At(settler->type + 70u * (static_cast<unsigned>(settler->Race()))).Record();
        int decoX = (static_cast<int>(settler->pos) & 0xFFFF) - typeRecord[1].offsetX;
        int decoY = (static_cast<int>(settler->pos) >> 16) - typeRecord[1].offsetY;
        uint32_t plantedDecoId = dword2C;
        game::simulation::CDecoObjects::Instance().RemoveAt(decoX, decoY, plantedDecoId, 0, 0); /* 0x40E9A0, original */
        dword2C = 0;
    }
    ReleaseStep(settler);
}

/* 0x450850 (thiscall, one argument: the settler; ret 4). Virtual slot 8. See the header. */
void CMushroomFarmerRole::Update(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    switch (state) {
    case 0x0D: {
        int frameSum = static_cast<int>(elapsedTicks) + static_cast<int>(mover.frame);
        int framesPerCycle = static_cast<int>(static_cast<uint8_t>(frames));
        /* bug of the original fixed: a frame count of 0 divided by zero */
        mover.frame = static_cast<uint8_t>(framesPerCycle != 0 ? frameSum % framesPerCycle : 0);
        return;
    }
    case 0x15:
        mover.frame = static_cast<uint8_t>(mover.frame - static_cast<uint8_t>(elapsedTicks));
        return;
    case 0x16: {
        uint8_t newFrame = static_cast<uint8_t>(mover.frame + static_cast<uint8_t>(elapsedTicks));
        mover.frame = newFrame;
        if (newFrame < static_cast<uint8_t>(frames))
            return;
        mover.frame = 0;
        return;
    }
    default:
        S4R_Trace(TextMushroomUpdateUnknown());
        return;
    }
}

}
}
}

CC_THISCALL game::roles::settlers::CMushroomFarmerRole *S4R_CMushroomFarmerRole_Construct(game::roles::settlers::CMushroomFarmerRole *self)
{
    return (::new (self) game::roles::settlers::CMushroomFarmerRole(game::roles::ISettlerRole::Created{}));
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
    return game::roles::settlers::CMushroomFarmerRole::GlobalReturned();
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
    reinterpret_cast<game::movement::CWalking *>(walker)->Reregister(); /* 0x526010 */
}

void CC_THISCALL S4R_CMushroomFarmerRole_ReregisterWalker(game::roles::settlers::CMushroomFarmerRole *self, void *walker)
{
    self->ReregisterWalker(walker);
    S4R_NO_TAIL_JUMP();
}

/* 0x4506C0 (virtual slot 11; thiscall, one argument; ret 4): the same registration as slot 3 */
void game::roles::settlers::CMushroomFarmerRole::ReregisterWalkerSlot11(void *walker)
{
    reinterpret_cast<game::movement::CWalking *>(walker)->Reregister(); /* 0x526010 */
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
    unsigned player = settler->Player();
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

/* 0x4508D0 (thiscall, one argument: the settler; ret 4). Virtual slot 10. The cursor of the settler is set from its task record,
   then the switch on the state (the map at 0x450A70 and the table at 0x450A4C, states 7 to 33). */
void game::roles::settlers::CMushroomFarmerRole::LogicStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    SetCursor(settler, mover.task->record);

    switch (static_cast<int>(state)) {
    case 7:
    case 10:
    case 33: {
        /* walk to the target: the target is the position plus the task's step; state 33 walks with the 0x2000 flag */
        mover.frame = 1;
        const uint32_t targetX = static_cast<uint32_t>(targetPos.X()) & 0xFFFFu;
        const int32_t targetY = targetPos.Y();
        const uint32_t packed = (static_cast<uint32_t>(stepY + targetY) << 16) + static_cast<uint32_t>(static_cast<int32_t>(stepX));
        const int target = static_cast<int>(targetX + packed);
        targetPos = game::map::MapPosition(target);
        WalkSettler(settler, target, state == 0x21 ? 0x2000 : 0);
        state = 6;
        mover.action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }
    case 14:
        /* walk back to the position the target was set from */
        mover.frame = 1;
        WalkSettler(settler, prevPos, 0);
        state = 6;
        mover.action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    case 13:
    case 16:
        mover.action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(static_cast<uint8_t>(frames));
        return;
    case 17: {
        /* a random delay of 1 to 16 ticks from the shared random generator (the seed at 0xA32A04 + 0x4C) */
        mover.action = game::EntityAction::None;
        util::CRandom *rng = &game::CGameType::Running().random;
        settler->RegisterForLogicUpdate(static_cast<int>((rng->Step() >> 16) & 0xF) + 1);
        return;
    }
    case 21:
        mover.action = game::EntityAction::InPlace;
        mover.frame = static_cast<uint8_t>(frames - 1);
        settler->RegisterForLogicUpdate(static_cast<int>(duration) / 2);
        return;
    case 22:
        mover.action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(static_cast<int>(duration) / 2 - 1);
        return;
    case 24: {
        /* the target building's role gets the settler's id (slot 19, two arguments: the target and the id); no target: nothing */
        if (targetId == 0)
            return;
        targetPos = game::map::MapPosition();
        walkX = 0.0f;
        walkY = 0.0f;
        mover.action = game::EntityAction::InPlace;
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        game::roles::IBuildingRole *role = static_cast<game::simulation::CBuilding *>(target)->role;
        role->CallForwardSlot18(target, settler->id);
        return;
    }
    case 25:
        mover.action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(static_cast<uint8_t>(frames));
        return;
    default:
        S4R_Trace(MushroomTextTakejobUnknown());
        return;
    }
}

/* the release of the goal finder path (the release with -1 of the role, then the goal finder's slot 1 with the settler's id and 0) */
static void MushroomReleaseToFinder(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseVirtual(settler, -1);
    game::GoalFinder::Current()->CallSlot1(settler->id, 0);
}

/* 0x450AC0 (thiscall, two arguments: the settler, the event; ret 8). Virtual slot 14. The jump table of the event type (type - 1,
   9 entries): 1 and 2 object goals, 6 the entity goal, 9 release; 3, 4, 5, 7, 8 and the others set the EventPending flag. */
void game::roles::settlers::CMushroomFarmerRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    const game::RaceKind kind = settler->Race();

    if (ev->type == 9) {
        MushroomReleaseToFinder(this, settler);
        return;
    }

    if (ev->type == 1 || ev->type == 2) {
        if (targetId == 0) {
            MushroomReleaseToFinder(this, settler);
            return;
        }
        game::roles::SettlerTypeEntry *entry = game::roles::GoalTable::Entry(kind, settler->type);
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        SetTarget(settler, static_cast<game::simulation::CBuilding *>(target)->point48);
        /* type 2 sends the word at +2 when the event has an entity, otherwise the word at +0 (as type 1) */
        const unsigned offset = (ev->type == 2 && ev->entity != 0) ? 2 : 0;
        game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, offset));
        return;
    }

    if (ev->type == 6) {
        dword2C = ev->entity;
        game::roles::SettlerTypeEntry *entry = game::roles::GoalTable::Entry(kind, settler->type);
        SetTarget(settler, static_cast<int>(ev->flags));
        game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 4));
        return;
    }

    settler->AddFlag(game::simulation::ObjectFlags::EventPending);
}

/* 0x450590 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   0x4505B0 is ISettlerRole::SetVtableOnly (rebuilt); the object is freed only with bit 0 of the flags. */
game::roles::settlers::CMushroomFarmerRole *game::roles::settlers::CMushroomFarmerRole::ScalarDeleting(unsigned flags)
{
    this->CMushroomFarmerRole::~CMushroomFarmerRole();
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

CC_THISCALL void S4R_CMushroomFarmerRole_LogicStep(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMushroomFarmerRole_HandleEvent(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMushroomFarmerRole_Dump(game::roles::settlers::CMushroomFarmerRole *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4505C0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CMushroomFarmerRole.hpp). The base
   load ISettlerRole::Load runs first; its unwind action is ISettlerRole::SetVtableOnly (0x444C30). */
game::roles::settlers::CMushroomFarmerRole *game::roles::settlers::CMushroomFarmerRole::ConstructForLoad(io::stream::TextReader &stream)
{
    ISettlerRole::Load(stream);


    unsigned version = 0;
    stream >> (&version);
    if (version == 1) {
        dword2C = 0;
    } else if (version == 2) {
        unsigned value = 0;
        stream >> (&value);
        dword2C = static_cast<int32_t>(value);
    } else {
        game::persistence::ThrowInvalidEntityVersion();
    }
    return this;
}

game::roles::settlers::CMushroomFarmerRole *CC_THISCALL S4R_CMushroomFarmerRole_ConstructForLoad(game::roles::settlers::CMushroomFarmerRole *self, void *stream)
{
    game::roles::settlers::CMushroomFarmerRole *result = (::new (self) game::roles::settlers::CMushroomFarmerRole)->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
