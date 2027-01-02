/**
 * @file ChatCheats.cpp
 * @brief ChatCheats: the cheats typed into the chat
 * @details
 *   "!hjb" (CHJBMgr, works in network games too), "!incubation2" (switches the other cheats on or off), and with
 *   them on "!win" (of the original) and, added by the rebuild, "!holymoly" (100 mana for the local player),
 *   "!marcopolo" (lifts the fog of war, or brings it back), "!cornucopia" (fills the production and deliver piles of the
 *   local player's buildings), "!tugurium" (new building sites of all players, AI players too, need no construction),
 *   "!god" (the local player's soldiers, specialists, vehicles (war machines, ships, carts) and towers take no damage),
 *   "!manacopter" (a manacopter of the local player at the centre of the screen, or at the nearest free cell; it can be
 *   selected, flown and loaded with units, see PlayerManacopters; only with the build flag S4R_PLAYER_MANACOPTERS),
 *   "!menuman" (a menuman of the local player at the centre of the screen, or at the nearest free cell, see Menuman).
 *   The other cheats are off in a network game: the line is sent as chat there.
 *   The added cheats are only built with the flag S4R_NON_ORIGINAL_CHEATS (NonOriginalCheatsFlag.hpp).
 */
#include "game/cheats/NonOriginalCheatsFlag.hpp"
#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "msvc6.h"
#include <string.h>
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/cheats/ChatCheats.hpp"
#include "game/cheats/CHJBMgr.hpp"
#include "game/cheats/Menuman.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/states/CStateGame.hpp"
#include "game/statistics/CStatistic.hpp"

using engine::CEvn_Event;
using game::cheats::ChatCheats;
using game::cheats::CHJBMgr;
using ::game::BuildingKind;
using ::game::simulation::ObjectBase;
using ::game::simulation::ObjectKind;
using ::game::simulation::SettlerKind;
using ::game::states::game::CStateGame;
using msvc6::MsvcString;

namespace {
#if S4R_NON_ORIGINAL_CHEATS
constexpr uint32_t kHolyMolyMana = 100;
/* how far from the screen centre "!manacopter" and "!menuman" look for a free cell */
constexpr int kSpawnSearchRadius = 30;
/* the CellFlags bits that rule a cell out: blocked (bit 0), a pile or the inside of a building (bit 1), the ground of a
   building (bit 3) */
constexpr uint8_t kOccupiedCellFlags = 0x01 | 0x02 | 0x08;

/* a free cell of the map: not occupied and without an object (trees set no flag bit) */
bool IsFreeCell(int x, int y)
{
    const ::game::map::Landscape landscape = ::game::map::Landscape::Get();
    const int size = landscape.Size();
    if (x < 0 || y < 0 || x >= size || y >= size)
        return false;
    const int cell = y * size + x;
    return (landscape.CellFlags()[cell] & kOccupiedCellFlags) == 0 && landscape.ObjectStore()[cell] == 0;
}

/* a cell a settler can be placed on: free, and no settler on it */
bool IsFreeForSettler(int x, int y)
{
    return IsFreeCell(x, y) &&
           ::game::map::Landscape::Get().CellWords()[y * ::game::map::Landscape::Get().Size() + x] == 0;
}

/* the cell nearest to the centre of the screen that passes the test, ring by ring outwards */
bool FindCellAtScreenCentre(bool (*isFree)(int, int), int &foundX, int &foundY)
{
    engine::IGfxEngine *const gfx = engine::IGfxEngine::Current();
    int centreX = 0, centreY = 0;
    if (gfx->GetClosestMapPoint(gfx->GetOutputWidth() / 2, gfx->GetOutputHeight() / 2, centreX, centreY) < 0)
        return false;
    for (int radius = 0; radius <= kSpawnSearchRadius; ++radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (::game::map::HexDistance(dx, dy) == radius && isFree(centreX + dx, centreY + dy)) {
                    foundX = centreX + dx;
                    foundY = centreY + dy;
                    return true;
                }
            }
        }
    }
    return false;
}

#if S4R_PLAYER_MANACOPTERS
/* two manacopters closer than this (in cells) hide each other */
constexpr int kManacopterSpacing = 6;

/* a cell a new manacopter can take: free and not close to another manacopter (flying entities reserve no cell, so the
   landscape does not show them) */
bool IsFreeForManacopter(int x, int y)
{
    return IsFreeCell(x, y) && !::game::simulation::FlyingEntityBuckets::Instance().IsNear(1, x, y, kManacopterSpacing);
}
#endif
#endif
}

bool ChatCheats::HandleLine(CStateGame &state, const MsvcString &line)
{
    const char *text = line.CStr();
    if (CHJBMgr::Current()->IsCommand(text)) {
        /* a cheat code of the table */
        bool allowed = CHJBMgr::CheatsAllowed() >= 0 ? CHJBMgr::CheatsAllowed() > 0 : CHJBMgr::Current()->Validate();
        if (allowed &&
            CHJBMgr::Current()->IsSecretName(&::game::CGameSettings::Current()->m_playerName[::game::CPlayerManager::LocalPlayer() - 1]) &&
            !static_cast<::game::CGameType *>(state.Session20())->Flag67()) {
            state.SendOrder(0x1E8, 0, 0, ::game::CPlayerManager::LocalPlayer(), 0, 0);
            return true;
        }
        state.CheatsActive() = 0;
        ResetToggles();
        CTextMsgHandler::ShowText("Cheats deactivated!" /* "Cheats deactivated!" */, 9, 0, 0, 0);
        return true;
    }
    if (state.SendSync())
        return false;
    if (strcmp(text, "!incubation2") == 0) {
        if (state.CheatsActive()) {
            state.CheatsActive() = 0;
            ResetToggles();
            CTextMsgHandler::ShowText("Cheats deactivated!" /* "Cheats deactivated!" */, 9, 0, 0, 0);
        } else {
            state.CheatsActive() = 1;
            CTextMsgHandler::ShowText("Cheats activated!" /* "Cheats activated!" */, 9, 0, 0, 0);
        }
        return true;
    }
    if (!state.CheatsActive())
        return true;
    MsvcString copy;
    copy.allocator = line.allocator;
    copy.ptr = NULL;
    copy.len = 0;
    copy.res = 0;
    copy.Assign(line);
    Command(copy);
    return true;
}

#if S4R_NON_ORIGINAL_CHEATS
bool ChatCheats::HasGodMode(const ObjectBase &object)
{
    if (!s_godMode || object.Player() != static_cast<unsigned>(::game::CPlayerManager::LocalPlayer()))
        return false;
    switch (object.kind) {
    case ObjectKind::Settler:
        /* the soldiers, the specialists and the tower door */
        switch (object.settlerKind) {
        case SettlerKind::Door: /* of a tower: broken, the tower can be taken */
        case SettlerKind::Swordsman_01:
        case SettlerKind::Swordsman_02:
        case SettlerKind::Swordsman_03:
        case SettlerKind::Bowman_01:
        case SettlerKind::Bowman_02:
        case SettlerKind::Bowman_03:
        case SettlerKind::Medic_01:
        case SettlerKind::Medic_02:
        case SettlerKind::Medic_03:
        case SettlerKind::Axewarrior_01:
        case SettlerKind::Axewarrior_02:
        case SettlerKind::Axewarrior_03:
        case SettlerKind::Blowgunwarrior_01:
        case SettlerKind::Blowgunwarrior_02:
        case SettlerKind::Blowgunwarrior_03:
        case SettlerKind::Backpackcatapultist_01:
        case SettlerKind::Backpackcatapultist_02:
        case SettlerKind::Backpackcatapultist_03:
        case SettlerKind::Angel_01:
        case SettlerKind::Angel_02:
        case SettlerKind::Angel_03:
        case SettlerKind::Squadleader:
        case SettlerKind::Priest:
        case SettlerKind::Saboteur:
        case SettlerKind::Pioneer:
        case SettlerKind::Thief:
        case SettlerKind::Geologist:
        case SettlerKind::Gardener:
            return true;
        default:
            return false;
        }
    case ObjectKind::Vehicle:
    case ObjectKind::VehicleAlt:
        return true;
    case ObjectKind::Building:
    case ObjectKind::BuildingAlt:
        /* the military buildings */
        switch (object.buildingKind) {
        case BuildingKind::Lookouttower:
        case BuildingKind::Guardtowersmall:
        case BuildingKind::Guardtowerbig:
        case BuildingKind::Castle:
            return true;
        default:
            return false;
        }
    default:
        return false;
    }
}
#endif

#if S4R_PLAYER_MANACOPTERS
/* not in the original */
void ChatCheats::SpawnManacopter()
{
    int x = 0, y = 0;
    if (!FindCellAtScreenCentre(&IsFreeForManacopter, x, y)) {
        CTextMsgHandler::ShowText("No room for a manacopter here!", 9, 0, 0, 0);
        return;
    }
    /* kind 1 and the flag (the AI manager is told), as the manacopter hall passes them */
    ::game::simulation::FlyingEntityBuckets::Instance().Spawn(1, static_cast<uint32_t>(x), static_cast<uint32_t>(y),
        ::game::CPlayerManager::LocalPlayer(), 1);
    /* unlike those of the Dark Tribe, the player can select it */
    ::game::simulation::CObjectList::Instance()[::game::simulation::FlyingEntityBuckets::Instance().lastSpawnedId]
        ->AddFlag(::game::simulation::ObjectFlags::Selectable);
    CTextMsgHandler::ShowText("Manacopter received!", 9, 0, 0, 0);
}
#endif

#if S4R_NON_ORIGINAL_CHEATS
/* not in the original */
void ChatCheats::SpawnMenuman()
{
    int x = 0, y = 0;
    if (FindCellAtScreenCentre(&IsFreeForSettler, x, y) &&
        game::cheats::Menuman::Spawn(x, y, ::game::CPlayerManager::LocalPlayer()) != 0)
        CTextMsgHandler::ShowText("Menuman received!", 9, 0, 0, 0);
    else
        CTextMsgHandler::ShowText("No room for a menuman here!", 9, 0, 0, 0);
}
#endif

/* 0x4C70D0: "!win" sends event 0x37 with the local player's team */
void ChatCheats::Command(MsvcString text)
{
    if (text == "!win") {
        CEvn_Event ev(EVENT_GAME_RESULT, (unsigned)::game::CPlayerManager::Team(::game::CPlayerManager::LocalPlayer()), 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
#if S4R_NON_ORIGINAL_CHEATS
    } else if (text == "!holymoly") {
        /* not in the original */
        ::game::statistics::CStatistic::AddMana(static_cast<uint32_t>(::game::CPlayerManager::LocalPlayer()), kHolyMolyMana);
        CTextMsgHandler::ShowText("Mana received!", 9, 0, 0, 0);
    } else if (text == "!marcopolo") {
        /* not in the original */
        ::game::map::CFogging *const fog = ::game::map::CFogging::Current();
        const bool lift = !fog->IsLifted();
        fog->SetLifted(lift ? ::game::map::CFogging::FogLift::On : ::game::map::CFogging::FogLift::Off);
        CTextMsgHandler::ShowText(lift ? "Fog of war lifted!" : "Fog of war restored!", 9, 0, 0, 0);
    } else if (text == "!cornucopia") {
        /* not in the original */
        ::game::buildings::CBuildingLists::Instance().FillGoodPiles(::game::CPlayerManager::LocalPlayer());
        CTextMsgHandler::ShowText("Good stacks filled!", 9, 0, 0, 0);
    } else if (text == "!tugurium") {
        /* not in the original */
        s_instantBuilding = !s_instantBuilding;
        CTextMsgHandler::ShowText(s_instantBuilding ? "Instant building activated!" : "Instant building deactivated!", 9, 0, 0, 0);
    } else if (text == "!god") {
        /* not in the original */
        s_godMode = !s_godMode;
        CTextMsgHandler::ShowText(s_godMode ? "God mode activated!" : "God mode deactivated!", 9, 0, 0, 0);
#if S4R_PLAYER_MANACOPTERS
    } else if (text == "!manacopter") {
        /* not in the original */
        SpawnManacopter();
#endif
    } else if (text == "!menuman") {
        /* not in the original */
        SpawnMenuman();
#endif
    }
    text.Free();
}

void CC_THISCALL S4R_ChatCheats_Command(CStateGame *, MsvcString text) { ChatCheats::Command(text); }
