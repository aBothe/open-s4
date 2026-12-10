/* CPioneerRole.cpp - CPioneerRole (CPioneerRole.hpp): 0x4513E0 (LogicUpdate) and 0x451650 (HandleEvent) */
#include "s4.h"
#include "game/roles/CPioneerRole.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/RoleEvent.hpp"

/* states of the role (its byte at +0x04). The numbers are the case labels of the original; the names are guesses. */
#define PIONEER_STATE_START  7      /* start of a work walk: walk to the stored position */
#define PIONEER_STATE_MOVE   0x0A   /* walk on, with the flag from the settler */
#define PIONEER_STATE_MOVE2  0x25   /* walk on, flag 0x2000 */
#define PIONEER_STATE_CHECK  0x0D   /* check of the walk, counts the steps */
#define PIONEER_STATE_DONE   0x10   /* finished: the job goes to the manager with the role's byte at +6 */
#define PIONEER_STATE_IDLE   0x11   /* idle: back to the manager with 1 */
#define PIONEER_STATE_OBJECT 0x18   /* the object of the role (word at +0x20) */
#define PIONEER_STATE_FIND   0x1F   /* search for a place at the settler's position */

/* event types of the role (the event's +0x04) */
#define PIONEER_EVENT_TARGET 7      /* the event sets the settler's 0x2000 flag and the GUI event 0x15 */
#define PIONEER_EVENT_STOP   9      /* the event sets the settler's 0x2000 flag and the role's slot 16 */
#define PIONEER_EVENT_WORK   0x11   /* the work place (x, y at the event's value) */
#define PIONEER_EVENT_GOAL   0x18   /* the goal of an object (object id at +0x0C) */
#define PIONEER_EVENT_CALL   0x19   /* the call of the settler: the 0x455660 report and the GUI event 0x15 */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_454010(s)   ((void (CC_THISCALL *)(void *))0x00454010)(s)                                    /* ret 0 */
#define ORIG_459000      ((void (CC_THISCALL *)(void *, ObjectBase *, int, int, int))0x00459000)          /* ret 0x10: this; settler, x, y, flag */
#define ORIG_452E80      ((uint8_t (CC_THISCALL *)(void *, ObjectBase *, RoleEvent *))0x00452E80)       /* ret 8 */
#define ORIG_452F40      ((uint8_t (CC_THISCALL *)(void *, ObjectBase *))0x00452F40)                     /* ret 4 */
#define ORIG_459020      ((void (CC_THISCALL *)(void *, ObjectBase *, int))0x00459020)                  /* ret 8 */
#define ORIG_451990      ((uint8_t (CC_THISCALL *)(void *, ObjectBase *))0x00451990)                     /* ret 4 */
#define ORIG_451960      ((void (CC_THISCALL *)(void *, ObjectBase *))0x00451960)                        /* ret 4 */
#define ORIG_451BA0      ((uint8_t (CC_THISCALL *)(void *, int, int, ObjectBase *, int))0x00451BA0)     /* ret 0x10 */
#define ORIG_479FD0      ((void (CC_THISCALL *)(void *, int, int))0x00479FD0)                            /* ret 8: settler; pos, flag */
#define ORIG_455660(id, x, y) ((void (CC_THISCALL *)(void *, int, int, int))0x00455660)(ROLE_STAT_OBJECT, id, x, y) /* ret 0xC */
#define ORIG_526010(s)   S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(s)) /* cdecl, one argument (0x526010) */
#define ORIG_4AF230(id)  ((void (CC_THISCALL *)(void *, int))0x004AF230)(ROLE_TAIL_OBJECT, id)           /* ret 4 */

namespace game {
namespace roles {

namespace {

/* the cell mark of the role's position is released and the position cleared (the original's `if (pos) {...}`) */
void ReleaseRolePos(CPioneerRole *self)
{
    if (self->pos != 0) {
        unsigned x = (unsigned)self->pos & 0xFFFF;
        int y = self->pos >> 16;
        uint8_t *cell = ROLE_MAP_FLAGS + (unsigned)(ROLE_MAP_SIZE * y) + x;
        *cell &= ROLE_CELL_BIT_RELEASE;
        self->pos = 0;
    }
}

/* the GUI event: (code, player, id, value) */
void NotifyGui(int code, int player, int id, int value)
{
    ((void (CC_THISCALL *)(void *, int, int, int, int))VFUNC(ROLE_GUI, GUI_VT_EVENT))(ROLE_GUI, code, player, id, value);
}

}

/* 0x4513E0 (thiscall, one argument: the settler; ret 4) */
void CPioneerRole::LogicUpdate(ObjectBase *settler)
{
    uint32_t flags = (uint32_t)settler->field14;
    bool bl = ((flags >> 0x14) & 1) != 0;   /* bit 0x100000: a goal of the event 0x18 */
    settler->field14 = (int)(flags & 0xFFEFFFFF);

    if (ORIG_452F40(this, settler))
        return;
    ORIG_459020(this, settler, *(int *)((char *)settler + 0x5C) + 8);

    int st = (int8_t)state;
    if ((unsigned)(st - 7) > 0x1E)
        return;

    switch (st) {
    case PIONEER_STATE_START:
        *(uint8_t *)((char *)settler + 0x24) = 1;
        if (short0E > 0 || short10 > 0)
            ORIG_459000(this, settler, (int)short0E, (int)short10, 0);
        ORIG_479FD0(settler, pos, 0);
        state = 6;
        *(uint8_t *)((char *)settler + 0x46) = 5;
        ((void (CC_THISCALL *)(void *, ObjectBase *))VFUNC(this, ROLE_VT_BASE_STEP))(this, settler);
        return;

    case PIONEER_STATE_MOVE:
    case PIONEER_STATE_MOVE2:
        *(uint8_t *)((char *)settler + 0x24) = 1;
        bl = bl || (st == PIONEER_STATE_MOVE2);
        ORIG_479FD0(settler, pos, bl ? SETTLER_FLAG_GOAL : 0);
        state = 6;
        *(uint8_t *)((char *)settler + 0x46) = 5;
        ((void (CC_THISCALL *)(void *, ObjectBase *))VFUNC(this, ROLE_VT_BASE_STEP))(this, settler);
        return;

    case PIONEER_STATE_CHECK:
        if (ORIG_451990(this, settler)) {
            ((void (CC_THISCALL *)(void *, ObjectBase *))VFUNC(this, ROLE_VT_RELEASE_STEP))(this, settler);
            return;
        }
        dword3C += 0x20;
        dword38 += 1;
        if (dword38 <= 0x1C)
            settler->SetTaskByManager(1);
        else
            ORIG_451960(this, settler);
        return;

    case PIONEER_STATE_DONE:
        *(uint8_t *)((char *)settler + 0x46) = 0x0A;
        settler->SetTaskByManager((int8_t)byte6);
        return;

    case PIONEER_STATE_IDLE:
        *(uint8_t *)((char *)settler + 0x46) = 0;
        settler->SetTaskByManager(1);
        return;

    case PIONEER_STATE_OBJECT: {
        if (word20 == 0)
            return;
        ObjectBase *obj = ROLE_OBJECT_TABLE[word20];
        ((void (CC_THISCALL *)(void *, int))VFUNC(obj, OBJECT_VT_STATE))(obj, (int)settler->id);
        return;
    }

    case PIONEER_STATE_FIND: {
        int p = settler->pos;   /* the settler's position (edi), not the role's */
        if (ORIG_451BA0(this, p & 0xFFFF, p >> 16, settler, 0)) {
            *(uint8_t *)((char *)settler + 0x46) = 0x0A;
            settler->SetTaskByManager((int8_t)byte6);
            return;
        }
        ReleaseRolePos(this);
        /* the settler's list entry at +0x5C is popped */
        uint32_t *node = *(uint32_t **)((char *)settler + 0x5C);
        *(uint32_t *)((char *)settler + 0x5C) = *(uint32_t *)node;
        ((void (CC_THISCALL *)(void *, ObjectBase *))VFUNC(this, ROLE_VT_RELEASE_STEP))(this, settler);
        return;
    }

    default:
        return;
    }
}

/* 0x451650 (thiscall, two arguments: the settler, the event; ret 8) */
void CPioneerRole::HandleEvent(ObjectBase *settler, RoleEvent *ev)
{
    unsigned kind = settler->byte20 & 0xF;
    unsigned word0C = settler->word0C;

    switch (ev->type) {
    case PIONEER_EVENT_TARGET:
        settler->field14 = (settler->field14 & ~0x8000) | SETTLER_FLAG_GOAL;
        ORIG_454010(settler);
        NotifyGui(0x15, (int)settler->byte20 >> 4, (int)settler->id, (int)ev->objectId);
        return;

    case PIONEER_EVENT_STOP:
        settler->field14 |= SETTLER_FLAG_GOAL;
        ((void (CC_THISCALL *)(void *, ObjectBase *, int))VFUNC(this, ROLE_VT_RELEASE))(this, settler, (int)ev->entity);
        return;

    case PIONEER_EVENT_WORK: {
        ReleaseRolePos(this);
        if (ev->subType != 0xD)
            return;
        if (ORIG_452E80(this, settler, ev))
            return;
        unsigned value = ev->entity;
        unsigned x = value & 0xFFFF;
        int y = (int)value >> 16;
        int mode;
        if ((ev->objectId & 4) == 0) {
            dword38 = 0;
            dword3C = 0;
            dword30 = (int)x;
            dword34 = y;
            mode = 0xC0;
        } else {
            mode = 0xC1;
        }
        ORIG_459000(this, settler, (int)x, y, 0);
        GoalTable::Send(settler, kind, (uint16_t)mode);
        return;
    }

    case PIONEER_EVENT_GOAL: {
        ObjectBase *target = ROLE_OBJECT_TABLE[ev->objectId];
        uint8_t *entry = GoalTable::Entry(kind, word0C);
        int r = ((int (CC_THISCALL *)(void *, int, int))VFUNC(target, OBJECT_VT_CHECK))(target, (int)settler->kind, (int)settler->id);
        if (r != 0 && (target->field14 & 0x3000000)) {
            SetTarget(settler, r);
            settler->field14 |= SETTLER_FLAG_TASK;
            GoalTable::Send(settler, kind, GoalTable::Word(entry, 0));
            if (((int)settler->byte20 >> 4) == ROLE_PLAYER)
                ORIG_4AF230((int)settler->id);
            ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_GOAL))(target, (int)settler->id);
            settler->field14 &= 0xFFFFDDFF;   /* clears 0x200 and 0x2000 (the original's `and ..., 0xFFFFDDFF`) */
            ((void (CC_THISCALL *)(void *, int))VFUNC(ROLE_MANAGER_OBJ, GUI_VT_OBJECT))(ROLE_MANAGER_OBJ, (int)settler->id);
            NotifyGui(0x12, (int)settler->byte20 >> 4, (int)settler->id, (int)word20);
            return;
        }
        /* no object: the goal is the settler's own word at +0x0C */
        settler->field14 |= SETTLER_FLAG_GOAL;
        GoalTable::Send(settler, kind, (uint16_t)word0C);
        return;
    }

    case PIONEER_EVENT_CALL: {
        unsigned value = ev->entity;
        ORIG_455660((int)settler->id, (int)(value & 0xFFFF), (int)value >> 16);
        ORIG_526010(settler);
        settler->field14 = (settler->field14 & ~0x8000) | 0x2100;
        ORIG_454010(settler);
        NotifyGui(0x15, (int)settler->byte20 >> 4, (int)settler->id, (int)word20);
        return;
    }

    default:
        if ((settler->field14 & SETTLER_FLAG_HANDLED) == 0)
            settler->SetTaskByManager(1);
        return;
    }
}

}
}

CC_THISCALL void S4R_CPioneerRole_LogicUpdate(game::roles::CPioneerRole *self, game::ObjectBase *settler)
{
    self->LogicUpdate(settler);
}

CC_THISCALL void S4R_CPioneerRole_HandleEvent(game::roles::CPioneerRole *self, game::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}
