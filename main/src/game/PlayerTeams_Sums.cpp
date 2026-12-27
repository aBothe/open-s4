/**
 * @file PlayerTeams_Sums.cpp
 * @brief the four sums over a team's player lists (PlayerTeams.hpp)
 * @details
 *   0x508B10 / 0x508B60 (cdecl, player, kind, mode): the team of the player (0x8076DC); the sum of CBuildingLists::CountOf
 *   (entry, kind, mode) over the SameTeamPlayer list (0x807790, 8 entries per team) or the OtherTeamPlayer list (0x8078B0),
 *   read up to the first zero entry.
 *   0x509020 / 0x5090A0 (cdecl, player, column, flag): the same loops, summing LookupCellWord (entry, column, flag) (0x508E00).
 *   The original 0x509020 inlines LookupCellWord; the sums are the same.
 */
#include "game/PlayerTeams.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CellWordTable.hpp"
#include "game/buildings/CBuildingLists.hpp"

namespace {

/* the sum of CountOf over a zero-terminated list of player entries */
int32_t SumCountOfList(const int32_t *entry, int32_t kind, int32_t mode)
{
    int32_t total = 0;
    for (; *entry != 0; ++entry)
        total += game::buildings::CBuildingLists::Instance().CountOf(*entry, kind, mode);
    return total;
}

/* the sum of LookupCellWord over a zero-terminated list of player entries */
uint32_t SumCellWordOfList(const int32_t *entry, uint32_t column, uint32_t flag)
{
    uint32_t total = 0;
    for (; *entry != 0; ++entry)
        total += S4R_LookupCellWord(static_cast<uint32_t>(*entry), column, flag);
    return total;
}

} /* namespace */

namespace game {

/* 0x508B10 (cdecl, three arguments; ret 0; eax result) */
int32_t PlayerTeams::SameTeamCountOf(int32_t player, int32_t kind, int32_t mode)
{
    return SumCountOfList(&SameTeamPlayer(CPlayerManager::Team(player), 0), kind, mode);
}

/* 0x508B60 (cdecl, three arguments; ret 0; eax result) */
int32_t PlayerTeams::OtherTeamsCountOf(int32_t player, int32_t kind, int32_t mode)
{
    return SumCountOfList(&OtherTeamPlayer(CPlayerManager::Team(player), 0), kind, mode);
}

/* 0x509020 (cdecl, three arguments; ret 0; eax result) */
uint32_t PlayerTeams::SameTeamCellWordSum(int32_t player, uint32_t column, uint32_t flag)
{
    return SumCellWordOfList(&SameTeamPlayer(CPlayerManager::Team(player), 0), column, flag);
}

/* 0x5090A0 (cdecl, three arguments; ret 0; eax result) */
uint32_t PlayerTeams::OtherTeamsCellWordSum(int32_t player, uint32_t column, uint32_t flag)
{
    return SumCellWordOfList(&OtherTeamPlayer(CPlayerManager::Team(player), 0), column, flag);
}

} /* namespace game */

/* the hook entries (cdecl, plain ret) */
int32_t CC_CDECL S4R_PlayerTeams_SameTeamCountOf(int32_t player, int32_t kind, int32_t mode)
{
    const int32_t result = game::PlayerTeams::SameTeamCountOf(player, kind, mode);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_PlayerTeams_OtherTeamsCountOf(int32_t player, int32_t kind, int32_t mode)
{
    const int32_t result = game::PlayerTeams::OtherTeamsCountOf(player, kind, mode);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_PlayerTeams_SameTeamCellWordSum(int32_t player, uint32_t column, uint32_t flag)
{
    const uint32_t result = game::PlayerTeams::SameTeamCellWordSum(player, column, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_PlayerTeams_OtherTeamsCellWordSum(int32_t player, uint32_t column, uint32_t flag)
{
    const uint32_t result = game::PlayerTeams::OtherTeamsCellWordSum(player, column, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
