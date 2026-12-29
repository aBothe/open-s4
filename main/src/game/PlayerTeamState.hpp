/* game/PlayerTeamState.hpp - the team variables of the players (0x8076C8 to 0x8079D8 in the original), one block that
 * PlayerTeams::Reset clears. PlayerTeams holds the object and the meaning of the members. */
#ifndef S4R_GAME_PLAYERTEAMSTATE_HPP
#define S4R_GAME_PLAYERTEAMSTATE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game {

struct PlayerTeamState {
    int32_t  setPlayerCount;
    int32_t  teamsWithPlayers;
    int      highestPlayer;
    int32_t  lastTeam;
    uint32_t setPlayerMask;
    int      team[9];                  /* by player; entry 0 is not used */
    uint32_t teamMarks[9];             /* by player */
    uint32_t notTeamMarks[9];          /* by player */
    int32_t  teamCounts[10];           /* by team 1 to 8 */
    int32_t  playersOutsideTeam[8];    /* by team - 1 */
    int32_t  sameTeamPlayers[9][8];    /* by team */
    int32_t  otherTeamPlayers[9][8];   /* by team */
    uint32_t teamsOpen;
    uint32_t teamsLocked;
};

static_assert(sizeof(PlayerTeamState) == 0x310, "PlayerTeamState size");
static_assert(offsetof(PlayerTeamState, team) == 0x14, "team");
static_assert(offsetof(PlayerTeamState, teamCounts) == 0x80, "teamCounts");
static_assert(offsetof(PlayerTeamState, sameTeamPlayers) == 0xC8, "sameTeamPlayers");
static_assert(offsetof(PlayerTeamState, otherTeamPlayers) == 0x1E8, "otherTeamPlayers");
static_assert(offsetof(PlayerTeamState, teamsOpen) == 0x308, "teamsOpen");

}

#endif
