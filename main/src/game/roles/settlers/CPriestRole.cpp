/**
 * @file CPriestRole.cpp
 * @brief CPriestRole (RTTI, vtable 0x5C7E0C, role id 9 = PRIEST), derived from ISelectableSettlerRole (the base was ISettlerRole in the header; the layout is the same, 0x30 bytes)
 * @details
 *   `src/game/roles/settlers/CPriestRole.cpp` (with `CPriestRole.hpp`)
 *   Load (0x451EC0, stream constructor: ISelectableSettlerRole::Load first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the list sentinel at +0x34, the count +0x38 = 0, the target +0x3C = -1, the vtable, the version (1, or 2 with the target int; else the settler exception), the count, the entries via `ReadEntityObject` and `EntityTaskList::PushBack`; hooked). Not rebuilt: the EH cleanup frame of 0x451EC0 (0x5B3634). The other functions are rebuilt earlier (see the file header). Checked: build clean, checkrets 2159 hooks, 0 mismatches. No game run for this change; the loader is not run in any test.
 */

/* CPriestRole.cpp - CPriestRole (CPriestRole.hpp): 0x452490 (QueueStep, slot 9), 0x4521E0 (LogicStep, slot 10), 0x452030 (Dump, slot 1),
   0x452510 (HandleEvent, slot 14), 0x4520D0 (Assign, slot 11), 0x451EA0 (ScalarDelete, slot 2), 0x451E80 (RoleId, slot 18),
   0x451E90 (Slot0Value, slot 0), 0x4520C0 (WalkRegister, slot 3), 0x452840 (Slot27Value, slot 27) */
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/SettlerHelpers.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/CEventHelper.hpp"
#include "CInputProcessor.hpp"
#include "game/map/HexDistance.hpp"
#include "game/CGameType.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "msvc6_stream.h"
#include "msvc6.h"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* event types of the priest (the event's +0x04) */
#define PRIEST_EVENT_GOAL_CHECK  3     /* goal of an object: the settler goes to the event's flags, goal 0xC3 */
#define PRIEST_EVENT_SEND        4     /* goal of the settler's own word 0C, the role's state 0x1B */
#define PRIEST_EVENT_CALL        17    /* the call (sub-type 13): the place at the event's entity, goal 0xFC */
#define PRIEST_EVENT_OBJECT      24    /* goal of an object (object id at +0x0C) */
#define PRIEST_EVENT_WALK        25    /* walk to the event's position (x, y at +0x0C), state 0x1B */
#define PRIEST_EVENT_CALL_SUB    13    /* the sub-type of the call event (17) */

/* states of the priest's logic step (the role's byte +4); the numbers are the case labels of the original */
#define PRIEST_STATE_START     7       /* walk to the stored position, then the base step */
#define PRIEST_STATE_WALK      0x0A    /* walk on, the target by the object's distance check */
#define PRIEST_STATE_HALT      0x0E    /* walk to the stored previous position */
#define PRIEST_STATE_CHECK     0x10    /* the target check of the position (the table of the settler kind) */
#define PRIEST_STATE_RANDOM    0x11    /* random walk step (the RNG at 0xA326C0) */
#define PRIEST_STATE_OBJECT    0x18    /* the object of the role (word at +0x20) */

/* the settler flags (ObjectBase::field14) used here */

/* original functions still called (their calling convention and stack cleanup as in the disassembly) */
/* the global int of CPriestRole::Threshold (its name is not known) */
#define g_thresholdValue GAME_VAR(int32_t, 0x00795068)
#define ORIG_4B6E50(kind, index, x, y, flag, id) ((int (*)(int, int, int, int, int, int))0x004B6E50)(kind, index, x, y, flag, id) /* cdecl, 6 arguments */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the byte or word at an offset of a settler (the offsets past ObjectBase's size, ObjectBase is 0x24 bytes) */
template <typename T>
T &At(void *p, int offset)
{
    return *reinterpret_cast<T *>(static_cast<char *>(p) + offset);
}

/* the manager's slot 7 with the settler id (0x62C8DC) */
void NotifyManagerSlot7(int id)
{
    void *mgr = ROLE_MANAGER_OBJ;
    ((void (CC_THISCALL *)(void *, int))VFUNC(mgr, GUI_VT_OBJECT))(mgr, id);
}

/* one step of the random generator of CGameType::Current(); returns the whole new seed */
unsigned NextSeed()
{
    return game::CGameType::Current()->random.Step();
}

}

/* 0x451EA0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor */
CPriestRole *CPriestRole::ScalarDelete(unsigned flags)
{
    DestroyBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x451D90 (thiscall, no arguments; ret 0): the destructor body, see the header. The EH frame of the original is not reproduced: it
   only cleans up while unwinding, and nothing here throws on the normal path. The list is the queue at +0x30 (sentinel at +0x34,
   size at +0x38); its nodes are freed without running their task destructors, as the original does. */
void CPriestRole::DestroyBody()
{
    *reinterpret_cast<const void **>(this) = reinterpret_cast<const void *>(0x005C7E0Cu);   /* the vtable of CPriestRole */

    game::simulation::ObjectBase *settler = game::simulation::CObjectList::Instance()[settlerId];
    if (!settler->HasFlag(game::simulation::ObjectFlags::Held))
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler));

    if (targetId != 0) {
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
        if (target != nullptr
            && (target->kind == game::simulation::ObjectKind::Vehicle || target->kind == game::simulation::ObjectKind::VehicleAlt)) {
            /* the target's virtual slot 31 (0x7C) with the settler's id, thiscall; the callee cleans its argument */
            ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(target, 31))(target, settler->id);
        }
    }

    /* the queue: each node is unlinked and freed (operator delete 0x5AFEF6), the size drops by one; then the sentinel is freed */
    game::tasks::EntityTaskNode *const sentinel = queue.sentinel;
    game::tasks::EntityTaskNode *node = sentinel->next;
    while (node != sentinel) {
        game::tasks::EntityTaskNode *cur = node;
        node = node->next;
        cur->prev->next = cur->next;
        cur->next->prev = cur->prev;
        CALL_OPERATOR_DELETE(cur);
        queue.size -= 1;
    }
    CALL_OPERATOR_DELETE(sentinel);
    queue.sentinel = nullptr;
    queue.size = 0;

    /* the base destructor body of ISelectableSettlerRole (0x452CB0), which stores the base vtable */
    ResetBaseVtable();
}

/* 0x4B6D30 (cdecl, two arguments: the race kind and the index; ret 0): see the header. The result is eax, which Slot7 and LogicStep
   read. */
int32_t CPriestRole::Threshold(uint32_t kind, int32_t index)
{
    if ((kind == 2 && index == 4) || (kind == 4 && index == 7))
        return 0x800;
    const int32_t value = g_thresholdValue;
    if (value < 5)
        return 5;
    if (value > 50)
        return 50;
    return value;
}


/* 0x451EC0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load), see the header.
   The byte +0x30 is copied from the stale stream slot (BUGS.md row 140). The EH cleanup frame of the original (0x5B3634) is
   not rebuilt: it frees a partly read list when a read throws. */
CPriestRole &CPriestRole::Load(msvc6::IStream &stream)
{
    ISelectableSettlerRole::Load(stream);
    queue.allocator = (uint8_t)(uintptr_t)&stream; /* bug of the original kept (BUGS.md row 140) */

    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    queue.size = 0;
    target3C = -1;
    *reinterpret_cast<void **>(this) = (void *)0x005C7E0C;

    unsigned version = 0;
    stream >> &version;
    if (version == 2)
        stream >> &target3C;
    else if (version != 1)
        game::roles::ThrowSettlerLoadError();

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        queue.PushBack(entity);
    }
    return *this;
}

/* 0x452490 (thiscall, one argument: the settler; ret 4). The settler's list head is at +0x58 (its second dword is the
   end node), the cursor at +0x5C. A cursor at the end restarts at the first node (0 without a list), clears the target,
   and runs the logic step; otherwise the cursor moves on, and the logic step runs unless it is at the end now. */
void CPriestRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    game::tasks::EntityTaskList *head = mover.taskList;
    game::tasks::EntityTaskNode *endNode = head ? head->sentinel : nullptr;
    game::tasks::EntityTaskNode *cur = mover.task;

    if (cur != endNode) {
        game::tasks::EntityTaskNode *next = cur->next;
        mover.task = next;
        if (next != endNode) {
            LogicStep(settler);
            return;
        }
    }

    /* the end of the queue: the cursor goes to the first node of the list (0 without a list) and the target is cleared */
    if (head != nullptr)
        mover.task = endNode->next;
    else
        mover.task = nullptr;
    target3C = -1;
    LogicStep(settler);
}

/* 0x451E80 (slot 18, thiscall, no arguments; ret 0): the role id, see the header */

/* 0x451E90 (slot 0, thiscall, no arguments; ret 0) */
uint32_t CPriestRole::Slot0Value() const
{
    return GAME_VAR(uint32_t, 0x00629FE4);
}

/* 0x4520C0 (slot 3, thiscall, one argument; ret 4) */
void CPriestRole::WalkRegister(void *arg)
{
    reinterpret_cast<game::movement::CWalking *>(arg)->Reregister();
}

/* 0x4521E0 (thiscall, one argument: the settler; ret 4) */
void CPriestRole::LogicStep(game::simulation::ObjectBase *settler)
{
    if (WalkCheck(settler))
        return;
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    switch (state) {
    case PRIEST_STATE_START: {
        /* 0x4522F5: walk to the stored target when it is set, then the base step */
        MovingOf(settler).frame = 1;
        if (stepX > 0 || stepY > 0)
            game::roles::ISettlerRole::SetTargetPos(settler, stepX, stepY);
        game::roles::ISettlerRole::WalkSettler(settler, targetPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_WALK: {
        /* 0x45233F: the walk on: the position moves by the (x, y) offset of the role; then the distance check */
        MovingOf(settler).frame = 1;
        const game::map::MapPosition at(targetPos);
        int newPos = game::map::MapPosition::Pack(at.X() + stepX, at.Y() + stepY);
        targetPos = newPos;
        game::roles::ISettlerRole::WalkSettler(settler, newPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;

        if (target3C != -1) {
            int threshold = Threshold(static_cast<unsigned>(settler->Race()), target3C);
            game::map::MapPosition here(targetPos);
            int dx = here.X() - settler->pos.X();
            int dy = here.Y() - settler->pos.Y();
            if (S4R_HexDistance(dx, dy) <= threshold) {
                ReleaseStep(settler);
                return;
            }
        }

        /* the original divides the byte span of the event vector by 12, not 24: the same truth for whole records */
        if (MovingOf(settler).events.Size() != 0) {
            goalFlags = (int8_t)0x88;
            settler->RegisterForLogicUpdate(1);
            return;
        }
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_HALT: {
        /* 0x452408: back to the stored previous position, the target is cleared, the base step */
        MovingOf(settler).frame = 1;
        game::roles::ISettlerRole::WalkSettler(settler, prevPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        target3C = -1;
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_CHECK: {
        /* 0x45225A: the distance check of the role's position against the table of the target; */
        bool ok = false;
        if (target3C >= 0 && target3C < 8) {
            int kind = settler->Player();
            ok = ORIG_4B6E50(kind, target3C, targetPos.X(), targetPos.Y(), 0x10000000,
                             (int)settler->id) > 0;
        }
        target3C = -1;
        if (ok) {
            MovingOf(settler).action = game::EntityAction::InPlace;
            settler->RegisterForLogicUpdate((int)(uint8_t)frames);
            game::map::MapPosition here(targetPos);
            int dx = here.X() - settler->pos.X();
            int dy = here.Y() - settler->pos.Y();
            MovingOf(settler).heading = static_cast<game::map::Heading>(S4R_HexSector(dx, dy));
        } else {
            game::roles::GoalTable::SendOwnGoal(settler);
        }
        return;
    }

    case PRIEST_STATE_RANDOM: {
        /* 0x452225: a random step of 1 to 16 (the RNG seed), the settler's byte 0x46 cleared */
        MovingOf(settler).action = game::EntityAction::None;
        unsigned seed = NextSeed();
        settler->RegisterForLogicUpdate((int)(((seed >> 16) & 0xF) + 1));
        return;
    }

    case PRIEST_STATE_OBJECT: {
        /* 0x452436: the object of the role (word at +0x20) is told the settler's id (slot 32); the target is cleared */
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_STATE))(target, (int)settler->id);
        target3C = -1;
        return;
    }

    default:
        return;
    }
}

/* 0x4520D0 (thiscall, one argument: the event; ret 4) */
void CPriestRole::Assign(game::roles::RoleEvent *ev)
{
    settlerId = (uint16_t)ev->subType;
    ev->flags |= 0x32000;
    reinterpret_cast<game::movement::CWalking *>(ev)->Reregister();
    target3C = -1;
}

/* 0x452510 (thiscall, two arguments: the settler, the event; ret 8) */
void CPriestRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    switch (ev->type) {
    case PRIEST_EVENT_GOAL_CHECK: {
        /* 0x452589 */
        target3C = (int)ev->subType;
        SetTarget(settler, (int)ev->flags);
        GoalTable::Send(settler, settler->Race(), 0xC3);
        return;
    }

    case PRIEST_EVENT_SEND: {
        /* 0x45278D */
        settler->RemoveFlag(ObjectFlags::Held);
        settler->AddFlag(ObjectFlags::SettlerGoal);
        const game::RaceKind kind = settler->Race();
        GoalTable::Send(settler, kind, settler->type);
        state = 0x1B;
        NotifyGui(0x15, settler->Player(), settler->id, (int)ev->objectId);
        target3C = -1;
        return;
    }

    case PRIEST_EVENT_CALL: {
        /* 0x452538: only the call with sub-type 13 is a goal; the others clear the target */
        if (ev->subType != PRIEST_EVENT_CALL_SUB) {
            target3C = -1;
            return;
        }
        if (game::roles::CEventHelper::Take(reinterpret_cast<game::roles::ISettlerRole *>(this), settler, ev))
            return;
        int x = (int)(ev->entity & 0xFFFF);
        int y = (int)ev->entity >> 16;
        game::roles::ISettlerRole::SetTargetPos(settler, x, y);
        GoalTable::Send(settler, settler->Race(), 0xFC);
        target3C = -1;
        return;
    }

    case PRIEST_EVENT_OBJECT: {
        /* 0x4525CC: the goal of an object; when the object refuses, the settler gets the goal of its word 0C */
        const game::RaceKind kind = settler->Race();
        uint8_t *entry = GoalTable::Entry(kind, settler->type);
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        int result = ((int (CC_THISCALL *)(void *, int, int))VFUNC(target, OBJECT_VT_CHECK))(target, 1, (int)settler->id);
        bool ok = result != 0 && target->HasFlag(ObjectFlags::Bit24 | ObjectFlags::Bit25);
        if (!ok) {
            settler->AddFlag(ObjectFlags::SettlerGoal);
            GoalTable::Send(settler, kind, settler->type);
            target3C = -1;
            return;
        }
        SetTarget(settler, result);
        GoalTable::Send(settler, kind, GoalTable::Word(entry, 0));
        if ((int)(settler->Player()) == game::CPlayerManager::LocalPlayer())
            game::CInputProcessor::Instance().RemoveId((int)settler->id);
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_GOAL))(target, (int)settler->id);
        settler->RemoveFlag(ObjectFlags::Selected | ObjectFlags::Selectable);
        NotifyManagerSlot7((int)settler->id);
        NotifyGui(0x12, settler->Player(), (int)settler->id, (int)targetId);
        target3C = -1;
        return;
    }

    case PRIEST_EVENT_WALK: {
        /* 0x452717: the walk to the position (x, y in the event's object id) */
        game::simulation::CSettlers::Instance().Report((int)settler->id, (int)(ev->objectId & 0xFFFF), (int)(ev->objectId >> 16));
        settler->Reregister();
        settler->RemoveFlag(ObjectFlags::Held);
        settler->AddFlag(ObjectFlags::Visible | ObjectFlags::Selectable);
        state = 0x1B;
        NotifyGui(0x15, settler->Player(), (int)settler->id, (int)targetId);
        targetId = 0;
        target3C = -1;
        return;
    }

    default:
        /* other events: the settler gets the flag 0x80000000 (the event is passed on) */
        settler->AddFlag(ObjectFlags::EventPending);
        return;
    }
}

/* 0x452030 (slot 1, thiscall, one argument: the stream; ret 4). Steps, as the original: 1. the base dump 0x452D30
   (ISelectableSettlerRole::Dump, called directly); 2. ' ', 2 (unsigned), ' '; 3. ' ', the target (int), ' '; 4. ' ', the
   queue's count (unsigned), ' '; 5. each entry of the queue (the sentinel at +0x34, circular) gets its own virtual slot 1
   (CEntityTask::Write, the vtable of the 0x18-byte task at node +0x08) with the stream, in list order. */
void CPriestRole::Dump(msvc6::OStream &stream)
{
    ISelectableSettlerRole::Dump(stream);
    stream << ' ' << 2u << ' ';
    stream << ' ' << target3C << ' ';
    stream << ' ' << queue.size << ' ';
    game::tasks::EntityTaskNode *sentinel = queue.sentinel;
    for (game::tasks::EntityTaskNode *node = sentinel->next; node != sentinel; node = node->next) {
        game::tasks::CEntityTask *task = &node->record;
        ((void (CC_THISCALL *)(void *, void *))VFUNC(task, 1))(task, &stream);
    }
}

}
}
}

/* 0x451D90: thunk to CPriestRole::DestroyBody (thiscall, ret 0) */
CC_THISCALL void S4R_CPriestRole_DestroyBody(game::roles::settlers::CPriestRole *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x4B6D30: thunk to CPriestRole::Threshold (cdecl, ret 0; returns the eax of the original) */
CC_CDECL int32_t S4R_CPriestRole_Threshold(uint32_t kind, int32_t index)
{
    const int32_t result = game::roles::settlers::CPriestRole::Threshold(kind, index);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CPriestRole_QueueStep(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL void S4R_CPriestRole_LogicStep(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
}

CC_THISCALL void S4R_CPriestRole_Assign(game::roles::settlers::CPriestRole *self, game::roles::RoleEvent *ev)
{
    self->Assign(ev);
}

CC_THISCALL void S4R_CPriestRole_HandleEvent(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}

CC_THISCALL int S4R_CPriestRole_RoleId(game::roles::settlers::CPriestRole *self)
{
    return self->RoleId();
}

CC_THISCALL void S4R_CPriestRole_Dump(game::roles::settlers::CPriestRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
}

CC_THISCALL game::roles::settlers::CPriestRole *S4R_CPriestRole_ScalarDelete(game::roles::settlers::CPriestRole *self, unsigned flags)
{
    return self->ScalarDelete(flags);
}

CC_THISCALL uint32_t S4R_CPriestRole_Slot0Value(game::roles::settlers::CPriestRole *self)
{
    return self->Slot0Value();
}

CC_THISCALL void S4R_CPriestRole_WalkRegister(game::roles::settlers::CPriestRole *self, void *arg)
{
    self->WalkRegister(arg);
}

CC_THISCALL int S4R_CPriestRole_Slot27Value(game::roles::settlers::CPriestRole *self, int unused)
{
    return self->Slot27Value();
}

void *CC_THISCALL S4R_CPriestRole_Load(game::roles::settlers::CPriestRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* walker type of the priest (the first argument of 0x5257F0) */
#define PRIEST_WALKER_TYPE 0

/* 0x452100 (thiscall, one argument: the settler; ret 4; virtual slot 5): creates the settler's walker (0x5257F0 with type 0
   and the settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with (-1, 0) and
   returns the walker. The this pointer is not read. */
void *game::roles::settlers::CPriestRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->Player();
    void *walker = S4R_CWalking_Create(PRIEST_WALKER_TYPE, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

void *CC_THISCALL S4R_CPriestRole_MakeWalker(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler)
{
    void *walker = self->MakeWalker(settler);
    S4R_NO_TAIL_JUMP();
    return walker;
}

/* 0x452130 (slot 7, thiscall, one argument: the settler; ret 4). The original, by the role's state byte (+4):
   state 6: the settler's step remaining (+0x45, a byte of the MovingEntity) is set to 0; the base step (slot 4, BaseStep)
            runs with the settler; then, when the target (+0x3C) is not -1, the threshold 0x4B6D30(kind, target) is compared
            with the distance from the target position (+0x18) to the settler's position (+0x18 of the settler):
            when the distance is greater (jg), the queue step (slot 9, QueueStep) runs with the settler.
   state 0x10: the goal table entry GoalTable::Lookup(the table at 0xA32A24, kind = settler's byte +0x20 & 0xF, the settler's
            type word +0x0C) is pushed with the word again; the settler's slot 28 (+0x70) runs with (the value, the word).
            The original pushes the word twice: the second copy is the callee's second argument (its ret 8 takes both).
   Other states: nothing. */
void game::roles::settlers::CPriestRole::Slot7(game::simulation::ObjectBase *settler)
{
    if (state == 6) {
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        if (target3C != -1) {
            int threshold = Threshold(static_cast<unsigned>(settler->Race()), target3C);
            game::map::MapPosition here(targetPos);
            int dx = here.X() - settler->pos.X();
            int dy = here.Y() - settler->pos.Y();
            if (S4R_HexDistance(dx, dy) <= threshold)      /* 0x4521C2: jg skips the call */
                ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(this, 9))(this, settler);
        }
    } else if (state == 0x10) {
        int value = game::roles::GoalTable::Lookup(static_cast<game::roles::GoalTable *>(ROLE_GOAL_OBJECT),
                                                   settler->Race(), settler->type);
        ((void (CC_THISCALL *)(void *, int, unsigned))VFUNC(settler, 28))(settler, value, settler->type);
    }
}

CC_THISCALL void S4R_CPriestRole_Slot7(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler)
{
    self->Slot7(settler);
    S4R_NO_TAIL_JUMP();
}
