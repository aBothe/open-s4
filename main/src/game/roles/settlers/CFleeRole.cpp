/**
 * @file CFleeRole.cpp
 * @brief CFleeRole
 * @details
 *   `src/game/roles/settlers/CFleeRole.cpp` (the constructor, with `CFleeRole.hpp`)
 *   `CFleeRole::Construct` (0x449C20, fastcall): the base constructor 0x4586C0 (`ISettlerRole::Construct`), then the flee vtable 0x5C7000 at +0. Checked: checkrets 0 mismatches (2116 hooks); romans1 seed trace identical with the constructor skipped and on (7 of 7). Not reached by romans1.
 */

/* CFleeRole.cpp - CFleeRole (CFleeRole.hpp): 0x44A0C0 (QueueStep, slot 9), 0x44A090 (LogicStep, slot 10), 0x44A0F0
   (HandleEvent, slot 14), 0x449D60 (Begin, slot 11), 0x449DA0 (CreateTask, slot 5), 0x449C70 (ScalarDelete, slot 2),
   0x449D50 (WalkRegister, slot 3), 0x449C60 (Slot0Value, slot 0), 0x44A0E0 (Slot15), 0x44A0D0 (Release, slot 16),
   0x449D20 (Dump, slot 1) */
#include "game/movement/WalkTables.hpp"
#include "msvc6.h"
#include "game/roles/ISettlerRole.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CFleeRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/objects/CSettler.hpp"
#include "game/CGameType.hpp"
#include "util/CRandom.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::ObjectFlags;

/* original functions still called (their calling convention and stack cleanup as in the disassembly) */

#define FLEE_STATE_LOGIC_END   0x11   /* the state whose logic step clears the settler's byte +0x46 */

namespace game {
namespace roles {
namespace settlers {

/* 0x449C60 (thiscall, no arguments; ret 0) */
uint32_t CFleeRole::Slot0Value() const
{
    return game::roles::settlers::CFleeRole::GlobalSlot0Value();
}

/* 0x449C70 (thiscall, one argument: the flags; ret 4): the base destructor (0x449C90) only writes the ISettlerRole vtable */
CFleeRole *CFleeRole::ScalarDelete(unsigned flags)
{
    this->CFleeRole::~CFleeRole();
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x449D50 (thiscall, one argument; ret 4) */
void CFleeRole::WalkRegister(void *arg)
{
    reinterpret_cast<game::movement::CWalking *>(arg)->Reregister();
}

/* 0x449DA0 (thiscall, one argument: the settler; ret 4) */
void *CFleeRole::CreateTask(game::simulation::ObjectBase *settler)
{
    int kind = settler->Player();
    game::movement::CWalking *task = S4R_CWalking_Create(0, kind);
    task->CallSetPosition(-1, 0);
    return task;
}

/* 0x449D60 (thiscall, one argument: the settler; ret 4) */
void CFleeRole::Begin(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
    CreateTask(settler);
    game::roles::GoalTable::SendOwnGoal(settler);
    settler->RegisterForLogicUpdate(1);
    duration = 1;
}

/* 0x44A0C0 (thiscall, one argument: the settler; ret 4): the step after a release is the logic step (slot 10) */
void CFleeRole::QueueStep(game::simulation::ObjectBase *settler)
{
    LogicStep(settler);
}

/* 0x44A090 (thiscall, one argument: the settler; ret 4) */
void CFleeRole::LogicStep(game::simulation::ObjectBase *settler)
{
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);
    if (state == FLEE_STATE_LOGIC_END)
        MovingOf(settler).action = game::EntityAction::None;
}

/* 0x449D20 (thiscall, one argument: the stream; ret 4). The base dump runs first, then ' ', 1 (unsigned), ' '. */
void CFleeRole::Dump(io::stream::TextWriter &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 1u << ' ';
}

/* 0x44A0F0 (thiscall, two arguments: the settler, the event; ret 8) */
void CFleeRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    (void)ev;
    if (settler->HasNoFlag(ObjectFlags::EventHandled))
        settler->RegisterForLogicUpdate(1);
}

/* 0x51E100 (cdecl, three arguments: the player, the x and the y pointers; ret 0; bool in al). The start tile comes from
   TileIds, its sector is the search's sector (0 gives false); the candidates come from TerritoryIndex. The tile of a
   candidate must have the start sector and the player as owner. Note: the start cell reads TileIds but the candidates
   read TerritoryIndex, as the original does. */
bool CFleeRole::FindCellNearSector(int player, int32_t *x, int32_t *y)
{
    const int width = game::map::Landscape::Get().Size();
    const int32_t x0 = *x;
    const int32_t y0 = *y;
    const uint16_t startTile = game::map::Landscape::Get().TileIds()[y0 * width + x0];
    const uint16_t startSector = game::map::TileRecord::At(startTile).Sector();
    if (startSector == 0)
        return false;
    const uint16_t limit = game::roles::settlers::CFleeRole::SectorSearchLimit();
    const int8_t *pairs = game::movement::WalkTables::Spiral();
    for (int i = 0; i <= static_cast<int>(limit); ++i) {
        const int32_t xn = x0 + pairs[4 * i];
        const int32_t yn = y0 + pairs[4 * i + 1];
        if (static_cast<uint32_t>(xn) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(yn) >= static_cast<uint32_t>(width))
            continue;
        const uint16_t tile = game::map::Landscape::Get().TerritoryIndex()[yn * width + xn];
        const game::map::TileRecord &record = game::map::TileRecord::At(tile);
        if (record.Sector() == startSector && record.OwningPlayer() == static_cast<uint32_t>(player)) {
            *x = xn;
            *y = yn;
            return true;
        }
    }
    return false;
}

/* 0x449DD0 (thiscall, one argument: the settler; ret 4; virtual slot 6). The EH frame of the original (FuncInfo 0x60F8A0 has no
   try block; its one unwind action only runs while unwinding) is not reproduced. The normal path destroys no local.
   The settler's cell (x = low word, y = high word of its position) gives the tile record; the owner nibble of the record is
   compared with the settler's player (the high nibble of its race byte).
   Same owner: the sector of the record gets AddToWord24(type, 1), CSettlers::CreateRole(race, type) makes the flee role,
   the settler gets it (AssignFleeRole with the owned flag), its slot 0x68 runs (no arguments), then, when the settler's
   flag 0x40 is clear, the sector gets Push(type, id), and GoalTable::SendOwnGoal runs.
   Other owner: the role's byte +5 becomes 0x459880(settler) (not rebuilt, called by address). When that value has no bit of
   0x70, the settler is registered for logic with 1 (when the bit 0x08 of the value is set) or 9. Otherwise the role's byte +6 must be below 5 (signed),
   and the search starts: 0x51E100(player, &x, &y) (not rebuilt, cdecl) may find a cell by itself; else up to 64 draws of
   the game's random generator (index = (draw - 0x80) & 0xFF into the signed (dx, dy) pairs at 0x66E6EC) look for a cell
   of the same sector as the settler's own cell (the low word of the record). The walk goes to the cell with flag 0x2000
   when it came from the draws, 0 when 0x51E100 found it; the walk byte +0x24 is 1, the action is Walk, the logic is
   registered with 1 and the role's byte +6 goes up by one. Without a cell, CMapObjectMgr::ReleaseId(id). */
void CFleeRole::FleeSearch(game::simulation::ObjectBase *settler)
{
    const int width = game::map::Landscape::Get().Size();
    const uint32_t rawPos = static_cast<uint32_t>(static_cast<int>(settler->pos));
    const int32_t x0 = static_cast<int32_t>(rawPos & 0xFFFFu);
    const int32_t y0 = static_cast<int32_t>(rawPos) >> 16;
    const int startCell = y0 * width + x0;
    const uint16_t startTile = game::map::Landscape::Get().TerritoryIndex()[startCell];
    const game::map::TileRecord &startRecord = game::map::TileRecord::At(startTile);
    const unsigned player = settler->Player();
    const int type = static_cast<int>(settler->type);

    if (startRecord.OwningPlayer() == player) {
        game::ecosector::CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[startRecord.EcoSector()];
        sector->AddToWord24(type, 1);
        void *role = game::simulation::CSettlers::CreateRole(static_cast<int>(settler->Race()), type);
        const uint8_t owns = role != nullptr ? 1 : 0;
        MovingOf(settler).CallClearEvents();
        reinterpret_cast<game::simulation::CSettler *>(settler)->AssignFleeRole(owns, static_cast<game::roles::ISettlerRole *>(role));
        if (settler->HasNoFlag(ObjectFlags::InCellList)) {
            sector->Push(type, settler->id);
        }
        game::roles::GoalTable::SendOwnGoal(settler);
        return;
    }

    /* other owner: 0x459880 (ISettlerRole method, not rebuilt, called by address) gives the byte +5 */
    const uint8_t goalCheckResult = static_cast<uint8_t>(game::roles::ISettlerRole::SettlerGoalCheck(static_cast<game::simulation::ObjectBase *>(settler)));
    goalFlags = static_cast<int8_t>(goalCheckResult);
    if ((goalCheckResult & 0x70) == 0) {
        settler->RegisterForLogicUpdate((goalCheckResult & 8) != 0 ? 1 : 9);
        return;
    }

    if (duration >= 5) {
        game::simulation::CMapObjectMgr::ReleaseId(static_cast<int>(settler->id));
        return;
    }

    int32_t outX = x0;
    int32_t outY = y0;
    uint32_t walkFlag = 0;
    const bool found = FindCellNearSector(static_cast<int>(player), &outX, &outY);
    if (!found) {
        const uint16_t startSector = startRecord.Sector();
        const int8_t *pairs = game::movement::WalkTables::Spiral();
        const int32_t y = y0;
        const int32_t x = x0;
        bool hit = false;
        for (int i = 0; i < 0x40; ++i) {
            const uint32_t draw = game::CGameType::Running().random.Next();
            const uint32_t index = (draw - 0x80u) & 0xFFu;
            const int32_t xn = x + pairs[4 * index];
            const int32_t yn = y + pairs[4 * index + 1];
            const bool inX = static_cast<uint32_t>(xn) < static_cast<uint32_t>(width);
            const bool inY = static_cast<uint32_t>(yn) < static_cast<uint32_t>(width);
            if (inX && inY) {
                const uint16_t tile = game::map::Landscape::Get().TileIds()[yn * width + xn];
                if (game::map::TileRecord::At(tile).Sector() == startSector) {
                    outX = xn;
                    outY = yn;
                    walkFlag = 0x2000u;     /* 0x44A018: the bl flag was 1, so the 0x2000 bit */
                    hit = true;
                    break;
                }
            }
        }
        if (!hit) {
            game::simulation::CMapObjectMgr::ReleaseId(static_cast<int>(settler->id));
            return;
        }
    }

    /* 0x44A020: the walk. The position is (y << 16) + x. */
    const int pos = static_cast<int>((static_cast<uint32_t>(outY) << 16) + static_cast<uint32_t>(outX));
    MovingOf(settler).frame = 1;
    game::roles::ISettlerRole::WalkSettler(settler, pos, static_cast<int>(walkFlag));
    MovingOf(settler).action = game::EntityAction::Walk;
    settler->RegisterForLogicUpdate(1);
    duration = static_cast<int8_t>(duration + 1);
}

}
}
}

CC_THISCALL int S4R_CFleeRole_RoleId(game::roles::settlers::CFleeRole *self)
{
    return self->RoleId();
}

CC_THISCALL void S4R_CFleeRole_Stub7(game::roles::settlers::CFleeRole *self, void *arg)
{
    self->Stub7(arg);
}

CC_THISCALL void S4R_CFleeRole_Stub8(game::roles::settlers::CFleeRole *self, void *arg)
{
    self->Stub8(arg);
}

CC_THISCALL uint32_t S4R_CFleeRole_Slot0Value(game::roles::settlers::CFleeRole *self)
{
    return self->Slot0Value();
}

CC_THISCALL game::roles::settlers::CFleeRole *S4R_CFleeRole_ScalarDelete(game::roles::settlers::CFleeRole *self, unsigned flags)
{
    return self->ScalarDelete(flags);
}

CC_THISCALL void S4R_CFleeRole_WalkRegister(game::roles::settlers::CFleeRole *self, void *arg)
{
    self->WalkRegister(arg);
}

CC_THISCALL void *S4R_CFleeRole_CreateTask(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    return self->CreateTask(settler);
}

CC_THISCALL void S4R_CFleeRole_Begin(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    self->Begin(settler);
}

CC_THISCALL void S4R_CFleeRole_QueueStep(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL void S4R_CFleeRole_LogicStep(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
}

CC_THISCALL void S4R_CFleeRole_HandleEvent(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}

CC_THISCALL bool S4R_CFleeRole_Slot15(game::roles::settlers::CFleeRole *self, void *arg)
{
    return self->Slot15(arg);
}

CC_THISCALL void S4R_CFleeRole_Dump(game::roles::settlers::CFleeRole *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

bool CC_CDECL S4R_CFleeRole_FindCellNearSector(int player, int32_t *x, int32_t *y)
{
    return game::roles::settlers::CFleeRole::FindCellNearSector(player, x, y);
}

CC_THISCALL void S4R_CFleeRole_FleeSearch(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler)
{
    self->FleeSearch(settler);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

CC_THISCALL bool S4R_CFleeRole_Release(game::roles::settlers::CFleeRole *self, game::simulation::ObjectBase *settler, int value)
{
    return self->Release(settler, value);
}

namespace game::roles::settlers {

/* 0x449C20 (fastcall, this in ecx; ret 0; returns this): the base constructor, then the flee role's vtable (0x5C7000) at +0 */
CFleeRole *CFleeRole::Construct()
{
    ISettlerRole::Construct();
    return this;
}

}

game::roles::settlers::CFleeRole *CC_THISCALL S4R_CFleeRole_Construct(game::roles::settlers::CFleeRole *self)
{
    return (::new (self) game::roles::settlers::CFleeRole(game::roles::ISettlerRole::Created{}));
}

/* 0x449CA0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710) runs first;
   its unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the vtable 0x5C7000 and the version (must be 1). */
game::roles::settlers::CFleeRole *game::roles::settlers::CFleeRole::ConstructForLoad(io::stream::TextReader &stream)
{
    ISettlerRole::Load(stream);


    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    return this;
}

game::roles::settlers::CFleeRole *CC_THISCALL S4R_CFleeRole_ConstructForLoad(game::roles::settlers::CFleeRole *self, void *stream)
{
    game::roles::settlers::CFleeRole *result = (::new (self) game::roles::settlers::CFleeRole)->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
