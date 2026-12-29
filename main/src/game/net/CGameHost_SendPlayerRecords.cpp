/**
 * @file CGameHost_SendPlayerRecords.cpp
 * @brief CGameHost: builds the lobby record (0x77 bytes, SLobbyRecord) of every player from the game settings and sends it
 *        to each client
 * @details
 *   CGameHost (CGameHost.hpp): 0x577ED0 (thiscall, one stack argument: the deliver-async flag; ret 4; no result). Callers:
 *   OnRefreshSlots (0x577E50, flag 0) and 0x579350 (flag 1). CGameHost_LobbyRecord.cpp (0x578F90) reads the record back.
 *   Per player i below m_playerCount (the loop re-reads the count and the settings each time, as the original does):
 *     - the record is zeroed, +0 = the flag byte, +1 = openSlotCount, +2 = m_sessionPlayerCount, +3 = i;
 *     - +5 = name 1 (m_playerName[i], or the empty string when it has no buffer), 0x40 units bounded copy;
 *     - +0x45 = name 2 (CopyPlayerName2(i), or the empty string), 0x0C units bounded copy; the temporary is released;
 *     - the per-player fields of SLobbyRecord, then the game-wide ones;
 *     - SendToEachClient(kind, record, 0x77, no extra, 0, sendMode) with kind 0x408 when the flag is nonzero, else 0x402,
 *       and sendMode 1 when the flag is nonzero, else 0.
 *   The original passes sendMode as a dword whose upper bytes are stack garbage (only its low byte is set by setne); here
 *   it is exactly 0 or 1.
 *   Bugs of the original: none found. Each name copy writes its units up to the count minus one, then the terminator; the
 *   record is zeroed before every send, so the units after the terminator are zero as in the original. Name 1 (64 units)
 *   reaches past the record's end into the original's stack, which is not sent; the buffer here is large enough for that.
 */
#include "s4.h"
#include "game/CGameSettings.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/SLobbyRecord.hpp"
#include "util/BoundedCopy.hpp"

namespace {

/* the record is sent as 0x77 bytes; name 1 is copied up to 0x3F units (0x7E bytes) from +5 and ends at +0x84 at most */
constexpr uint32_t kRecordBufferBytes = 0x90;
constexpr uint32_t kRecordBytes = 0x77;
constexpr uint32_t kNameOneUnits = 0x40;
constexpr uint32_t kNameTwoUnits = 0x0C;
constexpr int32_t  kKindPlain = 0x402;
constexpr int32_t  kKindDeliverAsync = 0x408;

} /* namespace */

/* 0x577ED0 (thiscall, one stack argument: the flag; ret 4; no result) */
void game::net::CGameHost::SendLobbyPlayerRecords(uint32_t deliverAsync)
{
    const bool deliverAsyncSet = deliverAsync != 0;
    const int32_t kind = deliverAsyncSet ? kKindDeliverAsync : kKindPlain;
    const uint32_t sendMode = deliverAsyncSet ? 1u : 0u;

    for (int32_t playerIndex = 0; playerIndex < CGameSettings::Current()->m_playerCount; ++playerIndex) {
        CGameSettings *const settings = CGameSettings::Current();

        uint8_t buffer[kRecordBufferBytes];
        __builtin_memset(buffer, 0, sizeof buffer);
        SLobbyRecord *const record = reinterpret_cast<SLobbyRecord *>(buffer);

        record->flag = static_cast<uint8_t>(deliverAsync);
        record->openSlotCount = static_cast<uint8_t>(settings->openSlotCount);
        record->sessionPlayers = static_cast<uint8_t>(settings->m_sessionPlayerCount);
        record->playerIndex = static_cast<uint8_t>(playerIndex);

        /* name 1 at +5: the player's own name buffer (m_playerName[i]); the empty string when it has no buffer */
        const wchar_t *firstName = settings->m_playerName[playerIndex].ptr != nullptr
                                       ? settings->m_playerName[playerIndex].ptr
                                       : MsvcWString_Nullstr;
        util::BoundedCopy::Words(reinterpret_cast<uint16_t *>(record->pad05),
                                 reinterpret_cast<const uint16_t *>(firstName), kNameOneUnits);

        /* name 2 at +0x45 (pad05 + 0x40): CopyPlayerName2 returns a temporary that is released after the copy */
        msvc6::MsvcWString secondName;
        settings->CopyPlayerName2(&secondName, playerIndex);
        const wchar_t *secondText = secondName.ptr != nullptr ? secondName.ptr : MsvcWString_Nullstr;
        util::BoundedCopy::Words(reinterpret_cast<uint16_t *>(record->pad05 + 0x40),
                                 reinterpret_cast<const uint16_t *>(secondText), kNameTwoUnits);
        secondName.ReleaseShared();

        /* per-player fields (the settings arrays are indexed by the player) */
        record->address = static_cast<uint32_t>(settings->m_address[playerIndex]);
        record->dbPlayerId = static_cast<uint32_t>(settings->m_dbPlayerId[playerIndex]);
        record->race = static_cast<uint8_t>(settings->m_race[playerIndex]);
        record->slot = static_cast<uint8_t>(settings->m_slot[playerIndex]);
        record->m158 = static_cast<uint8_t>(settings->m_158[playerIndex]);
        record->team = static_cast<uint8_t>(settings->m_team[playerIndex]);
        record->playerType = static_cast<uint8_t>(settings->m_playerType[playerIndex]);
        record->closed = settings->m_1a0[playerIndex];
        record->choiceValue = static_cast<uint8_t>(settings->m_1ac[playerIndex]);
        record->slotOfPlayer = static_cast<uint32_t>(settings->m_21c[playerIndex]);

        /* game-wide fields */
        record->startResourceLevel = static_cast<uint8_t>(settings->m_startResourceLevel);
        record->m30c = static_cast<uint8_t>(settings->m_30c);
        record->head = static_cast<uint32_t>(settings->m_2d4);
        record->word66 = settings->m_2d8;
        record->byte68 = settings->m_2da;
        record->timeDelayMs = static_cast<uint16_t>(settings->timeDelayMs);
        record->dbGameId = static_cast<uint32_t>(settings->m_dbGameId);
        record->addOnFlags = settings->addOnFlags;

        SendToEachClient(kind, record, kRecordBytes, nullptr, 0, sendMode);
    }
}

void CC_THISCALL S4R_CGameHost_SendLobbyPlayerRecords(game::net::CGameHost *self, uint32_t deliverAsync)
{
    self->SendLobbyPlayerRecords(deliverAsync);
    S4R_NO_TAIL_JUMP();
}
