/* game/PlayerTeams.cpp - PlayerTeams (PlayerTeams.hpp): 0x5183A0 (Reset) and 0x5183E0 (SetPlayerTeam) */
#include "s4.h"
#include "game/PlayerTeams.hpp"
#include "game/CPlayerManager.hpp"

namespace game {

namespace {

/* the number of players per team (dword per team index; team 9 is not counted) */
int32_t *TeamCounts()
{
    return reinterpret_cast<int32_t *>(static_cast<uintptr_t>(0x00807748u));
}

}

/* 0x5183A0 (cdecl; ret 0; eax = 0) */
uint32_t PlayerTeams::Reset()
{
    uint32_t *const words = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(0x008076C8u));
    for (uint32_t i = 0; i < 0xC2u; ++i)
        words[i] = 0;
    GAME_VAR(uint32_t, 0x008079D0u) = 1;
    GAME_VAR(uint32_t, 0x008079D4u) = 0;
    return 0;
}

/* 0x5183E0 (cdecl, two arguments: player, team; ret 0; al = 1 when set) */
bool PlayerTeams::SetPlayerTeam(int32_t player, int32_t team)
{
    if (GAME_VAR(uint32_t, 0x008079D0u) == 0 || GAME_VAR(uint32_t, 0x008079D4u) != 0)
        return false;
    if (player < 1 || player > 8)
        return false;
    if (team != 9 && (team < 1 || team > 8))
        return false;
    int32_t &team_of_player = game::CPlayerManager::Team(player); /* the team table 0x8076DC */
    if (team_of_player != 0)
        return false;
    GAME_VAR(int32_t, 0x008076C8u) += 1;
    if (player > GAME_VAR(int32_t, 0x008076D0u))
        GAME_VAR(int32_t, 0x008076D0u) = player;
    team_of_player = team;
    if (team != 9)
        TeamCounts()[team] += 1;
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
