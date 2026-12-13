/**
 * @file CPriestRole.cpp
 * @brief CPriestRole (RTTI, vtable 0x5C7E0C, role id 9 = PRIEST), derived from ISelectableSettlerRole (the base was ISettlerRole in the header; the layout is the same, 0x30 bytes)
 * @details
 *   `src/game/roles/settlers/CPriestRole.cpp` (with `CPriestRole.hpp`)
 *   Load (0x451EC0, stream constructor: ISelectableSettlerRole::Load first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the list sentinel at +0x34, the count +0x38 = 0, the target +0x3C = -1, the vtable, the version (1, or 2 with the target int; else the settler exception), the count, the entries via `ReadEntityObject` and `PushBackEntity` (+0x38 counts them); hooked). Not rebuilt: the EH cleanup frame of 0x451EC0 (0x5B3634). The other functions are rebuilt earlier (see the file header). Checked: build clean, checkrets 2159 hooks, 0 mismatches. No game run for this change; the loader is not run in any test.
 */

/* CPriestRole.cpp - CPriestRole (CPriestRole.hpp): 0x452490 (QueueStep, slot 9), 0x4521E0 (LogicStep, slot 10),
   0x452510 (HandleEvent, slot 14), 0x4520D0 (Assign, slot 11), 0x451EA0 (ScalarDelete, slot 2), 0x451E80 (RoleId, slot 18),
   0x451E90 (Slot0Value, slot 0), 0x4520C0 (WalkRegister, slot 3), 0x452840 (Slot27Value, slot 27) */
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/SettlerHelpers.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"
#include "game/ObjectIds.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/ai/CAIMain.hpp"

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
#define SETTLER_FLAG_0x8000    0x8000
#define SETTLER_FLAG_GOAL      0x2000
#define SETTLER_FLAG_WALK      0x100
#define SETTLER_FLAG_BIT200    0x200
#define SETTLER_FLAG_0x3000000 0x3000000
#define SETTLER_FLAG_UNHANDLED 0x80000000

/* original functions still called (their calling convention and stack cleanup as in the disassembly) */
#define ORIG_451D90      ((void (CC_THISCALL *)(void *))0x00451D90)                                   /* ret 0: the base destructor */
#define ORIG_452E80      ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, game::roles::RoleEvent *))0x00452E80) /* ret 8 */
#define ORIG_4B6D30(kind, index) ((int (*)(int, int))0x004B6D30)(kind, index)                           /* cdecl: threshold of (kind, index) */
#define ORIG_4B6E50(kind, index, x, y, flag, id) ((int (*)(int, int, int, int, int, int))0x004B6E50)(kind, index, x, y, flag, id) /* cdecl, 6 arguments */
#define ORIG_51BCA0(dx, dy) ((int (CC_FASTCALL *)(int, int))0x0051BCA0)(dx, dy)                         /* ret 0: fastcall (ecx = dx, edx = dy); the distance */
#define ORIG_51BAC0(dx, dy) ((uint8_t (*)(int, int))0x0051BAC0)(dx, dy)                                 /* cdecl: the direction of (dx, dy) */
#define ORIG_455660(id, x, y) ((void (CC_THISCALL *)(void *, int, int, int))0x00455660)(ROLE_STAT_OBJECT, id, x, y) /* ret 0xC */
#define ORIG_4AF230(id)  ((void (CC_THISCALL *)(void *, int))0x004AF230)(ROLE_TAIL_OBJECT, id)           /* ret 4 */
#define ORIG_526010(s)   S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(s))     /* cdecl, one argument */

#define ROLE_RNG         GAME_VAR(uint8_t *, 0x00A326C0)     /* the random generator object: seed at +0x2C, count at +0x30 */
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

/* the seed step of the random generator: the new seed (seed * 0x6C078965 + 1) and the count +1; returns the new seed */
unsigned NextSeed()
{
    uint8_t *rng = ROLE_RNG;
    uint32_t seed = *reinterpret_cast<uint32_t *>(rng + 0x2C);
    uint32_t count = *reinterpret_cast<uint32_t *>(rng + 0x30);
    seed = seed * 0x6C078965u + 1;
    *reinterpret_cast<uint32_t *>(rng + 0x2C) = seed;
    *reinterpret_cast<uint32_t *>(rng + 0x30) = count + 1;
    return seed;
}

}

/* 0x451EA0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor */
CPriestRole *CPriestRole::ScalarDelete(unsigned flags)
{
    ORIG_451D90(this);
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x451EC0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load), see the header.
   The byte +0x30 is copied from the stale stream slot (BUGS.md row 140). The EH cleanup frame of the original (0x5B3634) is
   not rebuilt: it frees a partly read list when a read throws. */
CPriestRole &CPriestRole::Load(msvc6::IStream &stream)
{
    ISelectableSettlerRole::Load(stream);
    kind30 = (uint8_t)(uintptr_t)&stream; /* bug of the original kept (BUGS.md row 140) */

    list34 = InitListSentinel(game_new(0x20));
    count38 = 0;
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
        void *entity = game::roles::ReadEntityObject(stream);
        game::roles::PushBackEntity(list34, entity);
        ++count38;
    }
    return *this;
}

/* 0x452490 (thiscall, one argument: the settler; ret 4). The settler's list head is at +0x58 (its second dword is the
   end node), the cursor at +0x5C. A cursor at the end restarts at the first node (0 without a list), clears the target,
   and runs the logic step; otherwise the cursor moves on, and the logic step runs unless it is at the end now. */
void CPriestRole::QueueStep(game::simulation::ObjectBase *settler)
{
    void *head = At<void *>(settler, 0x58);
    const uint32_t *headNodes = reinterpret_cast<const uint32_t *>(head);
    uint32_t endNode = head ? headNodes[1] : 0;
    uint32_t cur = At<uint32_t>(settler, 0x5C);

    if (cur != endNode) {
        uint32_t next = *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(cur));
        At<uint32_t>(settler, 0x5C) = next;
        if (next != endNode) {
            LogicStep(settler);
            return;
        }
    }

    /* the end of the queue: the cursor goes to the first node of the list (0 without a list) and the target is cleared */
    if (head != nullptr)
        At<uint32_t>(settler, 0x5C) = *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(endNode));
    else
        At<uint32_t>(settler, 0x5C) = 0;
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
    ORIG_526010(arg);
}

/* 0x4521E0 (thiscall, one argument: the settler; ret 4) */
void CPriestRole::LogicStep(game::simulation::ObjectBase *settler)
{
    if (WalkCheck(settler))
        return;
    game::roles::ISettlerRole::SetCursor(settler, reinterpret_cast<const uint8_t *>(At<int>(settler, 0x5C) + 8));

    switch (state) {
    case PRIEST_STATE_START: {
        /* 0x4522F5: walk to the stored target when it is set, then the base step */
        At<uint8_t>(settler, 0x24) = 1;
        if (short0E > 0 || short10 > 0)
            game::roles::ISettlerRole::SetTargetPos(settler, short0E, short10);
        game::roles::ISettlerRole::WalkSettler(settler, pos, 0);
        state = 6;
        At<uint8_t>(settler, 0x46) = 5;
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_WALK: {
        /* 0x45233F: the walk on: the position moves by the (x, y) offset of the role; then the distance check */
        At<uint8_t>(settler, 0x24) = 1;
        unsigned x = (unsigned)pos & 0xFFFF;
        int y = pos >> 16;
        int newPos = (int)(x + ((unsigned)((y + short10) << 16) + (unsigned)(int)short0E));
        pos = newPos;
        game::roles::ISettlerRole::WalkSettler(settler, newPos, 0);
        state = 6;
        At<uint8_t>(settler, 0x46) = 5;

        if (target3C != -1) {
            int threshold = ORIG_4B6D30(settler->byte20 & 0xF, target3C);
            int dx = (int)((unsigned)pos & 0xFFFF) - (int)((unsigned)settler->pos & 0xFFFF);
            int dy = (pos >> 16) - (settler->pos >> 16);
            if (ORIG_51BCA0(dx, dy) <= threshold) {
                ReleaseStep(settler);
                return;
            }
        }

        if (At<uint32_t>(settler, 0x38) != 0) {
            int32_t count = (int32_t)(At<uint32_t>(settler, 0x3C) - At<uint32_t>(settler, 0x38));
            if (count / 12 != 0) {
                byte5 = (int8_t)0x88;
                settler->SetTaskByManager(1);
                return;
            }
        }
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_HALT: {
        /* 0x452408: back to the stored previous position, the target is cleared, the base step */
        At<uint8_t>(settler, 0x24) = 1;
        game::roles::ISettlerRole::WalkSettler(settler, prevPos, 0);
        state = 6;
        At<uint8_t>(settler, 0x46) = 5;
        target3C = -1;
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_CHECK: {
        /* 0x45225A: the distance check of the role's position against the table of the target; */
        bool ok = false;
        if (target3C >= 0 && target3C < 8) {
            int kind = settler->byte20 >> 4;
            ok = ORIG_4B6E50(kind, target3C, (int)((unsigned)pos & 0xFFFF), pos >> 16, 0x10000000,
                             (int)settler->id) > 0;
        }
        target3C = -1;
        if (ok) {
            At<uint8_t>(settler, 0x46) = 0xA;
            settler->SetTaskByManager((int)(uint8_t)byte7);
            int dx = (int)((unsigned)pos & 0xFFFF) - (int)((unsigned)settler->pos & 0xFFFF);
            int dy = (pos >> 16) - (settler->pos >> 16);
            At<uint8_t>(settler, 0x44) = ORIG_51BAC0(dx, dy);
        } else {
            game::roles::GoalTable::SendOwnGoal(settler);
        }
        return;
    }

    case PRIEST_STATE_RANDOM: {
        /* 0x452225: a random step of 1 to 16 (the RNG seed), the settler's byte 0x46 cleared */
        At<uint8_t>(settler, 0x46) = 0;
        unsigned seed = NextSeed();
        settler->SetTaskByManager((int)(((seed >> 16) & 0xF) + 1));
        return;
    }

    case PRIEST_STATE_OBJECT: {
        /* 0x452436: the object of the role (word at +0x20) is told the settler's id (slot 32); the target is cleared */
        game::simulation::ObjectBase *target = g_objects[word20];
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
    word12 = (uint16_t)ev->subType;
    ev->flags |= 0x32000;
    ORIG_526010(ev);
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
        GoalTable::Send(settler, settler->byte20 & 0xF, 0xC3);
        return;
    }

    case PRIEST_EVENT_SEND: {
        /* 0x45278D */
        settler->field14 = (settler->field14 & ~SETTLER_FLAG_0x8000) | SETTLER_FLAG_GOAL;
        int kind = settler->byte20 & 0xF;
        GoalTable::Send(settler, kind, settler->word0C);
        state = 0x1B;
        NotifyGui(0x15, settler->byte20 >> 4, settler->id, (int)ev->objectId);
        target3C = -1;
        return;
    }

    case PRIEST_EVENT_CALL: {
        /* 0x452538: only the call with sub-type 13 is a goal; the others clear the target */
        if (ev->subType != PRIEST_EVENT_CALL_SUB) {
            target3C = -1;
            return;
        }
        if (ORIG_452E80(this, settler, ev))
            return;
        int x = (int)(ev->entity & 0xFFFF);
        int y = (int)ev->entity >> 16;
        game::roles::ISettlerRole::SetTargetPos(settler, x, y);
        GoalTable::Send(settler, settler->byte20 & 0xF, 0xFC);
        target3C = -1;
        return;
    }

    case PRIEST_EVENT_OBJECT: {
        /* 0x4525CC: the goal of an object; when the object refuses, the settler gets the goal of its word 0C */
        int kind = settler->byte20 & 0xF;
        uint8_t *entry = GoalTable::Entry(kind, settler->word0C);
        game::simulation::ObjectBase *target = g_objects[ev->objectId];
        int result = ((int (CC_THISCALL *)(void *, int, int))VFUNC(target, OBJECT_VT_CHECK))(target, 1, (int)settler->id);
        bool ok = result != 0 && (target->field14 & SETTLER_FLAG_0x3000000) != 0;
        if (!ok) {
            settler->field14 |= SETTLER_FLAG_GOAL;
            GoalTable::Send(settler, kind, settler->word0C);
            target3C = -1;
            return;
        }
        SetTarget(settler, result);
        GoalTable::Send(settler, kind, GoalTable::Word(entry, 0));
        if ((int)(settler->byte20 >> 4) == ROLE_PLAYER)
            ORIG_4AF230((int)settler->id);
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_GOAL))(target, (int)settler->id);
        settler->field14 &= ~(SETTLER_FLAG_BIT200 | SETTLER_FLAG_GOAL);
        NotifyManagerSlot7((int)settler->id);
        NotifyGui(0x12, settler->byte20 >> 4, (int)settler->id, (int)word20);
        target3C = -1;
        return;
    }

    case PRIEST_EVENT_WALK: {
        /* 0x452717: the walk to the position (x, y in the event's object id) */
        ORIG_455660((int)settler->id, (int)(ev->objectId & 0xFFFF), (int)(ev->objectId >> 16));
        ORIG_526010(settler);
        settler->field14 = (settler->field14 & ~SETTLER_FLAG_0x8000) | (SETTLER_FLAG_WALK | 0x2000);
        state = 0x1B;
        NotifyGui(0x15, settler->byte20 >> 4, (int)settler->id, (int)word20);
        word20 = 0;
        target3C = -1;
        return;
    }

    default:
        /* other events: the settler gets the flag 0x80000000 (the event is passed on) */
        settler->field14 |= (int)SETTLER_FLAG_UNHANDLED;
        return;
    }
}

}
}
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
