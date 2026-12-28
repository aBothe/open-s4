/* game/ai/AIMaskTables.hpp - the per-player mask tables of the AI (game addresses, see AIConstants.hpp for the rest of the
   AI's layouts). Both are a dword per player index. */
#ifndef S4R_GAME_AI_AIMASKTABLES_HPP
#define S4R_GAME_AI_AIMASKTABLES_HPP

#include "msvc6.h"

namespace game {
namespace ai {

struct AIMaskTables {
    /* 0x807700: the player mask table, the mask of the players on the player's team, the player itself included (the bit
       of player p is (1 << p) >> 1). Players are allied when their teams are equal (see CGameRun.cpp); 0x5185A1 builds it. */
    static uint32_t *PlayerMasks() { return reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x00807700)); }
    /* true when the player of the bit is on the team of the player of that index */
    static bool IsAllied(int player, uint32_t playerBit) { return (PlayerMasks()[player] & playerBit) != 0; }
    /* 0x807724: the search mask table (a node's flags & 0xF), the mask of that player's enemies: the players with a team
       that are not in 0x807700 (built with it); the mask of the search 0x51DA40 */
    static const uint32_t *SearchMasks() { return reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x00807724)); }
};

}
}

#endif
