/**
 * @file CHouseWorkerRole.cpp
 * @brief CHouseWorkerRole (RTTI)
 * @details
 *   `src/game/roles/CHouseWorkerRole.cpp` (class CHouseWorkerRole, vtable 0x5C7890)
 *   the shared house worker role (stone cutter, woodworker, sawmill worker and others, per the game; the planter is a candidate, unconfirmed): all vtable functions except slot 1 (0x44EEF0, the debug dump through the stream library), which stays original by decision. Rebuilt: LogicUpdate (0x44F3D0, slot 10: the states 0, 1, 3, 4, 5, 0xA, 0x11, 0x18, with the walk), HandleEvent (0x44F720, slot 14: events 1, 3, 4, 9), PopAndUpdate (0x44F6F0, slot 9), TickStep (0x44F070, slot 7), WalkAdvance (0x44F300, slot 8), UnregisterWalk (0x44F010), ClearWalk (0x44F020), MakeWalker (0x44F040), Kind (0x44EEB0), scalar destructor (0x44EED0). Boundary (original): 0x459020, 0x479FD0, 0x526010, 0x5257F0, 0x41A560, 0x469AC0, the base release and steps, the debug dump. Checked: 899 hooks, 0 mismatches; hunt map 60 s with the house worker hooks on and off: 363 of 363 trace lines identical, no crash. Logic states 0, 1, 3, 4, 5, 0xA, 0x11, 0x18 ran; state 2 did not run on this map (unverified).
 */

/* CHouseWorkerRole.cpp - CHouseWorkerRole (CHouseWorkerRole.hpp): 0x44F3D0 (LogicUpdate), 0x44F720 (HandleEvent),
   0x44F6F0 (PopAndUpdate), and the walk of the state 7 (WalkTarget, 0x44F449) */
#include "s4.h"
#include "game/roles/settlers/CHouseWorkerRole.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"
#include "game/ObjectIds.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/CPile.hpp"

#define HOUSE_GLOBAL  GAME_VAR(uint8_t *, 0x00A32A04)    /* the random generator object (seed at +0x4C, counter at +0x50) */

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
#define SETTLER_OFF_24        0x24   /* byte: the settler's flag for the walk */
#define SETTLER_OFF_2C        0x2C   /* int: the generator's +0x20 at the start of the logic step */
#define SETTLER_OFF_46        0x46   /* byte: the settler's state */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_4F69B0  S4R_Trace                /* the trace printf (0x4F69B0) */
#define ORIG_41A560(o, a)  ((void (CC_THISCALL *)(void *, int))0x0041A560)(o, a)            /* ret 4 */
#define ORIG_469AC0(o, a)  ((void (CC_THISCALL *)(void *, int))0x00469AC0)(o, a)            /* ret 4: the object's work count */
#define ORIG_526010(s)     S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(s)) /* cdecl, the walk's cleanup (ret 0) (0x526010) */
#define ORIG_5257F0(type, player)  S4R_CWalking_Create((type), (player))   /* cdecl, the walker factory (ret 0): (type, player) (0x5257F0) */

#define TEXT_UNKNOWN_EVENT  ((const char *)0x00629D10)   /* "ConvertEventIntoGoal HouseWorker - unknown event %u" */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the goal of a settler: the lookup (kind, word) goes to the settler's slot 0x70 */
void SendGoal(game::simulation::ObjectBase *settler, unsigned kind, uint16_t word)
{
    GoalTable::Send(settler, kind, word);
}

}

/* 0x44F3D0 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    *(int *)((char *)settler + SETTLER_OFF_2C) = *(int *)(HOUSE_GLOBAL + 0x20);
    game::roles::ISettlerRole::SetCursor(settler, reinterpret_cast<const uint8_t *>(*(int *)((char *)settler + SETTLER_QUEUE_NODE) + 8));

    /* the state indexes the jump table directly (the original has no -7 here: `movsx eax, [esi+4]; cmp eax, 0x18`) */
    int st = (int8_t)state;
    if ((unsigned)st > 0x18)
        return;

    switch (st) {
    case HOUSE_STATE_WALK:                 /* 0 (0x44F449) */
        WalkTarget(settler);
        return;

    case HOUSE_STATE_WALK_B:               /* 1 (0x44F549) and 3 (0x44F5F1): the task from the role's byte at +7, minus 1 */
    case 3:
        if (!CheckGoal(settler))
            return;
        settler->SetTaskByManager((int)(uint8_t)(byte7 - 1));
        return;

    case HOUSE_STATE_STEP:                 /* 2 (0x44F570): the task from the role's byte at +6, capped at 0x1F */
    {
        if (!CheckGoal(settler))
            return;
        uint8_t b = (uint8_t)byte6;
        settler->SetTaskByManager(b > 0x1F ? 0x1F : (int)(int8_t)b);
        return;
    }

    case HOUSE_STATE_HALF:                 /* 4 (0x44F5AD) and 5 (0x44F5C7): the task is half of the role's byte at +6 */
    case 5: {
        if (!CheckGoal(settler))
            return;
        if (st == HOUSE_STATE_HALF)
            *((uint8_t *)settler + SETTLER_OFF_24) = (uint8_t)(byte7 - 1);   /* the role's byte at +7 */
        int v = (int8_t)byte6;
        settler->SetTaskByManager((v - (v >> 31)) >> 1);   /* signed division by 2, rounded toward zero */
        return;
    }

    case HOUSE_STATE_STEP_OFF: {           /* 0xA (0x44F618): one walk step by the stored offsets */
        *((uint8_t *)settler + SETTLER_OFF_24) = 1;
        int p = pos;
        int newp = (p & 0xFFFF) + ((((p >> 16) + (int)short10) << 16) + (int)short0E);
        pos = newp;
        game::roles::ISettlerRole::WalkSettler(settler, newp, 0);
        state = 6;
        *((uint8_t *)settler + SETTLER_OFF_46) = 5;
        BaseStep(settler);
        return;
    }

    case HOUSE_STATE_RANDOM: {
        *((uint8_t *)settler + SETTLER_OFF_46) = 0;
        uint32_t counter = *(uint32_t *)(HOUSE_GLOBAL + 0x50) + 1;
        *(uint32_t *)(HOUSE_GLOBAL + 0x50) = counter;
        uint32_t seed = *(uint32_t *)(HOUSE_GLOBAL + 0x4C) * 0x6C078965u + 1;
        *(uint32_t *)(HOUSE_GLOBAL + 0x4C) = seed;
        settler->SetTaskByManager((int)(((seed >> 16) & 3) + 1));
        return;
    }

    case HOUSE_STATE_OBJECT: {
        if (!CheckGoal(settler))
            return;
        *(uint32_t *)((char *)settler + 0x14) &= ~0x100u;   /* and bh, 0xfe: bit 0x100 of the settler's flags */
        *((uint8_t *)settler + SETTLER_OFF_46) = 0x0A;
        walkX = 0.0f;
        walkY = 0.0f;
        game::simulation::ObjectBase *obj = g_objects[word20];
        void *manager = *(void **)((char *)obj + 0x58);
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(manager, 19))(manager, obj, (int)settler->id);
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
    *((uint8_t *)settler + SETTLER_OFF_46) = 0x0A;

    double y = (double)(int)short10;
    double x = (double)(int)short0E;
    float f24 = walkX;
    float f28 = walkY;

    /* x87: y*12 and x*24 - y*12, the first distance is stored as a float (X1) */
    double yScaled = y * HOUSE_WALK_Y_SCALE;
    float X1 = (float)((x * HOUSE_WALK_X_SCALE - yScaled) - (double)f24);
    /* Y1 is kept in extended precision in the original (no store) */
    double Y1 = yScaled - (double)f28;

    int yi = (int)Y1;                    /* _ftol: truncation */
    if (yi < 0) yi = -yi;
    double r1d = (double)yi * HOUSE_WALK_INV_Y + HOUSE_WALK_ROUND;
    int R1 = (int)r1d;

    double D = (double)X1 - Y1;
    int xi = (int)D;
    if (xi < 0) xi = -xi;
    double r2d = (double)xi * HOUSE_WALK_INV_X + HOUSE_WALK_ROUND;
    int R2 = (int)r2d;

    int V = (R2 < R1) ? R1 : R2;
    int n = 9 * V;
    byte6 = (uint8_t)n;

    if (n <= 0) {
        walkStepX = 0.0f;
        walkStepY = 0.0f;
        settler->SetTaskByManager(1);
        return;
    }

    double T = 1.0 / (double)n;
    walkStepX = (float)(T * (double)X1);
    walkStepY = (float)(T * Y1);
    settler->SetTaskByManager(9);
}

/* 0x44F720 (thiscall, two arguments: the settler, the event; ret 8) */
void CHouseWorkerRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    unsigned kind = settler->byte20 & 0xF;
    unsigned word0C = settler->word0C;

    switch (ev->type) {
    case HOUSE_EVENT_OBJECT: {
        if (!CheckGoal(settler))
            return;
        uint8_t *entry = GoalTable::Entry(kind, word0C);
        game::simulation::ObjectBase *target = g_objects[ev->objectId];
        word20 = target->id;
        SetTarget(settler, *(int *)((uint8_t *)target + 0x48));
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
        if ((settler->field14 & SETTLER_FLAG_HANDLED) == 0) {
            ORIG_4F69B0(TEXT_UNKNOWN_EVENT, ev->type);
            settler->SetTaskByManager(1);
        }
        return;
    }
}

/* 0x44F6F0 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::PopAndUpdate(game::simulation::ObjectBase *settler)
{
    uint32_t *node = *(uint32_t **)((char *)settler + SETTLER_QUEUE_NODE);
    *(uint32_t *)((char *)settler + SETTLER_QUEUE_NODE) = *node;
    uint32_t *head = *(uint32_t **)((char *)settler + SETTLER_QUEUE_REF);
    uint32_t cur = *(uint32_t *)((char *)settler + SETTLER_QUEUE_NODE);
    if (cur != head[1]) {
        LogicStep(settler);   /* the logic step (slot 10) */
    } else {
        state = 0x11;
    }
}

/* 0x44F010 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::UnregisterWalk(game::simulation::ObjectBase *settler)
{
    ORIG_526010(settler);
}

/* 0x44F020 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::ClearWalk(game::simulation::ObjectBase *settler)
{
    ORIG_526010(settler);
    walkX = 0.0f;
    walkY = 0.0f;
}

/* 0x44F040 (thiscall, one argument: the settler; ret 4): the walker of the settler's player; the walker's slot 2 gets (-1, 0) */
void *CHouseWorkerRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    int player = (int)(*((uint8_t *)settler + 0x20) >> 4);
    void *walker = ORIG_5257F0(1, player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

/* 0x44F300 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::WalkAdvance(game::simulation::ObjectBase *settler)
{
    int st = (int8_t)state;
    uint8_t *s24 = (uint8_t *)settler + 0x24;
    unsigned count = word8;

    if (st == 0) {
        unsigned b7 = byte7;
        unsigned rem = ((unsigned)*s24 + count) % b7;
        *s24 = (uint8_t)rem;
        if (rem == 0 && b7 > 1)
            *s24 = 1;
        float f24 = walkX;
        float f28 = walkY;
        float f2C = walkStepX;
        float f30 = walkStepY;
        for (unsigned i = 0; i < count; ++i) {
            f24 = (float)((double)f24 + (double)f2C);
            f28 = (float)((double)f28 + (double)f30);
        }
        walkX = f24;
        walkY = f28;
        return;
    }

    if (st == 4) {
        unsigned v = *s24;
        if (v <= count)
            *s24 = 0;
        else
            *s24 = (uint8_t)(v - count);
        return;
    }

    if (st == 5) {
        unsigned sum = (unsigned)*s24 + count;
        unsigned b7 = byte7;
        if (sum < b7)
            *s24 = (uint8_t)sum;
        else if (b7 != 0)
            *s24 = (uint8_t)(b7 - 1);
        else
            *s24 = 0;
    }
}

/* the release step: virtual slot 9 (0x24) with the settler */
void CHouseWorkerRole::ReleaseStep(game::simulation::ObjectBase *settler)
{
    ReleaseStep(settler);
}

/* 0x44F070 (thiscall, one argument: the settler; ret 4) */
void CHouseWorkerRole::TickStep(game::simulation::ObjectBase *settler)
{
    if (!CheckGoal(settler))
        return;
    WalkStep(settler);

    int st = (int8_t)state;
    if ((unsigned)st > 6)
        return;

    switch (st) {
    case 0: {                          /* 0x44F2B0: byte +6 minus 9; a positive result is a task of 9, else the release step */
        uint8_t b = (uint8_t)(byte6 + 0xF7);
        byte6 = (int8_t)b;
        if ((int8_t)b > 0)
            settler->SetTaskByManager(9);
        else
            ReleaseStep(settler);
        return;
    }

    case 1:                            /* 0x44F1B3: the min of the two counters is taken off +6 and given as the task */
    case 3: {                          /* 0x44F21E: the same, with the settler's queue node byte (+0x10) to the role's +7 */
        uint8_t byte7v = (uint8_t)byte7;
        int b6 = (int8_t)byte6;
        uint8_t m = (b6 > (int)byte7v) ? byte7v : (uint8_t)byte6;
        uint8_t rest = (uint8_t)(byte6 - m);
        byte6 = (int8_t)rest;
        if ((int8_t)rest > 0) {
            if (st == 3) {
                uint32_t *node = *(uint32_t **)((char *)settler + SETTLER_QUEUE_NODE);
                byte7 = (int8_t)*((uint8_t *)node + 0x10);
            }
            settler->SetTaskByManager((int)m);
            return;
        }
        if (st == 1) {
            if (settler->word0C == 0x14) {
                game::simulation::ObjectBase *obj = g_objects[word22];
                if (obj != NULL && obj->kind == game::simulation::ObjectKind::Settler)
                    ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 6))(obj, -1);
            }
            ReleaseStep(settler);
            return;
        }
        /* state 3, the rest: the object of the work place (word22) gets the role's byte +0xB when its kind is 2 or 4 */
        uint32_t maxId = GAME_VAR(uint32_t, 0x00778A54);
        if ((uint32_t)word22 > maxId) {
            ReleaseStep(settler);
            return;
        }
        game::simulation::ObjectBase *obj = g_objects[word22];
        if (obj != NULL) {
            game::simulation::ObjectKind kind = obj->kind;
            if (kind == game::simulation::ObjectKind::VehicleAlt || kind == game::simulation::ObjectKind::Vehicle)
                ORIG_469AC0(obj, (int)byteB);
        }
        byteB = 0;
        ReleaseStep(settler);
        return;
    }

    case 2: {                          /* 0x44F0A3: byte +6 minus 0x1F; a task of at most 0x1F, else the release step */
        uint8_t b = (uint8_t)(byte6 - 0x1F);
        byte6 = (int8_t)b;
        if ((int8_t)b <= 0) {
            ReleaseStep(settler);
            return;
        }
        settler->SetTaskByManager(b > 0x1F ? 0x1F : (int)(int8_t)b);
        return;
    }

    case 4:                            /* 0x44F0EC: half of the counter +7 (unsigned) is taken off +6 */
    case 5: {                          /* 0x44F162: the same, with no decrement of the task */
        uint8_t half = (uint8_t)((uint8_t)byte7 >> 1);
        uint8_t rest = (uint8_t)(byte6 - half);
        byte6 = (int8_t)rest;
        if ((int)(int8_t)rest < (int)half) {
            ReleaseStep(settler);
            return;
        }
        if (st == 4 && settler->word0C == 0xF) {
            game::simulation::ObjectBase *obj = g_objects[word20];
            void *mgr = *(void **)((char *)obj + 0x58);
            byteB = *((uint8_t *)mgr + 0x17C);
        }
        game::simulation::ObjectBase *obj = g_objects[word20];
        void *mgr = *(void **)((char *)obj + 0x58);
        int id = ((int (CC_THISCALL *)(void *, int))VFUNC(mgr, 14))(mgr, (int)byteB);
        game::simulation::ObjectBase *target = g_objects[id];
        if (st == 4) {
            static_cast<game::simulation::CPile *>(target)->AddAmount(1);
            int v = (int)half - 1;
            byteB = 0;
            settler->SetTaskByManager(v);
        } else {
            ORIG_41A560(target, 1);
            settler->SetTaskByManager((int)half);
        }
        return;
    }

    case 6:                            /* 0x44F0DA: clears the settler's byte +0x45 and runs the base step */
        *((uint8_t *)settler + 0x45) = 0;
        BaseStep(settler);
        return;

    default:
        return;
    }
}

/* 0x44EEB0 (thiscall, no arguments): the constant 4 */
int CHouseWorkerRole::Kind()
{
    return 4;
}

/* 0x44EED0 (thiscall, one argument: the flags; ret 4): the base destructor 0x44ED70 sets the vtable back to the base interface;
   bit 0 of the flags frees the object (0x5AFEF6) */
void CHouseWorkerRole::Destroy(unsigned flags)
{
    *(void **)this = (void *)0x005C67A8;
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
    return self->Kind();
}

CC_THISCALL void S4R_CHouseWorkerRole_TickStep(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->TickStep(settler);
}

CC_THISCALL void S4R_CHouseWorkerRole_WalkAdvance(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler)
{
    self->WalkAdvance(settler);
}

CC_THISCALL game::roles::settlers::CHouseWorkerRole *S4R_CHouseWorkerRole_ScalarDeleting(game::roles::settlers::CHouseWorkerRole *self, unsigned flags)
{
    self->Destroy(flags);
    return self;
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
