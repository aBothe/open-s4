/**
 * @file CGameHost_SeatPlayers.cpp
 * @brief CGameHost: seats the local player and then the computer players and the free slots of the game settings
 * @details
 *   CGameHost (CGameHost.hpp): 0x5747F0 (handler table slot 0xF0; thiscall, one stack argument that is not read; ret 4;
 *   al = 1 on every path). The name is a guess from the body. It also runs when a single player random map is started (tools\test\random-map.ps1).
 *   The original's frame holds one SJoiningPlayer-shaped record at a single address; it is reused by every seating below.
 *   In CGameSettings::Current():
 *     1. Unless a loaded save is in campaign mode (m_isSavegame != 0 and m_gameMode == 2):
 *        the local player's name (CConfigManager::CopyPlayerName) goes into the record (31 units, unit 31 zero), the record's
 *        address is the host address (m_hostAddress), m_playerType[0] becomes 1, and CGameSettings::SeatJoiningPlayer(record,
 *        -1) runs.
 *     2. For every slot from 1 below m_sessionPlayerCount: the slot is seated (SeatJoiningPlayer(record, slot)) when its
 *        m_playerType is 2 or 3 (computer), or when it is a free slot (m_isFreeSlot) and the host does not send asynchronously
 *        (CGameHost::deliverAsync is zero). The record gets the slot's name (PlayerNameOf, 31 units) first.
 *     3. Then the list of the send target (+0x0C) gets 0x3F1 with 0 (S4R_ListForward).
 *   The record bytes the original does not write (most of the second half of the record) keep the
 *   stack's old contents, as before; the record is not zeroed here either.
 *   Bugs of the original: none found. In step 2 the name is copied with wcsncpy (31 units) and unit 31 is then set to zero.
 */
#include "s4.h"
#include "CInputProcessor.hpp"
#include "config/CConfigManager.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameSettings_PlayerName.hpp"
#include "game/SJoiningPlayer.hpp"
#include "game/net/CGameHost.hpp"
#include "msvc6_crt.h"
#include "msvc6_string.h"

namespace {

constexpr int32_t kSeatSlotNone = -1;
constexpr int32_t kPlayerTypeComputerLow = 2;
constexpr int32_t kPlayerTypeComputerHigh = 3;
constexpr uint32_t kNameUnits = 0x1F;
constexpr uint32_t kListForwardFirst = 0x3F1;

} /* namespace */

/* 0x5747F0 (thiscall, one stack argument that is not read; ret 4; al = 1). Name is a guess. */
bool game::net::CGameHost::OnSeatPlayers(const void *)
{
    game::SJoiningPlayer joiningPlayer; /* not initialized: the original's frame is not cleared either */

    if (!(CGameSettings::Current()->m_isSavegame != 0 && CGameSettings::Current()->m_gameMode == 2)) {
        /* the local player: the name of the configuration, the host address, player type 1 in slot 0 */
        msvc6::MsvcWString localName;
        config::CConfigManager::CopyPlayerName(&localName);
        const wchar_t *localText = localName.ptr != nullptr ? localName.ptr : MsvcWString_Nullstr;
        crt_wcsncpy(joiningPlayer.name, localText, kNameUnits);
        localName.ReleaseShared();

        CGameSettings *const settings = CGameSettings::Current();
        joiningPlayer.name[31] = 0;
        joiningPlayer.address = settings->m_hostAddress;
        settings->m_playerType[0] = 1;
        game::CGameSettings::SeatJoiningPlayer(&joiningPlayer, kSeatSlotNone);
    }

    for (int32_t slot = 1; slot < CGameSettings::Current()->m_sessionPlayerCount; ++slot) {
        CGameSettings *const settings = CGameSettings::Current();
        const int32_t playerType = settings->m_playerType[slot];
        const bool computer = playerType == kPlayerTypeComputerLow || playerType == kPlayerTypeComputerHigh;
        if (!computer) {
            if (settings->m_isFreeSlot[slot] == 0)
                continue;
            if (deliverAsync != 0)
                continue; /* the host sends asynchronously: free slots are left alone */
        }

        joiningPlayer.address = 0; /* no network address: the listing clears the record's +0x41 */
        msvc6::MsvcWString slotName;
        S4R_CGameSettings_PlayerName(settings, &slotName, slot);
        const wchar_t *slotText = slotName.ptr != nullptr ? slotName.ptr : MsvcWString_Nullstr;
        crt_wcsncpy(joiningPlayer.name, slotText, kNameUnits);
        slotName.ReleaseShared();
        joiningPlayer.name[31] = 0; /* the listing stores a zero word at the record's unit 31 before SeatJoiningPlayer */

        game::CGameSettings::SeatJoiningPlayer(&joiningPlayer, slot);
    }

    S4R_ListForward(sendTarget, kListForwardFirst, 0);
    return true;
}

bool CC_THISCALL S4R_CGameHost_OnSeatPlayers(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnSeatPlayers(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}
