/**
 * @file CGameHost_LobbyRecord.cpp
 * @brief CGameHost: unpacks a lobby player record (0x77 bytes, SLobbyRecord) into the game settings
 * @details
 *   CGameHost (CGameHost.hpp): 0x578F90 (thiscall, one stack argument: the record; ret 4). Called by OnPlayerCountRecord
 *   (CGameHost_Lobby.cpp) when the record's first byte is 1. The name is a guess; it is not exercised by a test (needs a
 *   multiplayer lobby). 0x577ED0, the builder of the same record, is not ported here.
 *   Stack temporaries (MsvcWString: allocator +0, ptr +4, len +8, res +0xC): the listing writes the low byte of the record
 *   pointer into the allocator byte and zeroes ptr, len and res before each assign. The assign overwrites ptr, len and res,
 *   so the byte is not read by anything.
 */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/net/CClient.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/SLobbyRecord.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"

/* 0x578F90 (thiscall, one stack argument: the record; ret 4; no result). */
void game::net::CGameHost::ApplyLobbyRecord(const SLobbyRecord *record)
{
    CGameSettings *const settings = CGameSettings::Current();
    if (settings->m_hostAddress == 0)
        settings->m_hostAddress = static_cast<int32_t>(clients->first->address); /* the first client's address */

    settings->openSlotCount = record->openSlotCount;
    settings->m_sessionPlayerCount = record->sessionPlayers;

    const uint32_t playerIndex = record->playerIndex;
    const uint8_t  recordLow = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(record));

    /* name 1 -> m_playerName[playerIndex] (std::wstring temporary, then assign(temp, 0, npos) and its release) */
    msvc6::MsvcWString name;
    name.allocator = recordLow; /* listing 0x578F90: the byte goes to +0 (allocator), the ptr slot is zeroed */
    name.ptr = nullptr;
    name.len = 0;
    name.res = 0;
    name.Assign(record->Name());
    settings->m_playerName[playerIndex].Assign(name);
    name.ReleaseShared();

    /* name 2 -> CGameSettings::SetPlayerName2(playerIndex, name) (0x4EFF60), then the release of the temporary */
    msvc6::MsvcWString name2;
    name2.allocator = recordLow; /* listing 0x578F90: same as name (byte at +0, ptr zeroed) */
    name2.ptr = nullptr;
    name2.len = 0;
    name2.res = 0;
    name2.Assign(record->Name2());
    settings->SetPlayerName2(static_cast<int32_t>(playerIndex), name2);
    name2.ReleaseShared();

    /* per-player fields (the index is the record's byte 3) */
    settings->m_team[playerIndex] = record->team;
    settings->m_slot[playerIndex] = record->slot;
    settings->m_158[playerIndex] = record->m158;
    settings->m_address[playerIndex] = static_cast<int32_t>(record->address);
    settings->m_dbPlayerId[playerIndex] = static_cast<int32_t>(record->dbPlayerId);
    settings->m_race[playerIndex] = record->race;
    settings->m_playerType[playerIndex] = record->playerType;
    settings->m_1a0[playerIndex] = record->closed;
    settings->m_1ac[playerIndex] = record->choiceValue;
    settings->m_21c[playerIndex] = static_cast<int32_t>(record->slotOfPlayer);

    /* game-wide fields */
    settings->m_startResourceLevel = static_cast<::game::StartResourceLevel>(record->startResourceLevel);
    settings->m_30c = record->m30c;
    settings->addOnFlags = record->addOnFlags;
    settings->timeDelayMs = record->timeDelayMs;
    settings->m_dbGameId = static_cast<int32_t>(record->dbGameId);
    settings->m_2d4 = static_cast<int32_t>(record->head);
    settings->m_2d8 = record->word66;
    settings->m_2da = record->byte68;

    game::states::lobby::CStateLobbyGameSettings::RedrawStep();
}

void CC_THISCALL S4R_CGameHost_ApplyLobbyRecord(game::net::CGameHost *self, const game::net::SLobbyRecord *record)
{
    self->ApplyLobbyRecord(record);
    S4R_NO_TAIL_JUMP();
}
