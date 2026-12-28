/* game/PlayerTeams.cpp - PlayerTeams (PlayerTeams.hpp): 0x5183A0 (Reset) and 0x5183E0 (SetPlayerTeam) */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/PlayerTeams.hpp"
#include "game/CPlayerManager.hpp"

namespace game {

namespace {

/* the number of players per team (dword per team index; team 9 is not counted) */
int32_t *TeamCounts()
{
    return reinterpret_cast<int32_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x00807748u)));
}

}

/* 0x5183A0 (cdecl; ret 0; eax = 0) */
uint32_t PlayerTeams::Reset()
{
    for (uint32_t i = 0; i < 0xC2u; ++i)
        Word(i) = 0;
    TeamsOpen() = 1;
    TeamsLocked() = 0;
    return 0;
}

/* 0x5183E0 (cdecl, two arguments: player, team; ret 0; al = 1 when set) */
bool PlayerTeams::SetPlayerTeam(int32_t player, int32_t team)
{
    if (TeamsOpen() == 0 || TeamsLocked() != 0)
        return false;
    if (player < 1 || player > 8)
        return false;
    if (team != 9 && (team < 1 || team > 8))
        return false;
    int32_t &team_of_player = game::CPlayerManager::Team(player); /* the team table 0x8076DC */
    if (team_of_player != 0)
        return false;
    SetPlayerCount() += 1;
    if (player > HighestPlayer())
        HighestPlayer() = player;
    team_of_player = team;
    if (team != 9)
        TeamCounts()[team] += 1;
    return true;
}

/* 0x518470 (cdecl, no arguments; ret 0; bool in al). The original's branches, in order:
 *  - false (nothing else written) when the enable flag is zero or the lock flag is set;
 *  - the lock flag is set to 1;
 *  - each player p (1 to the highest player) whose team is 9 gets team e, where e is the running team index (1 at the start,
 *    kept from one such player to the next): it moves on while e < 8 and the team has players; team e gets one player;
 *  - for each team t (1 to 8) with players: the count of teams with players goes up, the outside count of t is the set
 *    player count minus the count of t, the last team is t, and every player with a team is listed: a player of team t in
 *    the team's own list, any other player in the other list (both in the order of the players);
 *  - the marks of each team (bit p - 1 for each player p of it) and the mask of all players with a team; then for each
 *    player with a team its team's marks and their complement within the mask; true. */
bool PlayerTeams::BuildTeamLists()
{
    if (TeamsOpen() == 0 || TeamsLocked() != 0)
        return false;
    TeamsLocked() = 1;

    const int32_t highest = HighestPlayer();
    int32_t running = 1;
    for (int32_t p = 1; p <= highest; ++p) {
        if (CPlayerManager::Team(p) == 9) {
            while (running < 8 && TeamCounts()[running] != 0)
                ++running;
            CPlayerManager::Team(p) = running;
            TeamCounts()[running] = 1;
        }
    }

    for (int32_t t = 1; t <= 8; ++t) {
        const int32_t count = TeamCounts()[t];
        if (count <= 0)
            continue;
        TeamsWithPlayers() += 1;
        PlayersOutsideTeam(t) = SetPlayerCount() - count;
        LastTeam() = t;

        int32_t sameCount = 0;
        int32_t otherCount = 0;
        for (int32_t p = 1; p <= highest; ++p) {
            const int32_t team = CPlayerManager::Team(p);
            if (team == 0)
                continue;
            if (team == t)
                SameTeamPlayer(t, sameCount++) = p;
            else
                OtherTeamPlayer(t, otherCount++) = p;
        }
    }

    uint32_t marks[9] = {};
    uint32_t mask = 0;
    for (int32_t p = 1; p <= highest; ++p) {
        const int32_t team = CPlayerManager::Team(p);
        if (team == 0)
            continue;
        const uint32_t bit = 1u << (p - 1);
        marks[team] |= bit;
        mask |= bit;
    }
    SetPlayerMask() = mask;

    for (int32_t p = 1; p <= highest; ++p) {
        const int32_t team = CPlayerManager::Team(p);
        if (team == 0)
            continue;
        TeamMarks(p) = marks[team];
        NotTeamMarks(p) = ~marks[team] & mask;
    }
    return true;
}

}

uint32_t CC_CDECL S4R_PlayerTeams_Reset()
{
    const uint32_t result = game::PlayerTeams::Reset();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_CDECL S4R_PlayerTeams_SetPlayerTeam(int32_t player, int32_t team)
{
    const bool result = game::PlayerTeams::SetPlayerTeam(player, team);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_CDECL S4R_PlayerTeams_BuildTeamLists_518470()
{
    const bool result = game::PlayerTeams::BuildTeamLists();
    S4R_NO_TAIL_JUMP();
    return result;
}
