/* CDiggerRole.cpp - CDiggerRole (CDiggerRole.hpp): 0x4475C0, 0x4475F0, 0x447600, 0x4475E0, 0x447740, 0x447750, 0x447770,
   0x4477A0, 0x4477F0, 0x447A10, 0x447980, 0x447A60, 0x4476D0 (the dump), 0x447D70 (LevelSiteCell, the cell check). Not rebuilt:
   the stream constructor (0x447630) and the base functions. The walk step 0x447AB0 is WalkStep. */
#include "game/buildings/CBuildingLists.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "engine/IGfxEngine.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/net/CNetGame.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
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
#include "game/CGameType.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/roles/IBuildingRole.hpp"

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

/* IGfxEngine::CanChangeGround of x, y and z; the engine is IGfxEngine::Current() */
bool DiggerCanChangeGround(int32_t x, int32_t y, int32_t z)
{
    return ::engine::IGfxEngine::Current()->CanChangeGround(x, y, z);
}

/* IGfxEngine::UpdateWorldPosition with x and y */
void DiggerUpdateWorldPosition(int32_t x, int32_t y)
{
    ::engine::IGfxEngine::Current()->UpdateWorldPosition(x, y);
}

}

/* 0x4476D0 (thiscall, one argument: the stream; ret 4). The base dump runs first; then the three fields, each as
   ' ' value ' ': 1 (unsigned literal), the word +0x2C (16 bits), the byte +0x2E (int). */
void CDiggerRole::Dump(io::stream::TextWriter &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<uint16_t>(TargetHeight()) << ' ';
    stream << ' ' << static_cast<int>(Byte2E()) << ' ';
}

/* 0x4475C0 (thiscall, no arguments; ret 0; returns this) */
CDiggerRole *CDiggerRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    TargetHeight() = 0;
    Byte2E() = 0;
    return this;
}

/* 0x447600 (thiscall, one argument: the flags; ret 4; returns this). The base destructor 0x447620 only sets the vtable. */
CDiggerRole *CDiggerRole::ScalarDeleting(unsigned flags)
{
    this->CDiggerRole::~CDiggerRole();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x4475F0 (thiscall, no arguments; ret 0) */
int CDiggerRole::TypeId()
{
    return CDiggerRole::GlobalTypeId();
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
   written, UpdateWorldPosition (x, y), the site's cellsToLevel (+0x188) drops by one, CanChangeGround (x, y, 0x1C) and, when it allows,
   SetCellKindAndTile (x, y, 0x1C) and UpdateWorldPosition again; the answer is true (the D path).
   Branch B (word zero or equal to the height): the walk-table entry of the site's slot (the site's gridSlot at +0x180 plus 30 times the
   settler's player; the index is slot * 1025 + (x - tx) * 32 + (y - ty), tx and ty the target's cell) is cleared, then the flag byte at
   (x, y) of 0x681CF0 loses 0x10 and 0x20. Path C: the flag byte loses 0x20 only. Paths B and C end with the walk step 0x447AB0 (thiscall,
   the settler; its answer is not used) and answer false. The index arithmetic is the one of LogicUpdate's state 16 (above). */
bool CDiggerRole::LevelSiteCell(game::simulation::ObjectBase *settler)
{
    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *const cells = game::map::Landscape::Get().Bytes();
    uint8_t *const flags = game::map::Landscape::Get().CellFlags();
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();
    const int32_t index = width * y + x;
    uint8_t *const cell = cells + 4u * static_cast<uint32_t>(index);
    const uint32_t targetHeight = TargetHeight();
    game::simulation::ObjectBase *const target = CObjectList::Instance()[targetId];
    /* the role of the target (+0x58); a missing target faults here, as the original does */
    game::roles::buildings::CBuildingSiteRole *const site = reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(ManagerOf(target));
    const uint8_t height = cell[0];
    uint8_t *const flag = flags + static_cast<uint32_t>(index);

    if (height != targetHeight && targetHeight != 0) {
        /* branch A: the height moves one step towards the target height; the blocking heights of the neighbours */
        const bool above = static_cast<int32_t>(height) > static_cast<int32_t>(targetHeight);
        uint8_t *const northCell = cells + 4u * static_cast<uint32_t>(index - width);
        uint8_t *const southCell = cells + 4u * static_cast<uint32_t>(index + width);
        const int32_t blockNorth = above ? static_cast<int32_t>(height) + 7 : static_cast<int32_t>(height) - 5;
        const int32_t blockSouth = above ? static_cast<int32_t>(height) + 5 : static_cast<int32_t>(height) - 7;
        const bool blocked = static_cast<int32_t>(northCell[-4]) == blockNorth || static_cast<int32_t>(northCell[0]) == blockNorth ||
                             static_cast<int32_t>(southCell[0]) == blockSouth || static_cast<int32_t>(southCell[4]) == blockSouth;
        if (!blocked) {
            cell[0] = above ? static_cast<uint8_t>(height - 1) : static_cast<uint8_t>(height + 1);
            DiggerUpdateWorldPosition(x, y);
            site->cellsToLevel = site->cellsToLevel - 1;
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
        const int32_t targetCellX = target->pos.X();
        const int32_t targetCellY = target->pos.Y();
        uint32_t offset = static_cast<uint32_t>(x - targetCellX) << 5;
        offset -= static_cast<uint32_t>(targetCellY);
        offset += static_cast<uint32_t>(y);
        /* relative to the site's cell of the grid, targetHeight[15][15]; not range checked */
        uint8_t *const centre = &game::buildings::CBuildingLists::SiteGrid(static_cast<int32_t>(slot)).targetHeight[15][15];
        centre[static_cast<int32_t>(offset)] = 0;
        *flag = static_cast<uint8_t>(*flag & 0xEF);
        *flag = static_cast<uint8_t>(*flag & 0xDF);
    }
    /* paths B and C: the settler's walk step (thiscall with the settler; its answer is not used here) */
    WalkStep(settler);
    return false;
}

/* 0x447AB0 (thiscall, one argument: the settler; ret 4; no result: the callers do not read eax). The walk step of the digger toward a
   free cell of the site of its target (the name is a guess from the use). The target building B (targetId) gives its position
   (+0x18: x in the low word, y in the high word) and its site role (+0x58, CBuildingSiteRole; gridSlot at +0x180, diggersOnSite at
   +0x18D). The settler's player (high nibble of +0x20) gives slot = gridSlot + 30 * player; the grid of the site is 1025 bytes at
   0x6E7E4E + slot * 1025, indexed by 32 * col + row.
   Two draws of the game's generator (CGameType::NextRandom) start the walk: col = ((seed >> 16) * 31) >> 16 from the first draw and
   row from the second. Up to 962 steps (the counter goes from 1 to 962): each step adds 13 to col; when col reaches 31 it goes down
   by 31 and row goes up by one (a row of 31 wraps to 0). The candidate cell is (x0 + col - 15, y0 + row - 15) with (x0, y0) the
   position of B. A candidate is a hit when its grid byte g is not zero, its ground byte (the 4-byte cells at 0x6829A0, byte 0) b is
   not g, its flag byte (0x681CF0) has no 0x20 and its neighbours do not clash: with g below b, the north-west and north cells must
   not be b + 7 and the south and south-east cells not b + 5; otherwise b - 5 for the first pair and b - 7 for the second. The
   neighbours are the cells at -1, 0 of the row above (y - 1) and at 0, +1 of the row below (y + 1) (width 0x6829A8).
   A hit within the counter limit of 961 sets the flag 0x20 of the cell, calls the position setter (ISettlerRole::SetTargetPos with
   the settler, x, y), stores the grid byte (read again with the slot of now) in the word at +0x2C and calls virtual slot 9 of this
   with the settler. Otherwise, after the counter passes 961: when the site's diggersOnSite is 1, ClearGridSlot runs with the player; then
   virtual slot 16 of this with (the settler, -1). A hit after the limit takes the second path (as the original). */
void CDiggerRole::WalkStep(game::simulation::ObjectBase *settler)
{
    const uint32_t firstDraw = game::CGameType::Current()->NextRandom();
    const uint32_t secondDraw = game::CGameType::Current()->NextRandom();
    uint32_t col = ((firstDraw >> 16) * 31u) >> 16;
    uint32_t row = ((secondDraw >> 16) * 31u) >> 16;

    game::simulation::ObjectBase *const building = CObjectList::Instance()[targetId];
    game::roles::buildings::CBuildingSiteRole *const site = reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(ManagerOf(building));
    const uint32_t buildingPosition = static_cast<uint32_t>(static_cast<int>(building->pos));
    const int32_t x0 = static_cast<int32_t>(buildingPosition & 0xFFFFu);
    const int32_t y0 = static_cast<int32_t>(buildingPosition) >> 16;
    const uint32_t player = static_cast<uint32_t>(settler->Player());
    const uint32_t slot = static_cast<uint32_t>(site->gridSlot) + 30u * player;

    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *const cells = game::map::Landscape::Get().Bytes();
    uint8_t *const flags = game::map::Landscape::Get().CellFlags();

    uint32_t counter = 0;
    for (;;) {
        counter++;
        col += 13;
        if (col >= 31) {
            col -= 31;
            row++;
            if (row >= 31)
                row = 0;
        }
        const uint8_t wantedHeight = game::buildings::CBuildingLists::SiteGrid(static_cast<int32_t>(slot)).targetHeight[col][row];
        bool hit = false;
        int32_t hitX = 0;
        int32_t hitY = 0;
        if (wantedHeight != 0) {
            hitX = static_cast<int32_t>(col) + x0 - 15;
            hitY = y0 + static_cast<int32_t>(row) - 15;
            const int32_t groundHeight = cells[4 * (width * hitY + hitX)];
            const int32_t wantedHeightWide = wantedHeight;
            if (wantedHeightWide != groundHeight && (flags[width * hitY + hitX] & 0x20) == 0) {
                const int32_t north = width * (hitY - 1) + hitX;
                const int32_t south = width * (hitY + 1) + hitX;
                const auto cellAt = [&](int32_t index) -> int32_t { return cells[4 * index]; };
                bool clash;
                if (wantedHeightWide < groundHeight) {
                    clash = cellAt(north - 1) == groundHeight + 7 || cellAt(north) == groundHeight + 7 ||
                            cellAt(south) == groundHeight + 5 || cellAt(south + 1) == groundHeight + 5;
                } else {
                    clash = cellAt(north - 1) == groundHeight - 5 || cellAt(north) == groundHeight - 5 ||
                            cellAt(south) == groundHeight - 7 || cellAt(south + 1) == groundHeight - 7;
                }
                hit = !clash;
            }
        }
        if (hit && counter <= 961) {
            flags[width * hitY + hitX] = static_cast<uint8_t>(flags[width * hitY + hitX] | 0x20);
            SetTargetPos(settler, hitX, hitY);
            const uint32_t slotNow = static_cast<uint32_t>(site->gridSlot) + 30u * static_cast<uint32_t>(settler->Player());
            TargetHeight() = static_cast<uint16_t>(game::buildings::CBuildingLists::SiteGrid(static_cast<int32_t>(slotNow)).targetHeight[col][row]);
            ReleaseStep(settler);
            return;
        }
        if (counter > 961)
            break;
    }

    if (site->diggersOnSite == 1)
        site->ClearGridSlot(static_cast<int32_t>(player));
    ReleaseVirtual(settler, -1);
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
        int targetCellIndex = target->CellIndex();
        int width = (game::map::Landscape::Get().Size());
        int targetX = targetCellIndex % width;
        int targetY = targetCellIndex / width;
        int settlerCellIndex = settler->CellIndex();
        int settlerX = settlerCellIndex % width;
        int settlerY = settlerCellIndex / width;
        int kind = (uint8_t)settler->Player();
        /* the site's grid is its gridSlot + 30 per player; the cell is taken relative to the grid's targetHeight[15][15]
           (32 per column), not range checked */
        int walkTableSlot = static_cast<game::roles::buildings::CBuildingSiteRole *>(manager)->gridSlot + kind * 30;
        int cellFromCentre = (settlerX - targetX) * 32 + settlerY - targetY;
        const uint8_t *const centre = &game::buildings::CBuildingLists::SiteGrid(walkTableSlot).targetHeight[15][15];
        TargetHeight() = centre[cellFromCentre];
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
        static_cast<game::roles::IBuildingRole *>(manager)->VirtualSlot19(target, settler->id);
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
        if (target->HasNoFlag(ObjectFlags::Working))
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
        if (static_cast<game::roles::IBuildingRole *>(manager)->RoleKind() == 0)
            reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(manager)->DecrementCountersOf(settler->id);
    }
    Byte2E() = 0;
    return ReleaseBase(settler, value);
}

/* the word at +0x2C and the byte at +0x2E of the object (see the header) */
uint16_t &CDiggerRole::TargetHeight()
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
    auto result = (::new (self) game::roles::settlers::CDiggerRole(game::roles::ISettlerRole::Created{}));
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

/* 0x447630 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the vtable 0x5C6BBC, the version (must be 1),
   the word at +0x2C and the byte at +0x2E (the byte is read as a short and keeps the low byte). */
game::roles::settlers::CDiggerRole *game::roles::settlers::CDiggerRole::ConstructForLoad(io::stream::TextReader &stream)
{
    ISettlerRole::Load(stream);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (&TargetHeight());
    short raw = 0;
    stream >> (&raw);
    Byte2E() = static_cast<uint8_t>(raw);
    return this;
}

game::roles::settlers::CDiggerRole *CC_THISCALL S4R_CDiggerRole_ConstructForLoad(game::roles::settlers::CDiggerRole *self, void *stream)
{
    game::roles::settlers::CDiggerRole *const result = (::new (self) game::roles::settlers::CDiggerRole)->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CDiggerRole_Dump(game::roles::settlers::CDiggerRole *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x447D70 (thiscall, one argument: the settler; ret 4; answers al) */
CC_THISCALL uint8_t S4R_CDiggerRole_LevelSiteCell(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    const uint8_t r = self->LevelSiteCell(settler) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x447AB0: thunk to CDiggerRole::WalkStep (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_CDiggerRole_WalkStep(game::roles::settlers::CDiggerRole *self, game::simulation::ObjectBase *settler)
{
    self->WalkStep(settler);
    S4R_NO_TAIL_JUMP();
}
