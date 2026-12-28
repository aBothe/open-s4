/**
 * @file CLogic.cpp
 * @brief CLogic
 * @details
 *   CLogic (object at *0xA32A28): the logic step of a game tick
 */

/*
 * CLogic.cpp - CLogic (object at *0xA32A28): the logic step of a game tick
 *
 * CLogic::Update (0x4B2860) is called by CGameRun::Run (CGameRun.cpp) once per tick. It drives the
 * selection, the map objects, the periodic statistics and eco-sector work, the spreading of the
 * per-cell level over the map, the mouse cursor shape and the ambient sound. The managers it calls
 * (selection 0x4AAA80, eco sectors, statistics, the object lists behind the virtual calls) are still
 * original. Everything here is part of the synchronised simulation, so the random numbers are drawn
 * exactly as the original draws them.
 */
#include "engine/ExeImage.hpp"
#include "game/cheats/PlayerManacopters.hpp"
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "msvc6_vector.h"
#include "engine/IGfxEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "game/simulation/CLogic.hpp"
#include "CFutureEvents.hpp"
#include "game/CEffects.hpp"
#include "util/ProfileTimer.hpp"
#include "UnwindGuard.hpp"
#include "game/CGameType.hpp"
#include "game/CGameClock.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/info/CGoodsStatisticInfo.hpp"
#include "game/map/MapCells.hpp"
#include "game/states/CStateGame.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/simulation/RemoveFromOwnerBucket.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "CInputProcessor.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/ecosector/SectorTables.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/statistics/CStatisticArchive.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/CPlayerManager.hpp"
#include "engine/CellKind.hpp"
#include "config/CConfigManager.hpp"

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;
using game::CGameType;
using game::statistics::CStatistic;
using game::simulation::CLogic;

/* ------------------------------------------------------------------------ */
/* game data                                                                 */
/* ------------------------------------------------------------------------ */


/* the selection (object at 0x794B98): +0x50 mode; the std::vector<uint16_t> of object ids is the msvc6::Vector at 0x794C08
   (allocator +0, first +4, last +8, end +0xC: the original loads 0x794C08 as the vector's this pointer) */

/* the map: size x size cells */

#define LG_INT(off)  (*(int *)((char *)this + (off)))
#define LG_BYTE(off) (*(uint8_t *)((char *)this + (off)))

/* the game's random generator: seed = seed * 0x6C078965 + 1, counter + 1 */
static unsigned NextRandom()
{
    return CGameType::Current()->NextRandom();
}

/* ------------------------------------------------------------------------ */
/* the neighbour cells (hexagonal: directions 0..5)                          */
/* ------------------------------------------------------------------------ */

/* 0x4B2980 */
int CC_CDECL S4R_NeighbourX(int x, int dir)
{
    if (dir == 0 || dir == 1)
        x++;
    if (dir == 3 || dir == 4)
        x--;
    return x;
}

/* 0x4B29B0 */
int CC_CDECL S4R_NeighbourY(int y, int dir)
{
    if (dir == 1 || dir == 2)
        y++;
    if (dir == 4 || dir == 5)
        y--;
    return y;
}

/* 0x4B29E0: a random direction 0..5 (bits 16-23 of the new seed) */
int CC_CDECL S4R_RandomDirection() { return (int)((NextRandom() >> 16 & 0xFF) % 6); }

/* ------------------------------------------------------------------------ */
/* CLogic                                                                    */
/* ------------------------------------------------------------------------ */

/* 0x4B2DE0: every tick size*size/2000 cells are visited, 13 cells apart, line by line. A cell with a
   level passes one level to a random neighbour that also has a level and is of ground type 0..8;
   then the cell may lose its word value and gets the call 0x40FCC0, both by chance */
void CLogic::SpreadLevels()
{
    int size = game::map::Landscape::Get().Size();
    int n    = size * size / 2000;
    for (; n > 0; n--) {
        LG_INT(0x28) += 13;
        if (LG_INT(0x28) >= size) {
            LG_INT(0x28) -= size;
            LG_INT(0x2C)++;
            if (LG_INT(0x2C) >= size)
                LG_INT(0x2C) -= size;
        }
        int cell = LG_INT(0x2C) * game::map::Landscape::Get().Size() + LG_INT(0x28);
        game::map::Landscape::UpdateCellGroundDown(cell);
        uint8_t level = game::map::Landscape::Get().LevelBytes()[cell];
        if (!(level & 0xF0) && (level & 0x0F) > 0) {
            int dir = S4R_RandomDirection();
            int nx  = S4R_NeighbourX(LG_INT(0x28), dir);
            int ny  = S4R_NeighbourY(LG_INT(0x2C), dir);
            int w   = game::map::Landscape::Get().Size();
            int nb  = ny * w + nx;
            if ((unsigned)ny < (unsigned)w && (unsigned)nx < (unsigned)w && !engine::IsLandKind(game::map::Landscape::Get().KindAt(nb))) {
                uint8_t other = game::map::Landscape::Get().LevelBytes()[nb];
                if (!(other & 0xF0) && (other & 0x0F) > 0) {
                    game::map::Landscape::Get().LevelBytes()[nb]   = (uint8_t)((other & 0x0F) + 1);
                    uint8_t own      = game::map::Landscape::Get().LevelBytes()[cell];
                    game::map::Landscape::Get().LevelBytes()[cell] = (uint8_t)(((own & 0xF0) ? 0 : (own & 0x0F)) - 1);
                }
            }
        }
        unsigned r = NextRandom() >> 16;
        if (r < 0x11EB && map::S4R_CellObjectInRange(cell))
            ::game::map::Landscape::Get().ObjectStore()[cell] = 0;
        if (r < 0x1EB8)
            CDecoObjects::Instance().UpdateCell(cell, 0);
    }
}

/* set the cursor shape unless it already is */
static void ShowCursorShape(engine::CursorShape shape)
{
    if (engine::IGfxEngine::Current()->GetCursorShape() != shape)
        engine::IGfxEngine::Current()->SetCursorShape(true, shape);
}

/* 0x4B2A20: the cursor shape for the selection mode and the first selected object */
void CLogic::UpdateCursor()
{
    if (!S4R_CStateGame_ClockRunning(reinterpret_cast<game::states::game::CStateGame *>(reinterpret_cast<char * &>(game::states::game::CStateGame::Current()))))
        return;
    const game::SelectionMode mode = game::CInputProcessor::Instance().selectionMode;
    if (mode == game::SelectionMode::PlaceBuilding || mode == game::SelectionMode::PlaceBuildingScan
        || mode == game::SelectionMode::PlaceBuildingRescan)
        return;
    if (mode == game::SelectionMode::WorkingArea) {
        ShowCursorShape(engine::CursorShape::WorkingArea);
        return;
    }
    if (mode == game::SelectionMode::MoveWithModifier8) {
        ShowCursorShape(engine::CursorShape::Patrol);
        return;
    }
    if (mode == game::SelectionMode::PickCameraTarget) {
        ShowCursorShape(engine::CursorShape::CameraTarget);
        return;
    }
    uint16_t *first = game::CInputProcessor::Instance().selectedIds.first;
    if (!first || ((char *)game::CInputProcessor::Instance().selectedIds.last - (char *)first) / 2 == 0) {
        /* nothing selected: the normal cursor, unless the trade destination or waypoint pointer is shown */
        engine::CursorShape shape = engine::IGfxEngine::Current()->GetCursorShape();
        if (shape == engine::CursorShape::TradeDestination || shape == engine::CursorShape::Waypoint)
            return;
        if (engine::IGfxEngine::Current()->GetCursorShape() != engine::CursorShape::Arrow)
            engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        return;
    }
    ObjectBase *obj = CObjectList::Instance()[*first];
    if (!obj) {
        if (engine::IGfxEngine::Current()->GetCursorShape() != engine::CursorShape::Arrow)
            engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        return;
    }
    uint8_t keys  = static_cast<uint8_t>(CLogic::ModifierKeys());
    bool    alt   = (keys & 0x10) != 0;
    engine::CursorShape shape = engine::CursorShape::Arrow;
    if (obj->kind == ObjectKind::Settler) {
        /* a settler: the cursor of its job; with flag 0x10 (Alt) always the walking pointer */
        switch (obj->settlerKind) {
        case SettlerKind::Pioneer: shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Pioneer; break;
        case SettlerKind::Geologist: shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Geologist; break;
        case SettlerKind::Thief: shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Thief; break;
        case SettlerKind::Priest: shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Priest; break;
        case SettlerKind::Saboteur: shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Saboteur; break;
        case SettlerKind::Gardener: shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Gardener; break;
        case SettlerKind::Donkey:
        case SettlerKind::Carrier: shape = engine::CursorShape::Arrow; break;
        default:
            if (alt)
                shape = engine::CursorShape::Walk;
            else if (keys & 4)
                shape = engine::CursorShape::Waypoint;
            else
                shape = (keys & 8) ? engine::CursorShape::Patrol : engine::CursorShape::Sword;
            break;
        }
        ShowCursorShape(shape);
        return;
    }
    /* another object: the cursor of the object it refers to (+8) if that is of kind 2 or 4 */
    if (ObjectBase *target = CObjectList::Instance()[obj->id]) {
        if (target->kind == ObjectKind::VehicleAlt || target->kind == ObjectKind::Vehicle) {
            if (target->HasFlag(ObjectFlags::SelectableAux))
                return;
            if (target->FlagClass() == game::simulation::ObjectClass::WarMachine || target->FlagClass() == game::simulation::ObjectClass::Warship
                || target->FlagClass() == game::simulation::ObjectClass::TransportShip)
                shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Sword;
            else
                shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Cart;
#if S4R_PLAYER_MANACOPTERS
        } else if (game::cheats::PlayerManacopters::IsPlayerManacopter(*target)) {
            shape = alt ? engine::CursorShape::Walk : engine::CursorShape::Sword; /* not in the original: the ferry ship's cursor */
#endif
        }
    }
    const engine::CursorShape now = engine::IGfxEngine::Current()->GetCursorShape();
    if (now == engine::CursorShape::TradeDestination || now == engine::CursorShape::Waypoint)
        return;
    ShowCursorShape(shape);
}

/* 0x4B2D00: the music playlist (CSoundManager.cpp: 0 SETTLE, 1 FIGHT, 3 DARK). While +0x34 counts (set elsewhere,
   presumably by fighting) it is FIGHT until the counter is reset after 32 ticks; otherwise DARK over cells with
   flag 4 (presumably dark land) at the view centre, else SETTLE */
void CLogic::UpdateAmbientSound()
{
    if (LG_INT(0x34) != 0) {
        if (++LG_INT(0x34) > 0x20) {
            resources::CSoundManager::Current()->ChangePlaylist(0);
            LG_INT(0x38) = 0;
            LG_INT(0x34) = 0;
            return;
        }
        if (LG_INT(0x38) == 1)
            return;
        resources::CSoundManager::Current()->ChangePlaylist(1);
        LG_INT(0x38) = 1;
        return;
    }
    int x, y;
    S4R_CursorCell4CA970(game::states::game::CStateGame::Current(), &x, &y); /* 0x4CA970 */
    unsigned size = (unsigned)game::map::Landscape::Get().Size();
    if (!((unsigned)x < size && (unsigned)y < size))
        return;
    int sound = (game::map::Landscape::Get().CellFlags()[size * y + x] & 4) ? 3 : 0;
    if (LG_INT(0x38) == sound)
        return;
    LG_INT(0x38) = sound;
    resources::CSoundManager::Current()->ChangePlaylist(sound);
}

/* 0x4B2860: the logic step of one tick */
void CLogic::Update()
{
    /* a player who has left the game loses the selection */
    if (!game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).active && game::CInputProcessor::Instance().selectedIds.first && (game::CInputProcessor::Instance().selectedIds.last - game::CInputProcessor::Instance().selectedIds.first) != 0)
        game::CInputProcessor::Instance().ClearSelectionIfAny();
    game::CInputProcessor::Instance().RunUpdatePump();
    game::simulation::CMapObjectMgr::Current()->LogicUpdate();

    /* two callbacks and the statistics every 16 ticks (phase 14), the eco sectors in phase 15 */
    unsigned phase = static_cast<unsigned>(::game::CGameClock::Instance().GetTick()) & 0x0F;
    if (phase == 0x0E) {
        typedef void(CC_CDECL * Callback1)(unsigned, int, uint8_t);
        typedef void(CC_CDECL * Callback2)(unsigned, int, unsigned);
        if (Callback1 cb = reinterpret_cast<Callback1>(const_cast<void *>(panelRefreshFn)))
            cb(static_cast<unsigned>(reinterpret_cast<uintptr_t>(panelRefreshRecord)), 1, panelRefreshFlag);
        if (Callback2 cb = reinterpret_cast<Callback2>(const_cast<void *>(selectionRefreshFn)))
            cb(static_cast<unsigned>(reinterpret_cast<uintptr_t>(selectionRefreshRecord)), 1, selectionRefreshId);
        if (recordStatistics == 1)
            S4R_PlayerStatSums4BA360(&CStatistic::Instance());
    } else if (phase == 0x0F) {
        game::ecosector::S4R_SectorTable_0x4a0920(&game::ecosector::CEcoSectorManager::Instance());
        game::ecosector::S4R_SectorTable_0x4a0940(&game::ecosector::CEcoSectorManager::Instance());
        game::ecosector::S4R_SectorTable_0x4a0960(&game::ecosector::CEcoSectorManager::Instance());
    }
    unsigned tick = static_cast<unsigned>(::game::CGameClock::Instance().GetTick());
    if (tick % 0x348 == 0 || tick == 1) /* at the start and every 840 ticks */
        game::statistics::CStatisticArchive::Instance().Tick();

    SpreadLevels();
    void *a = *(void **)((char *)this + 0x20), *b = *(void **)((char *)this + 0x24);
    ((void (CC_THISCALL *)(void *))VFUNC(a, 4))(a);
    ((void (CC_THISCALL *)(void *))VFUNC(b, 24))(b);
    UpdateCursor();
    if (!::config::CConfigManager::MP3UserFolder())
        UpdateAmbientSound();
}

/* 0x4C73F0 (cdecl in effect: no argument, plain ret; ecx is never read, so the caller's ecx is ignored): the modifier keys as
 * GetAsyncKeyState sees them, through the import address at 0x5C187C. Alt (VK_MENU 0x12) gives 0x10, shift (0x10) gives 4 and
 * ctrl (0x11) gives 8, tested in that order. The set of alt and ctrl alone (0x18, shift not down) becomes 0x10. Returns eax
 * (the low word of the flags). */
namespace {
using GetAsyncKeyStateFn = int16_t (CC_STDCALL *)(int vKey);
/* 0x5C187C: the import slot of GetAsyncKeyState, read at each call */
GetAsyncKeyStateFn ImportGetAsyncKeyState() { return GAME_VAR(GetAsyncKeyStateFn, EXE_ADDRESS(0x005C187C)); }
} /* namespace */

uint32_t CLogic::ModifierKeys()
{
    const GetAsyncKeyStateFn getAsyncKeyState = ImportGetAsyncKeyState();
    uint32_t flags = 0;
    if (static_cast<uint16_t>(getAsyncKeyState(0x12)) != 0)
        flags |= 0x10;
    if (static_cast<uint16_t>(getAsyncKeyState(0x10)) != 0)
        flags |= 0x04;
    if (static_cast<uint16_t>(getAsyncKeyState(0x11)) != 0)
        flags |= 0x08;
    if (flags == 0x18)
        flags = 0x10;
    return flags;
}

/* 0x4B2680 (thiscall, no argument; ret 0; eax result: this): the constructor. The original's EH frame is state -1 until its state
 * word is zeroed after the vtable store, and state 0 after it; its one unwind action (0x5B6AF0) runs 0x4A3000, which stores the base
 * vtable 0x5D6FE0. The guard below is made at that point, so a throw from the two creations leaves that vtable. The static timer at
 * 0x794F38 is a util::ProfileTimer (its constructor is the thunk 0x4B2670, which jumps to ProfileTimer::Init); this constructor only
 * starts it. The words 0x794F58 and 0x794F5C are zeroed here; no other reader was found in S4_Main.exe. */
CLogic *CLogic::Construct()
{
    vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005D77C8u));
    msvc6::UnwindGuard onThrow([this] { vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005D6FE0u)); });
    panelRefreshFn = nullptr;
    panelRefreshRecord = nullptr;
    selectionRefreshFn = nullptr;
    selectionRefreshRecord = nullptr;
    selectionRefreshId = 0;
    recordStatistics = 0;
    futureEvents = CFutureEvents::Create();
    effects = game::CEffects::Create();
    unknown28 = 0;
    unknown2C = 0;
    unknown38 = 0;
    unknown34 = 0;
    unknown30 = 0;
    StartupTimer().Start();
    StaticUnknownWord0() = 0;
    StaticUnknownWord1() = 0;
    onThrow.Dismiss();
    return this;
}

/* 0x4B2730: the destructor body of CLogic (thiscall, no argument; ret 0). The calls are the destructors of the static objects
 * at the addresses below, in the original's order; the two owned objects are released through their vtables. */
void CLogic::DtorBody()
{
    *reinterpret_cast<const void **>(this) = (const void *)EXE_ADDRESS(0x005D77C8);
    game::animals::CAnimalManager::Instance().ClearBlocks();
    game::simulation::CDecoObjects::Instance().ClearCells();
    game::simulation::CPileManager::Instance()->ClearCreations();
    game::buildings::CBuildingLists::Instance().Clear(); /* 0x423EA0 */
    game::simulation::CSettlers::Instance().ClearGrids(); /* 0x454AF0 */
    S4R_ClearOwnerTables(reinterpret_cast<void *>(EXE_ADDRESS(0x00731EF8u))); /* 0x46BCD0 */
    game::ecosector::CEcoSectorManager::Instance().Reset(); /* 0x49FE50 */
    game::statistics::CStatistic::Instance().Reset(); /* 0x4B8D20 */
    FlyingEntityBuckets::Instance().ClearBuckets(); /* 0x46EDE0 */
    void *a = *(void **)((char *)this + 0x20);
    if (a) {
        ((void (CC_THISCALL *)(void *))VFUNC(a, 2))(a);
        *(void **)((char *)this + 0x20) = NULL;
    }
    void *b = *(void **)((char *)this + 0x24);
    if (b) {
        static_cast<game::CEffects *>(b)->ReleaseMember();
        *(void **)((char *)this + 0x24) = NULL;
    }
    *reinterpret_cast<const void **>(this) = (const void *)EXE_ADDRESS(0x005D6FE0);
}

void CC_THISCALL S4R_CLogic_DtorBody(CLogic *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4B2710 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor, virtual slot 0 */
CLogic *CLogic::ScalarDtor(uint8_t flags)
{
    DtorBody();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

CLogic *CC_THISCALL S4R_CLogic_ScalarDtor(CLogic *self, uint8_t flags)
{
    CLogic *result = self->ScalarDtor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

CLogic *CC_THISCALL S4R_CLogic_Construct(CLogic *self)
{
    CLogic *result = self->Construct();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CLogic_Update(CLogic *self) { self->CLogic::Update(); }
void CC_THISCALL S4R_CLogic_SpreadLevels(CLogic *self) { self->SpreadLevels(); }
void CC_THISCALL S4R_CLogic_UpdateCursor(CLogic *self) { self->UpdateCursor(); }
void CC_THISCALL S4R_CLogic_UpdateAmbientSound(CLogic *self) { self->UpdateAmbientSound(); }
uint32_t CC_CDECL S4R_CLogic_ModifierKeys(void) { return CLogic::ModifierKeys(); }
