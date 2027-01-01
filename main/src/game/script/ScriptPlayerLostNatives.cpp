/**
 * @file ScriptPlayerLostNatives.cpp
 * @brief three Lua script commands about the lost state of a player (namespace game::script): PlayerLost 0x484CD0,
 *        EnemyPlayersLost 0x484DC0, DefaultPlayerLostCheck 0x484F90
 * @details
 *   The player records are CPlayerGameData at 0x7D1B60 + 0x90 * player (CPlayerManager::GameData). The dword at +0x04 (playerLostMarker)
 *   carries the lost marker: when its low bit is set (the byte at +0x04 is odd), the player can be marked. Marking stores
 *   ((playerLostMarker - K) | 1) + K with K = 0x536034CF, then sends the event 0x38 with the player as wParam and 0 as lParam (the event
 *   engine is called without a null test, as the original does).
 *
 *   A player argument is used when it is 1..8 (unsigned) and its team (CPlayerManager::Team, 0x8076DC) is above 0.
 *   PlayerLost (0x484CD0) marks the argument player when its marker is set. EnemyPlayersLost (0x484DC0) runs the same mark
 *   for each player i = 1..NumPlayers (inclusive) whose team differs from the argument's team and whose marker is set; the
 *   argument player itself is not tested for the marker there. DefaultPlayerLostCheck (0x484F90) marks the argument player
 *   when its marker is set and CGameScriptManager::PlayerHasNoListedBuilding (0x485090) is true.
 *
 *   The SEH frames of the original have no cleanup of their own (the event object has no destructor call in these paths), so
 *   they are not reproduced. Checked against the disassembly to the last ret of each function; not run in the game.
 */

#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/CPlayerGameData.hpp"
#include "game/CPlayerManager.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptPlayerLostNatives.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

namespace {

/* the bias of the marker word of a player record (playerLostMarker of CPlayerGameData, set to this by its Reset) */
constexpr uint32_t kMarkerBias = 0x536034CFu;
/* the event of a player's lost state */
constexpr unsigned kPlayerLostEvent = 0x38;

/* the player argument is 1..8 and its team is above 0 (the original's range and team checks) */
bool PlayerUsable(int32_t player)
{
    return static_cast<uint32_t>(player) - 1u <= 7u && CPlayerManager::Team(player) > 0;
}

/* the low bit of the marker word: set when the player can be marked */
bool MarkerSet(int32_t player)
{
    return (CPlayerManager::GameData(player).playerLostMarker & 1u) != 0;
}

/* stores the marker of the player and sends the lost event for it (the event's wParam is the player, lParam 0) */
void NotifyPlayerLost(int32_t player)
{
    uint32_t &marker = CPlayerManager::GameData(player).playerLostMarker;
    marker = ((marker - kMarkerBias) | 1u) + kMarkerBias;
    engine::CEvn_Event ev(kPlayerLostEvent, static_cast<unsigned>(player), 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

}

/* 0x484CD0 (cdecl, plain ret; Lua name "PlayerLost"): see the file header */
void CC_CDECL S4R_LuaPlayerLost(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    const int32_t player = ReadIntArgument(holder, 1);
    if (PlayerUsable(player) && MarkerSet(player)) {
        NotifyPlayerLost(player);
    }
}

/* 0x484DC0 (cdecl, plain ret; Lua name "EnemyPlayersLost"): see the file header. The number of players is read once. */
void CC_CDECL S4R_LuaEnemyPlayersLost(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    const int32_t player = ReadIntArgument(holder, 1);
    if (!PlayerUsable(player)) {
        return;
    }
    const int32_t team = CPlayerManager::Team(player);
    const int32_t count = CPlayerManager::NumPlayers();
    for (int32_t i = 1; i <= count; ++i) {
        if (CPlayerManager::Team(i) == team) {
            continue;
        }
        if (MarkerSet(i)) {
            NotifyPlayerLost(i);
        }
    }
}

/* 0x484F90 (cdecl, plain ret; Lua name "DefaultPlayerLostCheck"): see the file header */
void CC_CDECL S4R_LuaDefaultPlayerLostCheck(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    const int32_t player = ReadIntArgument(holder, 1);
    if (!PlayerUsable(player) || !MarkerSet(player)) {
        return;
    }
    if (CGameScriptManager::PlayerHasNoListedBuilding(player)) {
        NotifyPlayerLost(player);
    }
}

}
