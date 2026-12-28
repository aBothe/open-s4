/**
 * @file CHunterRole.cpp
 * @brief CHunterRole (RTTI, vtable 0x5C79F8), RoleEvent (guess)
 * @details
 *   `src/game/roles/CHunterRole.cpp` (class CHunterRole, `game/roles/RoleEvent.hpp`)
 *   the hunter's settler role: HandleEvent (0x4502B0, slot 14: the goal events of a settler: type 1 an object goal, type 5 GATHER, type 9 release, other events logged and passed on through the settler's flags 0x20000000 and 0x470C70) and Release (0x450460, slot 16: the cell mark of the settler's position through 0x41B6F0, then the role's base release 0x459470). The goal table at 0x72E148 (44-byte entries, 70 per settler kind, the pointer at +0x1C). The settler is an ObjectBase (no CSettler class yet). Rebuilt with it (own hooks, see the rows below): ISettlerRole::SetTarget (0x458FE0), ISettlerRole::SetTask (0x444AA0), ISettlerRole::CheckGoal (0x459750), GoalTable::Lookup (0x4742F0), ObjectBase::RegisterForLogicUpdate (0x470C70). Boundary (original): 0x459470 (the role's base release, with its own EH frame), 0x41B6F0 (cell marks), 0x4767E0 (the object manager), the settler's slot 0x70 (0x453FB0), and the trace printf 0x4F69B0. Checked: `checkrets.py` 0 mismatches of 882 hooks; the hunt test map (`seedrun.ps1 -Mission hunt -Fast`, `S4REBUILD_TICKMS=10`, 70 s): 421 of 421 trace lines identical with and without the two hooks; temporary logs showed the rebuilt code running one object goal (type 1) and five GATHER events (type 5). Not reached by the test: the release (type 9, so Release is checked by reading only), the unknown-event path.
 */

/* CHunterRole.cpp - CHunterRole (CHunterRole.hpp): 0x4502B0 (HandleEvent) and 0x450460 (Release) */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/roles/ISettlerRole.hpp"
#include "game/simulation/CPileManager.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/settlers/CHunterRole.hpp"
#include "game/movement/CWalking.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/HexDistance.hpp"
#include "game/objects/CPile.hpp"
#include "msvc6_stream.h"
#include "game/simulation/CLogic.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;


/* event types of the role (the event's +0x04) */
#define ROLE_EVENT_OBJECT   1   /* goal on an object (object id at +0x0C) */
#define ROLE_EVENT_GATHER   5   /* GATHER: the hunter gathers for the entity at +0x10 */
#define ROLE_EVENT_RELEASE  9   /* release: sets bit 0x100 of the settler's flags */


/* original functions still called (their stack cleanup as in the disassembly) */

static inline const char * TextUnknownEvent() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629F0C)); } /* "ConvertEventIntoGoal HunterRole - unknown event %u" */
static inline const char * TextGatherSent() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629ED4)); } /* "HunterRole: GATHER was sent to Hunter %d for Entity %d" */
static inline const char * TextUpdateUnknownTask() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629E90)); } /* "HunterJob - Update unknown task" (ReduceFrame) */
static inline const char * TextTakejobUnknownTask() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629EB0)); } /* "HunterJob - TakeJob unknown task" (LogicStep) */
static inline const char * TextOutOfSector() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629E50)); } /* "HunterRole: Animal went out of our economy sector. Going home!" */
static inline const char * TextTookAnimal() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629E24)); } /* "HunterRole: Hunter %d took animal entity %d" */
static inline const char * TextMissedAnimal() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629DF0)); } /* "HunterRole: Hunter %d missed animal %d. Going home!" */
static inline const char * TextKilledAnimal() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629DB8)); } /* "HunterRole: Hunter %d killed animal %d. Harvesting..." */
static inline const char * TextNoChaseTarget() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00629D64)); } /* "No more animal in chasing mode! This may not happen! ..." (HasChaseTarget) */

namespace game {
namespace roles {
namespace settlers {

/* 0x4502B0 (thiscall, two arguments: the settler, the event; ret 8) */
void CHunterRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    const game::RaceKind kind = settler->Race();
    unsigned settlerType = settler->type;

    if (ev->type == ROLE_EVENT_OBJECT) {
        uint8_t *entry = GoalTable::Entry(kind, settlerType);
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        targetId = target->id;
        if (!CheckGoal(settler))
            return;
        SetTarget(settler, static_cast<game::simulation::CBuilding *>(target)->point48);
        GoalTable::Send(settler, kind, GoalTable::Word(entry, 0));
        return;
    }

    if (ev->type == ROLE_EVENT_GATHER) {
        uint8_t *entry = GoalTable::Entry(kind, settlerType);
        SetTarget(settler, (int)ev->flags);

        /* the cell of the role loses the bit (the cell byte at mapFlags[y * size + x]) */
        game::map::MapPosition targetCell(targetPos);
        unsigned x = targetCell.X();
        int y = targetCell.Y();
        uint8_t *cell = game::map::Landscape::Get().CellFlags() + (unsigned)((game::map::Landscape::Get().Size()) * y) + x;
        *cell &= ROLE_CELL_BIT_RELEASE;

        if (!CheckGoal(settler))
            return;
        SetTask((int)ev->entity);
        S4R_Trace(TextGatherSent(), (int)settler->id, (int)ev->entity);
        GoalTable::Send(settler, kind, GoalTable::Word(entry, 2));
        return;
    }

    if (ev->type == ROLE_EVENT_RELEASE) {
        settler->AddFlag(ObjectFlags::Visible);
        Release(settler, -1);
        return;
    }

    /* other events: the settler is passed on unless it was already converted into a goal */
    if (!CheckGoal(settler))
        return;
    if (settler->HasNoFlag(ObjectFlags::EventHandled)) {
        S4R_Trace(TextUnknownEvent(), ev->type);
        settler->RegisterForLogicUpdate(1);
    }
}

/* 0x450460 (thiscall, two arguments: the settler, the value; ret 8). Forced inline: the hook thunk must end in its own
   ret 8, not in a tail jump through a register (tools\checkrets.py cannot follow that). */
__attribute__((always_inline)) void CHunterRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (byte2C != 0) {
        int x = settler->pos.X();
        int y = settler->pos.Y();
        game::simulation::CPileManager::Instance()->DepositNear(x, y, (int)byte2C, 1);
    }
    ReleaseBase(settler, value);
    /* no tail jump: the hook thunk keeps its own ret 8 (checkrets cannot follow a jump through eax) */
    S4R_NO_TAIL_JUMP();
}

/* 0x44FA10 (thiscall, one argument: the stream; ret 4). The base dump 0x458920 (ISettlerRole, not rebuilt) runs first, with
   this (ecx is still the object). Then ' ' 1 ' ', ' ' the byte +0x2C (as int) ' '. */
void CHunterRole::Dump(msvc6::OStream &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(byte2C) << ' ';
}

}
}
}

CC_THISCALL void S4R_CHunterRole_HandleEvent(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}

CC_THISCALL void S4R_CHunterRole_Release(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler, int value)
{
    self->Release(settler, value);
}

/* 0x44F9D0 (thiscall, no arguments; ret 0; virtual slot 18): returns 8 */
int32_t game::roles::settlers::CHunterRole::ReturnEight()
{
    return 8;
}

/* 0x44F9E0 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x629D44 */
int32_t game::roles::settlers::CHunterRole::ReturnGlobal()
{
    return game::roles::settlers::CHunterRole::GlobalReturned();
}

/* 0x44FA70 (thiscall, one argument; ret 4; virtual slot 3): the cdecl registration 0x526010 with the argument */
void game::roles::settlers::CHunterRole::ReregisterWalker(void *walker)
{
    reinterpret_cast<game::movement::CWalking *>(walker)->Reregister(); /* 0x526010 */
}

void CC_THISCALL S4R_CHunterRole_ReregisterWalker(game::roles::settlers::CHunterRole *self, void *walker)
{
    self->ReregisterWalker(walker);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CHunterRole_ReturnEight(game::roles::settlers::CHunterRole *self)
{
    const int32_t result = self->ReturnEight();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CHunterRole_ReturnGlobal(game::roles::settlers::CHunterRole *self)
{
    const int32_t result = self->ReturnGlobal();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x44FA80 (virtual slot 11; thiscall, one argument; ret 4): the cdecl registration of CWalking (0x526010), then byte2C = 0 */
void game::roles::settlers::CHunterRole::ReregisterWalkerClearMark(void *walker)
{
    reinterpret_cast<game::movement::CWalking *>(walker)->Reregister(); /* 0x526010 */
    byte2C = 0;
}

void CC_THISCALL S4R_CHunterRole_ReregisterWalkerClearMark(game::roles::settlers::CHunterRole *self, void *walker)
{
    self->ReregisterWalkerClearMark(walker);
    S4R_NO_TAIL_JUMP();
}

/* 0x44FFB0 (virtual slot 8; thiscall, one argument: the settler; ret 4). See the header. */
void game::roles::settlers::CHunterRole::ReduceFrame(game::simulation::MovingEntity *settler)
{
    if (state == 4 || state == 0x15) {
        /* the compare is on the full values (cmp eax, edx); only the subtraction is a byte (sub al, dl) */
        const uint32_t frame = settler->frame;
        if (frame > elapsedTicks)
            settler->frame = static_cast<uint8_t>(frame - static_cast<uint8_t>(elapsedTicks));
        else
            settler->frame = 0;
    } else {
        S4R_Trace(TextUpdateUnknownTask());
    }
}

void CC_THISCALL S4R_CHunterRole_ReduceFrame(game::roles::settlers::CHunterRole *self, game::simulation::MovingEntity *settler)
{
    self->ReduceFrame(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x44F930 (thiscall, no arguments; ret 0): the base vtable (ISettlerRole, 0x5C67A8) is stored at +0; nothing else. */
void game::roles::settlers::CHunterRole::DtorBody()
{
    vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005C67A8));
}

/* 0x44F9F0 (thiscall, one argument: the flags; ret 4; virtual slot 2): the body, then the object is freed when bit 0 is set. */
game::roles::settlers::CHunterRole *game::roles::settlers::CHunterRole::ScalarDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

void CC_THISCALL S4R_CHunterRole_DtorBody(game::roles::settlers::CHunterRole *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

game::roles::settlers::CHunterRole *CC_THISCALL S4R_CHunterRole_ScalarDtor(game::roles::settlers::CHunterRole *self, uint32_t flags)
{
    game::roles::settlers::CHunterRole *result = self->ScalarDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x450280 (thiscall, one argument: the settler; ret 4). Virtual slot 9. See the header. */
#define HUNTER_STATE_AT_END 0x11   /* the role state set when the list has no next entry */

void game::roles::settlers::CHunterRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    game::tasks::EntityTaskNode *next = mover.task->next;
    mover.task = next;

    game::tasks::EntityTaskList *queue = mover.taskList;
    game::tasks::EntityTaskNode *tail = queue->sentinel;
    if (next == tail) {
        state = HUNTER_STATE_AT_END;
        return;
    }
    game::roles::ISettlerRole::LogicStep(settler);
}

CC_THISCALL void S4R_CHunterRole_QueueStep(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* walker type of the hunter (the first argument of 0x5257F0) */
#define HUNTER_WALKER_TYPE 1

/* 0x44FAA0 (thiscall, one argument: the settler; ret 4). The this pointer is not read. */
void *game::roles::settlers::CHunterRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->Player();
    void *walker = S4R_CWalking_Create(HUNTER_WALKER_TYPE, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

CC_THISCALL void *S4R_CHunterRole_MakeWalker(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler)
{
    void *walker = self->MakeWalker(settler);
    S4R_NO_TAIL_JUMP();
    return walker;
}

/* 0x44F940 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the vtable 0x5C79F8, the version (must be 1) and
   byte2C, which the original reads as a short and keeps the low byte of. */
game::roles::settlers::CHunterRole *game::roles::settlers::CHunterRole::ConstructForLoad(msvc6::IStream &stream)
{
    ISettlerRole::Load(stream);
    msvc6::UnwindGuard onThrow([this] { ISettlerRole::SetVtableOnly(); });
    vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005C79F8u));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    short raw = 0;
    stream >> (&raw);
    byte2C = static_cast<uint8_t>(raw);
    onThrow.Dismiss();
    return this;
}

game::roles::settlers::CHunterRole *CC_THISCALL S4R_CHunterRole_ConstructForLoad(game::roles::settlers::CHunterRole *self, void *stream)
{
    game::roles::settlers::CHunterRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CHunterRole_Dump(game::roles::settlers::CHunterRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* the economy sector test of the work step (the cells of the settler and of the target): the tile word of each cell (the
   tile array at 0x681DFC, the width at 0x6829A8) selects a record of 20 bytes at 0x9040FC; the high words of the two records
   must be equal. Returns true when they are. */
static bool SameSector(int settlerPos, int targetPos)
{
    const int width = game::map::Landscape::Get().Size();
    const uint16_t *tiles = game::map::Landscape::Get().TileIds();
    const uint16_t targetTile = tiles[(targetPos >> 16) * width + (targetPos & 0xFFFF)];
    const uint16_t settlerTile = tiles[(settlerPos >> 16) * width + (settlerPos & 0xFFFF)];
    return game::map::TileRecord::At(targetTile).EcoSectorIndex() == game::map::TileRecord::At(settlerTile).EcoSectorIndex();
}

/* 0x44FB30 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the work step. The walk check (virtual slot 31)
   guards the state switch; the other states do nothing. Unrebuilt callee by address: 0x44FE80 (void, ret 4: the harvest). */
void game::roles::settlers::CHunterRole::WorkStep(game::simulation::ObjectBase *settler)
{
    if (!CheckGoal(settler))
        return;
    switch (static_cast<int>(state)) {
    case 6: { /* 0x44FB6A: walk to the target of the word at +0x22 */
        if (HasChaseTarget(settler)) {
            const int target = static_cast<int>(TaskObjectPos());
            if (target == 0) {
                ReleaseTarget(settler);
                return;
            }
            const int settlerPos = static_cast<int>(settler->pos);
            if (!SameSector(settlerPos, target)) {
                S4R_Trace(TextOutOfSector());
                ReleaseTarget(settler);
                return;
            }
            const int distance = game::map::HexDistance((settlerPos & 0xFFFF) - (target & 0xFFFF), (settlerPos >> 16) - (target >> 16));
            if (distance < 12) {
                ReleaseStep(settler);
                return;
            }
            if (static_cast<int>(targetPos) != target) {
                SetTarget(settler, target);
                WalkSettler(settler, target, 0);
            }
        }
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;
    }
    case 13: { /* 0x44FCDF: the heading to the target and the target object's test (slot 15); a hit takes the animal */
        const int target = static_cast<int>(TaskObjectPos());
        if (target == 0) {
            ReleaseTarget(settler);
            return;
        }
        const int settlerPos = static_cast<int>(settler->pos);
        MovingOf(settler).heading = game::map::HexDirection((target & 0xFFFF) - (settlerPos & 0xFFFF), (target >> 16) - (settlerPos >> 16));
        game::simulation::ObjectBase *obj = CObjectList::Instance()[taskObjectId];
        byte2C = ((uint8_t (CC_THISCALL *)(void *))VFUNC(obj, 15))(obj);
        if (byte2C == 0) {
            ReleaseTarget(settler);
            return;
        }
        obj->CallNoOp4(1);
        obj = CObjectList::Instance()[taskObjectId];
        obj->flags = obj->flags & ~ObjectFlags::Visible;
        S4R_Trace(TextTookAnimal(), (int)settler->id, (int)taskObjectId);
        taskObjectId = 0;
        ReleaseStep(settler);
        return;
    }
    case 21: { /* 0x44FC89: the frame count of the job runs down; at the half the target's role gives the pile and it takes one */
        const int half = static_cast<uint8_t>(frames) >> 1;
        duration = static_cast<int8_t>(static_cast<uint8_t>(static_cast<uint8_t>(duration) - half));
        if (static_cast<int>(duration) < half) {
            ReleaseStep(settler);
            return;
        }
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        void *role = *reinterpret_cast<void **>(reinterpret_cast<char *>(target) + 0x58); /* the object's role (+0x58), not named */
        const int pileIndex = ((int (CC_THISCALL *)(void *, int))VFUNC(role, 14))(role, byte2C);
        game::simulation::ObjectBase *pile = CObjectList::Instance()[static_cast<unsigned>(pileIndex)];
        static_cast<game::simulation::CPile *>(pile)->AddAmount(1);
        settler->RegisterForLogicUpdate(half - 1);
        return;
    }
    case 28: { /* 0x44FD9F: the target object is hit (slot 8) and then killed or missed */
        const uint16_t objectId = taskObjectId;
        if (objectId == 0)
            return;
        game::simulation::ObjectBase *obj = CObjectList::Instance()[objectId];
        if (obj == nullptr) {
            SetTask(0);
            ReleaseTarget(settler);
            return;
        }
        obj->CallSubHealth(1);
        if (obj->HasNoFlag(game::simulation::ObjectFlags::UnderConstruction | game::simulation::ObjectFlags::Bit25)) {
            S4R_Trace(TextKilledAnimal(), (int)settler->id, (int)obj->id);
            Harvest(settler);
            return;
        }
        S4R_Trace(TextMissedAnimal(), (int)settler->id, (int)obj->id);
        SetTask(0);
        ReleaseTarget(settler);
        return;
    }
    default:
        return;
    }
}

/* 0x44FAD0 (thiscall, one argument: the settler; ret 4; returns bool): the chase check (see CHunterRole.hpp). */
bool game::roles::settlers::CHunterRole::HasChaseTarget(game::simulation::ObjectBase *settler)
{
    if (taskObjectId == 0)
        return false;
    game::simulation::ObjectBase *chased = game::simulation::CObjectList::Instance()[taskObjectId];
    if (chased == nullptr) {
        S4R_Trace(TextNoChaseTarget());
        SetTask(0);
        ReleaseTarget(settler);
        return false;
    }
    return chased->HasFlag(game::simulation::ObjectFlags::UnderConstruction | game::simulation::ObjectFlags::Bit25);
}

/* 0x44FE80 (thiscall, one argument: the settler; ret 4): the harvest, see CHunterRole.hpp. The settler's cell and the target's
   cell come from their positions (x low word, y high word) and the cell word grid TileIds; the eco sectors of their tile records
   are compared. */
void game::roles::settlers::CHunterRole::Harvest(game::simulation::ObjectBase *settler)
{
    const int target = static_cast<int>(TaskObjectPos());
    if (target == 0) {
        ReleaseTarget(settler);
        return;
    }
    const int width = static_cast<int>(game::map::Landscape::Get().Size());
    const uint16_t *tiles = game::map::Landscape::Get().TileIds();
    const uint32_t settlerPos = *reinterpret_cast<const uint32_t *>(&settler->pos);
    const int settlerX = static_cast<int>(settlerPos & 0xFFFFu);
    const int settlerY = static_cast<int>(static_cast<int32_t>(settlerPos) >> 16);
    const uint32_t targetPos = static_cast<uint32_t>(target);
    const int targetX = static_cast<int>(targetPos & 0xFFFFu);
    const int targetY = static_cast<int>(static_cast<int32_t>(targetPos) >> 16);
    const uint16_t settlerTile = tiles[settlerY * width + settlerX];
    const uint16_t targetTile = tiles[targetY * width + targetX];
    if (game::map::TileRecord::At(settlerTile).EcoSector() != game::map::TileRecord::At(targetTile).EcoSector()) {
        ReleaseTarget(settler);
        return;
    }

    SetTarget(settler, target);
    const game::RaceKind race = settler->Race();
    const int lookup = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(), race, 0xB5u);
    settler->CallSetGoal(lookup, 0xB5u);
}

CC_THISCALL void S4R_CHunterRole_Harvest(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler)
{
    self->Harvest(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x44FF50 (thiscall, one argument: the settler; ret 4): the release of the job's target (see CHunterRole.hpp). The dword at
   +0x48 is read from the object of the word at +0x20 with no name (its class is not known here); the object is read without a
   null test, as the original does. */
void game::roles::settlers::CHunterRole::ReleaseTarget(game::simulation::ObjectBase *settler)
{
    if (!CheckGoal(settler))
        return;
    SetTask(0);
    game::simulation::ObjectBase *job = game::simulation::CObjectList::Instance()[targetId];
    const int jobTargetPos = *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(job) + 0x48);
    SetTarget(settler, jobTargetPos);
    game::roles::GoalTable::Send(settler, settler->Race(), 0x4D);
}

/* 0x450000 (thiscall, one argument: the settler; ret 4). Virtual slot 10: the logic step. The cursor is set from the task
   (0x459020); the state switch (states 4 to 28, the table at 0x450260, the targets at 0x450234) runs the job; an unknown
   state writes the trace line (0x629EB0). */
void game::roles::settlers::CHunterRole::LogicStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    SetCursor(settler, mover.task->record);
    switch (static_cast<int>(state)) {
    case 4:
    case 21: { /* 0x450046: the frame and the half of the duration */
        if (!CheckGoal(settler))
            return;
        mover.action = game::EntityAction::InPlace;
        mover.frame = static_cast<uint8_t>(static_cast<uint8_t>(frames) - 1);
        const int durationTicks = static_cast<int>(duration);
        settler->RegisterForLogicUpdate((durationTicks - (durationTicks < 0 ? -1 : 0)) >> 1);
        return;
    }
    case 7: /* 0x450136: walk to the target with flags 0 */
        mover.frame = 1;
        WalkSettler(settler, static_cast<int>(targetPos), 0);
        state = 6;
        mover.action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    case 10: /* 0x450128: walk to the target with flags 0x1000 */
        mover.frame = 1;
        WalkSettler(settler, static_cast<int>(targetPos), 0x1000);
        state = 6;
        mover.action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    case 13: /* 0x450078: in place for the duration */
        if (!CheckGoal(settler))
            return;
        mover.action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(static_cast<int>(duration));
        return;
    case 14: { /* 0x450141: walk to the position at +0x48 of the target object (not named) */
        if (!CheckGoal(settler))
            return;
        mover.frame = 0;
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        const int positionAtTarget = *reinterpret_cast<int *>(reinterpret_cast<char *>(target) + 0x48);
        WalkSettler(settler, positionAtTarget, 0);
        state = 6;
        mover.action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }
    case 16: /* 0x45022F: nothing */
        return;
    case 17: /* 0x450034: no action, the logic step again after one tick */
        mover.action = game::EntityAction::None;
        settler->RegisterForLogicUpdate(1);
        return;
    case 19: { /* 0x450184: walk to the position of the object the role's slot 14 gives for the byte at +0x2C */
        if (!CheckGoal(settler))
            return;
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        void *role = *reinterpret_cast<void **>(reinterpret_cast<char *>(target) + 0x58); /* the object's role (+0x58), not named */
        const int otherObjectId = ((int (CC_THISCALL *)(void *, int))VFUNC(role, 14))(role, byte2C);
        game::simulation::ObjectBase *other = CObjectList::Instance()[static_cast<unsigned>(otherObjectId)];
        WalkSettler(settler, static_cast<int>(other->pos), 0x1000);
        state = 6;
        mover.action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }
    case 24: { /* 0x4501DB: the target is cleared and the target object's role (slot 19) gets the settler's id */
        if (!CheckGoal(settler))
            return;
        walkX = 0.0f;
        walkY = 0.0f;
        targetPos = game::map::MapPosition(0);
        mover.action = game::EntityAction::InPlace;
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        void *role = *reinterpret_cast<void **>(reinterpret_cast<char *>(target) + 0x58); /* the object's role (+0x58), not named */
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))VFUNC(role, 19))(role, target, (int)settler->id);
        return;
    }
    case 28: { /* 0x45009D: the heading to the target, the duration, then the global's slot 6 with the two positions */
        mover.action = game::EntityAction::InPlace;
        const int target = static_cast<int>(TaskObjectPos());
        if (target == 0) {
            ReleaseTarget(settler);
            return;
        }
        const int settlerPos = static_cast<int>(settler->pos);
        mover.heading = game::map::HexDirection((target & 0xFFFF) - (settlerPos & 0xFFFF), (target >> 16) - (settlerPos >> 16));
        settler->RegisterForLogicUpdate(static_cast<int>(duration));
        void *logic = static_cast<void *>(game::simulation::CLogic::Current());
        void *logicSubobject = *reinterpret_cast<void **>(reinterpret_cast<char *>(logic) + 0x24);
        ((void (CC_THISCALL *)(void *, int, int, int, int, int, int))VFUNC(logicSubobject, 6))(
            logicSubobject, 0, settlerPos, static_cast<int>(TaskObjectPos()), static_cast<int>(duration) - 3, 0, 0);
        return;
    }
    default: /* the other states, and the states outside the table (0x450222) */
        S4R_Trace(TextTakejobUnknownTask());
        return;
    }
}

CC_THISCALL void S4R_CHunterRole_WorkStep(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler)
{
    self->WorkStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CHunterRole_LogicStep(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CHunterRole_HasChaseTarget(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler)
{
    const bool result = self->HasChaseTarget(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CHunterRole_ReleaseTarget(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseTarget(settler);
    S4R_NO_TAIL_JUMP();
}
