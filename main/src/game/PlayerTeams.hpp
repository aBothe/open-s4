/* game/PlayerTeams.hpp - PlayerTeams (a guess: the original has no class for these two functions). The team table is the dword
   table at 0x8076DC (the team of player i at 0x8076DC + 4 * i; CPlayerManager::Team reads the same table). The globals used:
   0x8076C8 the count of set players (the reset clears 0xC2 dwords from here), 0x8076D0 the highest player set, 0x807748 the count
   of the players per team (index 1 to 8; team 9 is not counted), 0x8079D0 the enable flag, 0x8079D4 the lock flag.
   Namespace game. */
#ifndef S4R_GAME_PLAYERTEAMS_HPP
#define S4R_GAME_PLAYERTEAMS_HPP

#include "msvc6.h"

namespace game {
class PlayerTeams {
public:
    /* 0x5183A0 (cdecl, no arguments; ret 0; eax = 0): clears the 0xC2 dwords from 0x8076C8, sets the enable flag 0x8079D0 to 1
       and the lock flag 0x8079D4 to 0 */
    static uint32_t Reset();
    /* 0x5183E0 (cdecl, two arguments: player, team; ret 0; al = 1 when set): fails when the flags say so, when player is not 1 to 8,
       when team is not 1 to 8 and not 9, or when the player already has a team; else counts the player, raises the highest player
       when needed, stores the team and counts the team (not for team 9) */
    static bool SetPlayerTeam(int32_t player, int32_t team);
    /* 0x8076D0: the highest player set (the loop of the AI and of the save runs 1..this) */
    static int &HighestPlayer() { return GAME_VAR(int, 0x008076D0); }
    /* the dword at 0x8079D0: 1 after Reset, the table accepts SetPlayerTeam while it is nonzero (the name is a guess) */
    static uint32_t &TeamsOpen() { return GAME_VAR(uint32_t, 0x008079D0u); }
    /* the dword at 0x8079D4: 0 after Reset; SetPlayerTeam refuses while it is nonzero (the name is a guess) */
    static uint32_t &TeamsLocked() { return GAME_VAR(uint32_t, 0x008079D4u); }
    /* the int at 0x8076C8 (the first word of the table, 0xC2 words from Reset): counts the players set by SetPlayerTeam */
    static int32_t &SetPlayerCount() { return GAME_VAR(int32_t, 0x008076C8u); }
    /* the dword at index (0 to 0xC1) of the table from 0x8076C8: the first one is SetPlayerCount, the rest are cleared by Reset */
    static uint32_t &Word(uint32_t index) { return reinterpret_cast<uint32_t *>(0x008076C8u)[index]; }
};
}

uint32_t CC_CDECL S4R_PlayerTeams_Reset();                          /* 0x5183A0 (cdecl; ret 0; eax = 0) */
bool CC_CDECL S4R_PlayerTeams_SetPlayerTeam(int32_t player, int32_t team); /* 0x5183E0 (cdecl; ret 0) */

#endif
