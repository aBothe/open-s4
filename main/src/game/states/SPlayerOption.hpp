/* game/states/SPlayerOption.hpp - SPlayerOption */
#ifndef S4R_GAME_STATES_SPLAYEROPTION_HPP
#define S4R_GAME_STATES_SPLAYEROPTION_HPP

#include "msvc6.h"

namespace game::states::game {

struct SPlayerOption {
    msvc6::MsvcString name;      /* +0x00: the player's name (multibyte) */
    int        color;     /* +0x10 */
    int        kind;      /* +0x14: 2 human, 3 / 4 computer */
    uint8_t    chatOn;    /* +0x18: the player's chat lines are shown (humans) */
    uint8_t    otherTeam; /* +0x19: not in the local player's team */
    uint8_t    pad[2];
};

} /* namespace game::states::game */

#endif
