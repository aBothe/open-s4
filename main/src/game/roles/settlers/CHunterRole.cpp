/**
 * @file CHunterRole.cpp
 * @brief CHunterRole (RTTI, vtable 0x5C79F8), RoleEvent (guess)
 * @details
 *   `src/game/roles/CHunterRole.cpp` (class CHunterRole, `game/roles/RoleEvent.hpp`)
 *   the hunter's settler role: HandleEvent (0x4502B0, slot 14: the goal events of a settler: type 1 an object goal, type 5 GATHER, type 9 release, other events logged and passed on through the settler's flags 0x20000000 and 0x470C70) and Release (0x450460, slot 16: the cell mark of the settler's position through 0x41B6F0, then the role's base release 0x459470). The goal table at 0x72E148 (44-byte entries, 70 per settler kind, the pointer at +0x1C). The settler is an ObjectBase (no CSettler class yet). Rebuilt with it (own hooks, see the rows below): ISettlerRole::SetTarget (0x458FE0), ISettlerRole::SetWord22 (0x444AA0), ISettlerRole::CheckGoal (0x459750), GoalTable::Lookup (0x4742F0), ObjectBase::RegisterForLogicUpdate (0x470C70). Boundary (original): 0x459470 (the role's base release, with its own EH frame), 0x41B6F0 (cell marks), 0x4767E0 (the object manager), the settler's slot 0x70 (0x453FB0), and the trace printf 0x4F69B0. Checked: `checkrets.py` 0 mismatches of 882 hooks; the hunt test map (`seedrun.ps1 -Mission hunt -Fast`, `S4REBUILD_TICKMS=10`, 70 s): 421 of 421 trace lines identical with and without the two hooks; temporary logs showed the rebuilt code running one object goal (type 1) and five GATHER events (type 5). Not reached by the test: the release (type 9, so Release is checked by reading only), the unknown-event path.
 */

/* CHunterRole.cpp - CHunterRole (CHunterRole.hpp): 0x4502B0 (HandleEvent) and 0x450460 (Release) */
#include "s4.h"
#include "game/simulation/CPileManager.hpp"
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

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;


/* event types of the role (the event's +0x04) */
#define ROLE_EVENT_OBJECT   1   /* goal on an object (object id at +0x0C) */
#define ROLE_EVENT_GATHER   5   /* GATHER: the hunter gathers for the entity at +0x10 */
#define ROLE_EVENT_RELEASE  9   /* release: sets bit 0x100 of the settler's flags */


/* original functions still called (their stack cleanup as in the disassembly) */

#define TEXT_UNKNOWN_EVENT   ((const char *)0x00629F0C)  /* "ConvertEventIntoGoal HunterRole - unknown event %u" */
#define TEXT_GATHER_SENT     ((const char *)0x00629ED4)  /* "HunterRole: GATHER was sent to Hunter %d for Entity %d" */
#define TEXT_UPDATE_UNKNOWN_TASK ((const char *)0x00629E90)  /* "HunterJob - Update unknown task" (ReduceFrame) */

namespace game {
namespace roles {
namespace settlers {

/* 0x4502B0 (thiscall, two arguments: the settler, the event; ret 8) */
void CHunterRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    unsigned kind = settler->byte20 & 0xF;
    unsigned word0C = settler->type;

    if (ev->type == ROLE_EVENT_OBJECT) {
        uint8_t *entry = GoalTable::Entry(kind, word0C);
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        word20 = target->id;
        if (!CheckGoal(settler))
            return;
        SetTarget(settler, static_cast<game::simulation::CBuilding *>(target)->point48);
        GoalTable::Send(settler, kind, GoalTable::Word(entry, 0));
        return;
    }

    if (ev->type == ROLE_EVENT_GATHER) {
        uint8_t *entry = GoalTable::Entry(kind, word0C);
        SetTarget(settler, (int)ev->flags);

        /* the cell of the role loses the bit (the cell byte at mapFlags[y * size + x]) */
        game::map::MapPosition at(targetPos);
        unsigned x = at.X();
        int y = at.Y();
        uint8_t *cell = game::map::Landscape::Get().CellFlags() + (unsigned)((game::map::Landscape::Get().Size()) * y) + x;
        *cell &= ROLE_CELL_BIT_RELEASE;

        if (!CheckGoal(settler))
            return;
        SetTask((int)ev->entity);
        S4R_Trace(TEXT_GATHER_SENT, (int)settler->id, (int)ev->entity);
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
        S4R_Trace(TEXT_UNKNOWN_EVENT, ev->type);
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
    return GAME_VAR(int32_t, 0x00629D44);
}

/* 0x44FA70 (thiscall, one argument; ret 4; virtual slot 3): the cdecl registration 0x526010 with the argument */
void game::roles::settlers::CHunterRole::ReregisterWalker(void *walker)
{
    ((void(CC_CDECL *)(void *))(uintptr_t)0x00526010)(walker);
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
    ((void(CC_CDECL *)(void *))(uintptr_t)0x00526010)(walker);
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
        if (frame > word8)
            settler->frame = static_cast<uint8_t>(frame - static_cast<uint8_t>(word8));
        else
            settler->frame = 0;
    } else {
        S4R_Trace(TEXT_UPDATE_UNKNOWN_TASK);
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
    vtable = reinterpret_cast<void *>(0x005C67A8);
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
    game::roles::settlers::CHunterRole *r = self->ScalarDtor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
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
    LogicStep(settler);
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
    unsigned player = settler->byte20 >> 4;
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
