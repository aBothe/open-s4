/*
 * PlayerColorTable.hpp - the colours of the 8 players (0x18C739EC, right behind the PlayerShadeTable).
 */
#ifndef S4R_ENGINE_GFXENGINE_PLAYERCOLORTABLE_HPP
#define S4R_ENGINE_GFXENGINE_PLAYERCOLORTABLE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/PlayerColor.hpp"

namespace engine::gfxengine {

struct PlayerColorTable {
    static constexpr int kPlayers = 8;

    PlayerColor colors[kPlayers];

    static PlayerColorTable &Instance() { return GAME_VAR(PlayerColorTable, (GFX_ADDR(S4R_playerColours) + 0x20C)); }
    static bool IsValidIndex(int index) { return index >= 0 && index < kPlayers; }
};
static_assert(sizeof(PlayerColorTable) == 0x60, "PlayerColorTable ends at 0x18C73A4C");

} /* namespace engine::gfxengine */

#endif
