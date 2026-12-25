/*
 * CGameSettings_SetupPlayers.cpp - 0x4E5390 (cdecl, no arguments; ret 0). The name is a guess: the pass that resets the
 * player manager, reads each open slot's name and start data, renumbers the teams of the open slots and sets the team of
 * every open slot in PlayerTeams. Called from 0x4E4924 (the caller does not read eax).
 *
 * Callees: 0x4F11C0 ResetPlayers (rebuilt), 0x4F00C0 the player's name (thiscall on the settings, the result, the slot;
 * ret 8, not rebuilt), 0x4F1220 the start setup of a slot (cdecl, seven arguments (see below); ret 0; not rebuilt; SEH-framed in the
 * original), 0x4F13F0 Query (rebuilt), 0x4E5510 MarkTeams (rebuilt), 0x4E54D0 DecrementTeamsAbove (rebuilt),
 * 0x5183A0 PlayerTeams::Reset (rebuilt), 0x5183E0 PlayerTeams::SetPlayerTeam (rebuilt), 0x518470 (cdecl, no arguments,
 * bool in al, not rebuilt; its result is not used here).
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_map.h"
#include "game/CGameSettings.hpp"
#include "game/CPlayerManager.hpp"
#include "game/PlayerTeams.hpp"

namespace game {

namespace {
/* 0x4F00C0: thiscall on the settings, the result buffer and the slot; ret 8 */
using PlayerNameFn = msvc6::MsvcWString *(CC_THISCALL *)(CGameSettings *, void *, int32_t);
/* 0x4F1220: cdecl, seven stack arguments; ret 0: race, start x, start y, slot, address, the name (a 16-byte string object
 * passed by value: the callee takes its address, the stack slot just above the five dwords) and the player type (the
 * last argument, pushed first). The name is read through its address in the arguments (the assign of the player table's name),
 * the player type is stored in the table's record. Both were checked in the listing of 0x4F1220 (the arguments at E+0x18
 * and E+0x28, E = its return address). */
using StartSetupFn = void (CC_CDECL *)(int32_t, int32_t, int32_t, int32_t, int32_t, msvc6::Opaque<0x10>, int32_t);
/* 0x518470: cdecl, no arguments; ret 0; bool in al */
using PlayerTeamsPassFn = bool (CC_CDECL *)();

constexpr uintptr_t kPlayerNameFn = 0x004F00C0;
constexpr uintptr_t kStartSetupFn = 0x004F1220;
constexpr uintptr_t kPlayerTeamsPassFn = 0x00518470;
constexpr int32_t kMaxTeam = 8;
} /* namespace */

namespace {

void SetupPlayers()
{
    S4R_CPlayerManager_ResetPlayers();

    /* the original's 9-dword local array, zeroed first; MarkTeams fills it */
    int32_t marks[9] = {};

    /* pass 1: each slot that is not flagged (m_1a0 zero) gets its name read (the result is a MsvcWString the original
     * never destroys: a raw buffer here, so no destructor runs), then the start setup of the slot. The team (m_team)
     * above 8 counts as 0; the largest team is kept in teamMax. The name buffer is read by 0x4F1220 (it is the name
     * copied into the player table). The original's store of the buffer's own address into a free frame slot is not
     * reproduced: nothing reads that slot. */
    int32_t teamMax = 0;
    for (int32_t i = 0; i < CGameSettings::Current()->m_playerCount; ++i) {
        if (CGameSettings::Current()->m_1a0[i] != 0)
            continue;

        /* the original pushes the player type first, then builds the name in a frame temporary that is never destroyed */
        const int32_t playerType = CGameSettings::Current()->m_playerType[i];
        msvc6::Opaque<0x10> nameBuffer;
        reinterpret_cast<PlayerNameFn>(kPlayerNameFn)(CGameSettings::Current(), &nameBuffer, i);

        const CGameSettings *s = CGameSettings::Current();
        reinterpret_cast<StartSetupFn>(kStartSetupFn)(s->m_race[i], s->m_startX[i], s->m_startY[i], s->m_slot[i], s->m_address[i],
                                                      nameBuffer, playerType);

        const int32_t team = CGameSettings::Current()->m_team[i];
        const int32_t clamped = (team <= kMaxTeam) ? team : 0;
        if (clamped > teamMax)
            teamMax = clamped;
    }

    /* the original calls Query (0x4F13F0) here; its bool is not used */
    S4R_CPlayerManager_Query();

    CGameSettings::MarkTeams(teamMax, marks);

    /* pass 2: a team with no slot (marks zero) is removed from the numbering and the teams above it move down */
    for (int32_t i = 0; i <= teamMax; ++i) {
        if (marks[i] == 0) {
            CGameSettings::DecrementTeamsAbove(i);
            --teamMax;
            CGameSettings::MarkTeams(teamMax, marks);
        }
    }

    S4R_PlayerTeams_Reset();

    /* pass 3: every unflagged slot i (1-based player i + 1) gets team m_team[i] + 1 in PlayerTeams */
    for (int32_t i = 0; i < CGameSettings::Current()->m_playerCount; ++i) {
        if (CGameSettings::Current()->m_1a0[i] != 0)
            continue;
        const int32_t team = CGameSettings::Current()->m_team[i];
        S4R_PlayerTeams_SetPlayerTeam(i + 1, team + 1);
    }

    reinterpret_cast<PlayerTeamsPassFn>(kPlayerTeamsPassFn)();
}

} /* namespace */

} /* namespace game */

/* 0x4E5390 (cdecl, no arguments; ret 0): the hook thunk of SetupPlayers */
void CC_CDECL S4R_CGameSettings_SetupPlayers_4E5390(void)
{
    game::SetupPlayers();
    S4R_NO_TAIL_JUMP();
}
