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
    /* 0x5183C0 (cdecl, no arguments; plain ret; eax = 0): the Reset variant that clears the table and leaves the enable flag and the
       lock flag at 0 (see PlayerTeams_ResetClosed_Sweep11.cpp). The name is a guess. */
    static void ResetClosed();
    /* 0x8076D0: the highest player set (the loop of the AI and of the save runs 1..this) */
    static int &HighestPlayer() { return GAME_VAR(int, EXE_ADDRESS(0x008076D0)); }
    /* the dword at 0x8079D0: 1 after Reset, the table accepts SetPlayerTeam while it is nonzero (the name is a guess) */
    static uint32_t &TeamsOpen() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x008079D0u)); }
    /* the dword at 0x8079D4: 0 after Reset; SetPlayerTeam refuses while it is nonzero (the name is a guess) */
    static uint32_t &TeamsLocked() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x008079D4u)); }
    /* the int at 0x8076C8 (the first word of the table, 0xC2 words from Reset): counts the players set by SetPlayerTeam */
    static int32_t &SetPlayerCount() { return GAME_VAR(int32_t, EXE_ADDRESS(0x008076C8u)); }
    /* the dword at index (0 to 0xC1) of the table from 0x8076C8: the first one is SetPlayerCount, the rest are cleared by Reset */
    static uint32_t &Word(uint32_t index) { return reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x008076C8u))[index]; }

    /* 0x518470 (cdecl, no arguments; ret 0; bool in al): false when the enable flag is zero or the lock flag is set; else sets
       the lock flag, gives each player whose team is 9 a team (see PlayerTeams.cpp) and derives the team lists and marks below.
       The name is a guess. */
    static bool BuildTeamLists();
    /* 0x8076CC: the count of the teams that have players (set by BuildTeamLists) */
    static int32_t &TeamsWithPlayers() { return GAME_VAR(int32_t, EXE_ADDRESS(0x008076CC)); }
    /* 0x8076D4: the last team that has players (set by BuildTeamLists) */
    static int32_t &LastTeam() { return GAME_VAR(int32_t, EXE_ADDRESS(0x008076D4)); }
    /* 0x8076D8: bit p - 1 is set for every player p that has a team (set by BuildTeamLists) */
    static uint32_t &SetPlayerMask() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x008076D8)); }
    /* 0x807770 + 4 * (t - 1), t = 1 to 8: the set players not in team t (SetPlayerCount - the count of team t) */
    static int32_t &PlayersOutsideTeam(int32_t t) { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00807770u))[t - 1]; }
    /* 0x807704 + 4 * (p - 1): the marks of player p's team; 0x807728 + 4 * (p - 1): those marks' complement within the mask */
    static uint32_t &TeamMarks(int32_t p) { return reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x00807704u))[p - 1]; }
    static uint32_t &NotTeamMarks(int32_t p) { return reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x00807728u))[p - 1]; }
    /* the player lists of team t: 0x807790 + 4 * (8 t + k) holds the players of team t, 0x8078B0 + 4 * (8 t + k) the players of
       the other teams (k is the index in the list; the lists are not terminated here) */
    static int32_t &SameTeamPlayer(int32_t t, int32_t k) { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00807790u))[8 * t + k]; }
    static int32_t &OtherTeamPlayer(int32_t t, int32_t k) { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x008078B0u))[8 * t + k]; }

    /* 0x508B10 (cdecl, three arguments: the player, the kind, the mode; ret 0; eax result): the sum of CBuildingLists::CountOf
       (entry, kind, mode) over the SameTeamPlayer list of the player's team, read up to the first zero entry. The name is a guess. */
    static int32_t SameTeamCountOf(int32_t player, int32_t kind, int32_t mode);
    /* 0x508B60 (the same arguments; ret 0): the same over the OtherTeamPlayer list of the player's team. */
    static int32_t OtherTeamsCountOf(int32_t player, int32_t kind, int32_t mode);
    /* 0x509020 (cdecl, three arguments: the player, the column, the flag; ret 0; eax result): the sum of LookupCellWord
       (entry, column, flag) over the SameTeamPlayer list of the player's team, read up to the first zero entry. The name is a guess. */
    static uint32_t SameTeamCellWordSum(int32_t player, uint32_t column, uint32_t flag);
    /* 0x5090A0 (the same arguments; ret 0): the same over the OtherTeamPlayer list. */
    static uint32_t OtherTeamsCellWordSum(int32_t player, uint32_t column, uint32_t flag);
};
}

uint32_t CC_CDECL S4R_PlayerTeams_ResetClosed(void); /* 0x5183C0 */

/* hook entries of the four sums above (PlayerTeams_Sums.cpp; cdecl, plain ret) */
int32_t CC_CDECL S4R_PlayerTeams_SameTeamCountOf(int32_t player, int32_t kind, int32_t mode);     /* 0x508B10 */
int32_t CC_CDECL S4R_PlayerTeams_OtherTeamsCountOf(int32_t player, int32_t kind, int32_t mode);   /* 0x508B60 */
uint32_t CC_CDECL S4R_PlayerTeams_SameTeamCellWordSum(int32_t player, uint32_t column, uint32_t flag);   /* 0x509020 */
uint32_t CC_CDECL S4R_PlayerTeams_OtherTeamsCellWordSum(int32_t player, uint32_t column, uint32_t flag); /* 0x5090A0 */

uint32_t CC_CDECL S4R_PlayerTeams_Reset();                          /* 0x5183A0 (cdecl; ret 0; eax = 0) */
bool CC_CDECL S4R_PlayerTeams_SetPlayerTeam(int32_t player, int32_t team); /* 0x5183E0 (cdecl; ret 0) */
bool CC_CDECL S4R_PlayerTeams_BuildTeamLists_518470();                  /* 0x518470 (cdecl; ret 0; bool in al) */

#endif
