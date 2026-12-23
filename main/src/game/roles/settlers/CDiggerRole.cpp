/* CDiggerRole.cpp - CDiggerRole (CDiggerRole.hpp): 0x4475C0, 0x4475F0, 0x447600, 0x4475E0, 0x447740, 0x447750, 0x447770,
   0x4477A0, 0x4477F0, 0x447A10, 0x447980, 0x447A60, 0x4476D0 (the dump), 0x447D70 (LevelSiteCell, the cell check). Not rebuilt:
   the stream constructor (0x447630), the walk step 0x447AB0 (called by address) and the base functions. */
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "engine/IGfxEngine.hpp"
#include "s4.h"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/settlers/CDiggerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6_stream.h"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* role states (the state byte +0x04 of the role; LogicUpdate's jump table: 7, 10, 16, 17, 24 run, the others return) */
#define DIGGER_STATE_GOAL_WALK    6     /* the walk to the goal is done; the base step runs (GetJob) */
#define DIGGER_STATE_WALK_START   7     /* start of the walk to the role's position */
#define DIGGER_STATE_WALK_NEXT    10    /* the same walk start as state 7 (the jump table shares the case) */
#define DIGGER_STATE_FIND_CELL    16    /* the cell of the goal is searched (the walk table at 0x6E803D) */
#define DIGGER_STATE_RELEASED     17    /* RegisterForLogicUpdate(1) */
#define DIGGER_STATE_GOAL         24    /* the goal of the target object: the manager's slot 19 and the goal lookup */

/* event types of the role (the event's +0x04) */
#define DIGGER_EVENT_OBJECT       1     /* goal on an object (object id at +0x0C) */
#define DIGGER_EVENT_CLEAR_A      7     /* release with the event's value (+0x14) */
#define DIGGER_EVENT_CLEAR_B      9     /* release with the event's value (+0x14) */

#define DIGGER_GOAL_WORD_OBJECT   0x44  /* the word of the goal lookup of an object goal (HandleEvent) */
#define DIGGER_GOAL_WORD_CELL     0xA1  /* the word of the goal lookup of the cell goal (LogicUpdate state 24) */

#define DIGGER_TYPE_ID   GAME_VAR(int, 0x0062963C)      /* the role's type id (slot 0) */
#define DIGGER_CELL_TABLE ((uint8_t *)0x006E803D)       /* the cell table of the search: index = the step of the walk */

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the manager of a shared object: its pointer at +0x58 */
void *ManagerOf(game::simulation::ObjectBase *object)
{
    return static_cast<game::simulation::CBuilding *>(object)->role;
}

/* IGfxEngine::CanChangeGround (import 0x5C11F0, stdcall member: the engine, then x, y and z; the engine is IGfxEngine::Current()) */
bool DiggerCanChangeGround(int32_t x, int32_t y, int32_t z)
{
    return ((bool(CC_STDCALL *)(::engine::IGfxEngine *, int32_t, int32_t, int32_t))IAT_PTR(0x005C11F0))(::engine::IGfxEngine::Current(), x, y, z);
}

/* IGfxEngine::UpdateWorldPosition (import 0x5C1228, stdcall member: the engine, then x and y) */
void DiggerUpdateWorldPosition(int32_t x, int32_t y)
{
    ((void(CC_STDCALL *)(::engine::IGfxEngine *, int32_t, int32_t))IAT_PTR(0x005C1228))(::engine::IGfxEngine::Current(), x, y);
}

}

/* 0x4476D0 (thiscall, one argument: the stream; ret 4). The base dump runs first; then the three fields, each as
   ' ' value ' ': 1 (unsigned literal), the word +0x2C (16 bits), the byte +0x2E (int). */
void CDiggerRole::Dump(msvc6::OStream &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<uint16_t>(Word2C()) << ' ';
    stream << ' ' << static_cast<int>(Byte2E()) << ' ';
}

/* 0x4475C0 (thiscall, no arguments; ret 0; returns this) */
CDiggerRole *CDiggerRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *(void **)this = (void *)0x005C6BBC;
    Word2C() = 0;
    Byte2E() = 0;
    return this;
}

/* 0x447600 (thiscall, one argument: the flags; ret 4; returns this). The base destructor 0x447620 only sets the vtable. */
CDiggerRole *CDiggerRole::ScalarDeleting(unsigned flags)
{
    *(void **)this = (void *)0x005C67A8;
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x4475F0 (thiscall, no arguments; ret 0) */
int CDiggerRole::TypeId()
{
    return DIGGER_TYPE_ID;
}

/* 0x4475E0 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CDiggerRole::Kind()
{
    return game::roles::SettlerRoleId::DIGGER;
}

/* 0x447740 (thiscall, one argument: the walk; ret 4) */
void CDiggerRole::ReleaseWalk(game::movement::CWalking *walk)
{
    walk->Reregister();
}

/* 0x447750 (thiscall, one argument: the walk; ret 4) */
void CDiggerRole::ReleaseWalkAndClear(game::movement::CWalking *walk)
{
    walk->Reregister();
    targetId = 0;
    Byte2E() = 0;
}

/* 0x447770 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CDiggerRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->Player();
    game::movement::CWalking *walk = game::movement::CWalking::Create(1, kind);
    walk->SetPosition(-1, 0); /* slot 2 (0x523A20), the same function in all five walker vtables: a direct call */
    return walk;
}

/* 0x447D70 (thiscall, one argument: the settler; ret 4; answers al). See the header. The EH frame of the original: none.
   Its listing, in order: the settler's cell (index = width * y + x; the cell record is 4 bytes, byte 0 the height); the word +0x2C;
   the target (the object of the word +0x20) and its role (+0x58, read before the branches, so a missing target faults there);
   branch A when the height differs from the word and the word is nonzero: A1 (height above the word) or A2 (below) checks the
   north-west and north cells against height +7 / -5 and the south and south-east cells against +5 / -7 (A1 / A2 respectively: the
   same pairs with the other sign); a hit is the blocked path C; otherwise the height moves by -1 (A1) or +1 (A2), the height is
   written, UpdateWorldPosition (x, y), the site's field +0x188 drops by one, CanChangeGround (x, y, 0x1C) and, when it allows,
   SetCellKindAndTile (x, y, 0x1C) and UpdateWorldPosition again; the answer is true (the D path).
   Branch B (word zero or equal to the height): the walk-table entry of the site's slot (the site's gridSlot at +0x180 plus 30 times the
   settler's player; the index is slot * 1025 + (x - tx) * 32 + (y - ty), tx and ty the target's cell) is cleared, then the flag byte at
   (x, y) of 0x681CF0 loses 0x10 and 0x20. Path C: the flag byte loses 0x20 only. Paths B and C end with the walk step 0x447AB0 (thiscall,
   the settler; its answer is not used) and answer false. The index arithmetic is the one of LogicUpdate's state 16 (above). */
bool CDiggerRole::LevelSiteCell(game::simulation::ObjectBase *settler)
{
    const int32_t width = GAME_VAR(int32_t, 0x006829A8u);
    uint8_t *const cells = GAME_VAR(uint8_t *, 0x006829A0u);
    uint8_t *const flags = GAME_VAR(uint8_t *, 0x00681CF0u);
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();
    const int32_t index = width * y + x;
    uint8_t *const cell = cells + 4u * static_cast<uint32_t>(index);
    const uint32_t word2C = Word2C();
    game::simulation::ObjectBase *const target = CObjectList::Instance()[targetId];
    /* the role of the target (+0x58); a missing target faults here, as the original does */
    game::roles::buildings::CBuildingSiteRole *const site = reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(ManagerOf(target));
    const uint8_t height = cell[0];
    uint8_t *const flag = flags + static_cast<uint32_t>(index);

    if (height != word2C && word2C != 0) {
        /* branch A: the height moves one step towards the word; the blocking heights of the neighbours */
        const bool above = static_cast<int32_t>(height) > static_cast<int32_t>(word2C);
        uint8_t *const northCell = cells + 4u * static_cast<uint32_t>(index - width);
        uint8_t *const southCell = cells + 4u * static_cast<uint32_t>(index + width);
        const int32_t blockNorth = above ? static_cast<int32_t>(height) + 7 : static_cast<int32_t>(height) - 5;
        const int32_t blockSouth = above ? static_cast<int32_t>(height) + 5 : static_cast<int32_t>(height) - 7;
        const bool blocked = static_cast<int32_t>(northCell[-4]) == blockNorth || static_cast<int32_t>(northCell[0]) == blockNorth ||
                             static_cast<int32_t>(southCell[0]) == blockSouth || static_cast<int32_t>(southCell[4]) == blockSouth;
        if (!blocked) {
            cell[0] = above ? static_cast<uint8_t>(height - 1) : static_cast<uint8_t>(height + 1);
            DiggerUpdateWorldPosition(x, y);
            site->field188 = site->field188 - 1;
            if (DiggerCanChangeGround(x, y, 0x1C)) {
                game::roles::buildings::CBuildingSiteRole::SetCellKindAndTile(x, y, 0x1C);
                DiggerUpdateWorldPosition(x, y);
            }
            return true;
        }
        /* path C: the blocked move clears the flag's 0x20 only */
        *flag = static_cast<uint8_t>(*flag & 0xDF);
    } else {
        /* branch B: the walk-table entry of the site's slot is cleared (the index arithmetic of LogicUpdate's state 16) */
        const uint32_t slot = static_cast<uint32_t>(site->gridSlot) + 30u * static_cast<uint32_t>(settler->Player());
        const int32_t tx = target->pos.X();
        const int32_t ty = target->pos.Y();
        uint32_t offset = slot * 1025u;
        offset += static_cast<uint32_t>(x - tx) << 5;
        offset -= static_cast<uint32_t>(ty);
        offset += static_cast<uint32_t>(y);
        *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(0x006E803Du + offset)) = 0;
        *flag = static_cast<uint8_t>(*flag & 0xEF);
        *flag = static_cast<uint8_t>(*flag & 0xDF);
    }
    /* paths B and C: the settler's walk step (thiscall with the settler; its answer is not used here) */
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x00447AB0)(this, settler);
    return false;
}

/* 0x4477A0 (thiscall, one argument: the settler; ret 4) */
void CDiggerRole::GetJob(game::simulation::ObjectBase *settler)
{
    if (state == DIGGER_STATE_GOAL_WALK) {
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;
    }
    if (state != DIGGER_STATE_FIND_CELL)
        return;

    uint8_t job = MovingOf(settler).task->record.frames;
    frames = job;
    if (!LevelSiteCell(settler))
        return;
    settler->RegisterForLogicUpdate(frames);
}

/* 0x447A10 (thiscall, one argument: the settler; ret 4). The list at +0x58 is circular: its sentinel is at +0x04 of the
   list head. */
void CDiggerRole::QueueStep(game::simulation::ObjectBase *settler)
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

/* 0x4477F0 (thiscall, one argument: the settler; ret 4) */
void CDiggerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    switch (state) {
    case DIGGER_STATE_WALK_START:
    case DIGGER_STATE_WALK_NEXT:
        MovingOf(settler).frame = 1;
        game::roles::ISettlerRole::WalkSettler(settler, targetPos, 0);
        state = DIGGER_STATE_GOAL_WALK;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;

    case DIGGER_STATE_FIND_CELL: {
        Byte2E() = 1;
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        void *manager = ManagerOf(target);
        int c1 = target->CellIndex();
        int size = (game::map::Landscape::Get().Size());
        int x1 = c1 % size;
        int y1 = c1 / size;
        int c2 = settler->CellIndex();
        int x2 = c2 % size;
        int y2 = c2 / size;
        int kind = (uint8_t)settler->Player();
        /* the manager's int at +0x180 is the base of the table rows: 30 per kind; the index is 1025 per row, then
           32 per column of the walk and the two cell rows (the arithmetic of the original, kept as it is) */
        int rows = static_cast<game::roles::buildings::CBuildingSiteRole *>(manager)->gridSlot + kind * 30;
        int index = rows * 1025 + (x2 - x1) * 32 + y2 - y1;
        Word2C() = DIGGER_CELL_TABLE[index];
        if (LevelSiteCell(settler)) {
            MovingOf(settler).action = game::EntityAction::InPlace;
            settler->RegisterForLogicUpdate(duration);
        }
        return;
    }

    case DIGGER_STATE_RELEASED:
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate(1);
        return;

    case DIGGER_STATE_GOAL: {
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        void *manager = ManagerOf(target);
        MovingOf(settler).action = game::EntityAction::InPlace;
        /* the manager's slot 19 gets the target and the settler's id (the call order of the original) */
        ((void (CC_THISCALL *)(void *, void *, unsigned))VFUNC(manager, 19))(manager, target, settler->id);
        GoalTable::Send(settler, settler->Race(), DIGGER_GOAL_WORD_CELL);
        return;
    }

    default:
        return;
    }
}

/* 0x447980 (thiscall, two arguments: the settler, the event; ret 8) */
void CDiggerRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    switch (ev->type) {
    case DIGGER_EVENT_OBJECT: {
        Byte2E() = 0;
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        if (target->HasNoFlag(ObjectFlags::Bit12))
            return;
        SetTarget(settler, target->pos);
        GoalTable::Send(settler, settler->Race(), DIGGER_GOAL_WORD_OBJECT);
        return;
    }

    case DIGGER_EVENT_CLEAR_A:
    case DIGGER_EVENT_CLEAR_B:
        ReleaseVirtual(settler, ev->flags);
        return;

    default:
        if (settler->HasFlag(ObjectFlags::OnUpdateList))
            return;
        settler->RegisterForLogicUpdate(1);
        return;
    }
}

/* 0x447A60 (thiscall, two arguments: the settler, the value; ret 8; returns the base release's result) */
uint8_t CDiggerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (targetId != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        void *manager = ManagerOf(target);
        if (((int (CC_THISCALL *)(void *))VFUNC(manager, 28))(manager) == 0)
            reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(manager)->DecrementCountersOf(settler->id);
    }
    Byte2E() = 0;
    return ReleaseBase(settler, value);
}

/* the word at +0x2C and the byte at +0x2E of the object (see the header) */
uint16_t &CDiggerRole::Word2C()
{
    return word2C;
}

uint8_t &CDiggerRole::Byte2E()
{
    return byte2E;
}

}
}
}

CC_THISCALL game::roles::settlers::CDiggerRole *S4R_CDiggerRole_Construct(game::roles::settlers::CDiggerRole *self)
{
    auto result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CDiggerRole *S4R_CDiggerRole_ScalarDeleting(game::roles::settlers::CDiggerRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDiggerRole_TypeId(game::roles::settlers::CDiggerRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDiggerRole_Kind(game::roles::settlers::CDiggerRole *self)
{
    auto result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDiggerRole_ReleaseWalk(game::roles::settlers::CDiggerRole *self, game::movement::CWalking *walk)
{
    self->ReleaseWalk(walk);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_ReleaseWalkAndClear(game::roles::settlers::CDiggerRole *self, game::movement::CWalking *walk)
{
    self->ReleaseWalkAndClear(walk);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CDiggerRole_CreateWalk(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDiggerRole_GetJob(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->GetJob(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_LogicUpdate(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_QueueStep(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDiggerRole_HandleEvent(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDiggerRole_Release(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler, int value)
{
    auto result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDiggerRole_Dump(game::roles::settlers::CDiggerRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x447D70 (thiscall, one argument: the settler; ret 4; answers al) */
CC_THISCALL uint8_t S4R_CDiggerRole_LevelSiteCell(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    const uint8_t r = self->LevelSiteCell(settler) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}
