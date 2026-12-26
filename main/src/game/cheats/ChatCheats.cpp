/**
 * @file ChatCheats.cpp
 * @brief ChatCheats: the cheats typed into the chat
 * @details
 *   "!hjb" (CHJBMgr, works in network games too), "!incubation2" (switches the other cheats on or off), and with
 *   them on "!win" (of the original) and, added by the rebuild, "!holymoly" (100 mana for the local player),
 *   "!marcopolo" (lifts the fog of war, or brings it back), "!cornucopia" (fills the production and deliver piles of the
 *   local player's buildings), "!tugurium" (new building sites of all players, AI players too, need no construction).
 *   The other cheats are off in a network game: the line is sent as chat there.
 */
#include "s4.h"
#include <string.h>
#include "engine/IEventEngine.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/cheats/ChatCheats.hpp"
#include "game/cheats/CHJBMgr.hpp"
#include "game/map/CFogging.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/states/CStateGame.hpp"
#include "game/statistics/CStatistic.hpp"
#include "msvc6_msvcp.h"

using engine::CEvn_Event;
using game::cheats::ChatCheats;
using game::cheats::CHJBMgr;
using ::game::states::game::CStateGame;
using msvc6::MsvcString;

namespace {
constexpr uint32_t kHolyMolyMana = 100;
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
        ResetInstantBuilding();
        CTextMsgHandler::ShowText((const char *)0x0065238C /* "Cheats deactivated!" */, 9, 0, 0, 0);
        return true;
    }
    if (state.SendSync())
        return false;
    if (strcmp(text, "!incubation2") == 0) {
        if (state.CheatsActive()) {
            state.CheatsActive() = 0;
            ResetInstantBuilding();
            CTextMsgHandler::ShowText((const char *)0x0065238C /* "Cheats deactivated!" */, 9, 0, 0, 0);
        } else {
            state.CheatsActive() = 1;
            CTextMsgHandler::ShowText((const char *)0x00652378 /* "Cheats activated!" */, 9, 0, 0, 0);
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
    MSVCP60_AssignStr(&copy, &line, 0, MSVCP60_npos);
    Command(copy);
    return true;
}

/* 0x4C70D0: "!win" sends event 0x37 with the local player's team */
void ChatCheats::Command(MsvcString text)
{
    if (MSVCP60_EqCStr(&text, "!win")) {
        CEvn_Event ev(EVENT_GAME_RESULT, (unsigned)::game::CPlayerManager::Team(::game::CPlayerManager::LocalPlayer()), 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
    } else if (MSVCP60_EqCStr(&text, "!holymoly")) {
        /* not in the original */
        ::game::statistics::CStatistic::AddMana(static_cast<uint32_t>(::game::CPlayerManager::LocalPlayer()), kHolyMolyMana);
        CTextMsgHandler::ShowText("Mana received!", 9, 0, 0, 0);
    } else if (MSVCP60_EqCStr(&text, "!marcopolo")) {
        /* not in the original */
        ::game::map::CFogging *const fog = ::game::map::CFogging::Current();
        const bool lift = !fog->IsLifted();
        fog->SetLifted(lift ? ::game::map::CFogging::FogLift::On : ::game::map::CFogging::FogLift::Off);
        CTextMsgHandler::ShowText(lift ? "Fog of war lifted!" : "Fog of war restored!", 9, 0, 0, 0);
    } else if (MSVCP60_EqCStr(&text, "!cornucopia")) {
        /* not in the original */
        ::game::buildings::CBuildingLists::Instance().FillGoodPiles(::game::CPlayerManager::LocalPlayer());
        CTextMsgHandler::ShowText("Good stacks filled!", 9, 0, 0, 0);
    } else if (MSVCP60_EqCStr(&text, "!tugurium")) {
        /* not in the original */
        s_instantBuilding = !s_instantBuilding;
        CTextMsgHandler::ShowText(s_instantBuilding ? "Instant building activated!" : "Instant building deactivated!", 9, 0, 0, 0);
    }
    text.Free();
}

void CC_THISCALL S4R_ChatCheats_Command(CStateGame *, MsvcString text) { ChatCheats::Command(text); }
