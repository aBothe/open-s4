/* CHunterRole.cpp - CHunterRole (CHunterRole.hpp): 0x4502B0 (HandleEvent) and 0x450460 (Release) */
#include "s4.h"
#include "game/roles/settlers/CHunterRole.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"
#include "game/roles/RoleEvent.hpp"

#define g_hunterObj ((void *)0x0068CF60)                  /* the object 0x41B6F0 is a method of (cell marks) */

/* event types of the role (the event's +0x04) */
#define ROLE_EVENT_OBJECT   1   /* goal on an object (object id at +0x0C) */
#define ROLE_EVENT_GATHER   5   /* GATHER: the hunter gathers for the entity at +0x10 */
#define ROLE_EVENT_RELEASE  9   /* release: sets bit 0x100 of the settler's flags */

#define SETTLER_FLAG_RELEASE 0x100        /* set by the release event */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_459470  ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))0x00459470)  /* ret 8: the role's base release */
#define ORIG_41B6F0  ((void (CC_THISCALL *)(void *, int, int, int, int))0x0041B6F0) /* ret 0x10: ecx = g_hunterObj; x, y, mark, 1 */
#define ORIG_4F69B0  S4R_Trace             /* the trace printf (0x4F69B0) */

#define TEXT_UNKNOWN_EVENT   ((const char *)0x00629F0C)  /* "ConvertEventIntoGoal HunterRole - unknown event %u" */
#define TEXT_GATHER_SENT     ((const char *)0x00629ED4)  /* "HunterRole: GATHER was sent to Hunter %d for Entity %d" */

namespace game {
namespace roles {
namespace settlers {

/* 0x4502B0 (thiscall, two arguments: the settler, the event; ret 8) */
void CHunterRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    unsigned kind = settler->byte20 & 0xF;
    unsigned word0C = settler->word0C;

    if (ev->type == ROLE_EVENT_OBJECT) {
        uint8_t *entry = GoalTable::Entry(kind, word0C);
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[ev->objectId];
        word20 = target->id;
        if (!CheckGoal(settler))
            return;
        SetTarget(settler, *(int *)((uint8_t *)target + 0x48));
        GoalTable::Send(settler, kind, GoalTable::Word(entry, 0));
        return;
    }

    if (ev->type == ROLE_EVENT_GATHER) {
        uint8_t *entry = GoalTable::Entry(kind, word0C);
        SetTarget(settler, (int)ev->flags);

        /* the cell of the role loses the bit (the cell byte at mapFlags[y * size + x]) */
        unsigned x = (unsigned)pos & 0xFFFF;
        int y = pos >> 16;
        uint8_t *cell = ROLE_MAP_FLAGS + (unsigned)(ROLE_MAP_SIZE * y) + x;
        *cell &= ROLE_CELL_BIT_RELEASE;

        if (!CheckGoal(settler))
            return;
        SetTask((int)ev->entity);
        ORIG_4F69B0(TEXT_GATHER_SENT, (int)settler->id, (int)ev->entity);
        GoalTable::Send(settler, kind, GoalTable::Word(entry, 2));
        return;
    }

    if (ev->type == ROLE_EVENT_RELEASE) {
        settler->field14 |= SETTLER_FLAG_RELEASE;
        Release(settler, -1);
        return;
    }

    /* other events: the settler is passed on unless it was already converted into a goal */
    if (!CheckGoal(settler))
        return;
    if ((settler->field14 & SETTLER_FLAG_HANDLED) == 0) {
        ORIG_4F69B0(TEXT_UNKNOWN_EVENT, ev->type);
        settler->SetTaskByManager(1);
    }
}

/* 0x450460 (thiscall, two arguments: the settler, the value; ret 8). Forced inline: the hook thunk must end in its own
   ret 8, not in a tail jump through a register (tools\checkrets.py cannot follow that). */
__attribute__((always_inline)) void CHunterRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (byte2C != 0) {
        int x = settler->pos & 0xFFFF;
        int y = settler->pos >> 16;
        ORIG_41B6F0(g_hunterObj, x, y, (int)byte2C, 1);
    }
    ORIG_459470(this, settler, value);
    /* no tail jump: the hook thunk keeps its own ret 8 (checkrets cannot follow a jump through eax) */
    __asm__ __volatile__("" ::: "memory");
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
