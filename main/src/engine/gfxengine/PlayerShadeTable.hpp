/*
 * PlayerShadeTable.hpp - 32 shades of each player colour as 16-bit pixels (0x18C737E0).
 */
#ifndef S4R_ENGINE_GFXENGINE_PLAYERSHADETABLE_HPP
#define S4R_ENGINE_GFXENGINE_PLAYERSHADETABLE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/PlayerColor.hpp"
#include "engine/gfxengine/ShadeFormat.hpp"

namespace engine::gfxengine {

class PlayerShadeTable {
public:
    static constexpr int kPlayers = 8;
    static constexpr int kShades = 32;

    uint16_t shades[kPlayers][kShades];

    static PlayerShadeTable &Instance() { return GAME_VAR(PlayerShadeTable, GFX_ADDR(S4R_playerColours)); }

    /* 0x18C22D10, thiscall, ret 0x14 (the colour by value): shade 31 is the colour, each lower shade is 8 darker per
     * component. The player index is not checked. Any other format writes nothing. */
    void SetColor(int32_t player, PlayerColor color, ShadeFormat format);
};
static_assert(sizeof(PlayerShadeTable) == 0x200, "PlayerShadeTable: 8 * 32 words");

} /* namespace engine::gfxengine */

#endif
