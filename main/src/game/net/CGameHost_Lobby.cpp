/**
 * @file CGameHost_Lobby.cpp
 * @brief CGameHost: the lobby handlers that clear the second list, count the players and change a player's slot settings
 * @details
 *   CGameHost (CGameHost.hpp): 0x577DB0 (handler table entry 0xA4), 0x5793B0 (entry 0x1C) and 0x57B870 (entry 0xF8).
 *   The names are guesses from the bodies. Not exercised by a test: they need a multiplayer lobby.
 *   0x57A310 is in CGameHost_JoinVersion.cpp, 0x577AD0 in CGameHost_JoinRequest.cpp, 0x57A7A0 in CGameHost_JoinRecord.cpp.
 *   Not ported: 0x5747F0 (player names) and 0x57D0E0 (the GUI walk over the second list).
 */
#include "msvc6.h"
#include "util/Traces.hpp"
#include "game/states/StateFactories.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CGameHost.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/net/SSlotRequest.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "CInputProcessor.hpp"
#include "game/AddOnFlags.hpp"
#include "game/RaceKind.hpp"

/* 0x577DB0 (handler table slot 0xA4; thiscall, one stack argument that is not read; ret 4; al = 0, always false): every node of
   the second list (+0x10C) is erased through EraseListBNode (unlinked, deleted, count down) until the list is empty. Then the
   state 0x4CD040 with parameter 0 is pushed (PushStateInlined) and the list-changed flag is set. */
bool game::net::CGameHost::OnClearListBAndPushState(const void *)
{
    void *const sentinel = listBHead;
    void       *node = static_cast<ListBNode *>(sentinel)->next;
    while (node != sentinel) {
        void *next = nullptr;
        EraseListBNode(&next, node);
        node = next;
    }
    game::CGameStateHandler::PushStateInlined(STATE_NETGAME, 0);
    game::CGameStateHandler::StateListChanged() = 1;
    return false;
}

/* 0x5793B0 (handler table slot 0x1C; thiscall, one stack argument: the message; ret 4; al = 1). When the count of the received
   records (unkBC, +0xBC) is zero, the trace 0x6640C8 is written and the client list is emptied (EraseAt(0) until it has no
   client). With a message, its first ReceivedPayloadLength() bytes are copied to a 0x78-byte record (bug of the original fixed: its
   copy had no bound check). When the record's first byte is 1, 0x578F90 (original, thiscall, one argument: the record; ret 4) runs,
   the settings' openSlotCount gets record byte 1 and m_sessionPlayerCount gets record byte 2, and unkBC goes up by one. Last, when
   unkBC equals m_sessionPlayerCount, the send target gets 0x407 through S4R_ListForward (with 0). The compare also runs
   without a message. */
bool game::net::CGameHost::OnPlayerCountRecord(const void *message)
{
    if (unkBC == 0) {
        S4R_Trace("GameHost.cpp: Clearing client list...");
        while (clients->Count() != 0)
            clients->EraseAt(0);
    }
    uint8_t record[0x78];
    if (message != nullptr) {
        const uint16_t length = static_cast<uint16_t>(ReceivedPayloadLength());
        __builtin_memcpy(record, message, length < sizeof(record) ? length : sizeof(record));
        if (record[0] == 1) {
            S4R_CGameHost_ApplyLobbyRecord(this, reinterpret_cast<const game::net::SLobbyRecord *>(record));
            game::CGameSettings *const settings = game::CGameSettings::Current();
            settings->openSlotCount = record[1];
            settings->m_sessionPlayerCount = record[2];
            ++unkBC;
        }
    }
    if (static_cast<int32_t>(unkBC) == game::CGameSettings::Current()->m_sessionPlayerCount)
        S4R_ListForward(sendTarget, 0x407u, 0u);
    return true;
}

/* 0x57B870 (handler table slot 0xF8; thiscall, one stack argument: the request (game::net::SSlotRequest: slot, kind, value);
   ret 4; al = 1). The kind selects the setting of the slot (the jump table at 0x57BBF0; the table order is not the case order):
     0 team slot m_slot (+0x134): value 6 counts down (-1 gives 7), else up (8 gives 0); repeated until
       CGameSettings::SlotTeamIsUnique accepts the slot.
     1 race m_race (+0x17C), only for a random-race player (m_isRandomRace): value 6 counts down (0 gives 5), else up (5 gives 0).
       The races 3 and 4 are skipped in both directions; 4 is skipped only while the byte 0xA15880 has bit 0 clear (the bit is
       the original's test with bl = 1). The skip loops of the original are kept as they are.
     2 team m_team (+0x80): value 6 counts down (-1 gives m_teamCount - 1); value 7 counts up (m_teamCount gives 0); else nothing.
     4 m_158 (+0x158): value 6 counts down (-1 gives 7), else up (8 gives 0).
     5 m_1ac (+0x1AC): 6 when the value is not zero, else 0.
     9 m_21c (+0x21C): the value is the new slot of the player. When the value equals the player, the entry of the last of the
       first eight entries that holds the player (entry 0 when none does) and the player's own entry get -1; else the player's
       entry gets the value.
   Any other kind is traced (0x664720: the kind, then the slot) and nothing else changes. Every path ends in RedrawStep (0x57D300). */
bool game::net::CGameHost::OnSlotChangeRequest(const void *message)
{
    const SSlotRequest *const request = static_cast<const SSlotRequest *>(message);
    const int32_t             slot = request->slot;
    const int32_t             value = request->value;
    switch (request->kind) {
    case 0:
        do {
            int32_t &teamSlot = game::CGameSettings::Current()->m_slot[slot];
            if (value == 6) {
                if (--teamSlot == -1)
                    teamSlot = 7;
            } else {
                if (++teamSlot == 8)
                    teamSlot = 0;
            }
        } while (!game::CGameSettings::SlotTeamIsUnique(slot));
        break;
    case 1: {
        game::CGameSettings *const settings = game::CGameSettings::Current();
        if (settings->m_isRandomRace[slot] == 0)
            break;
        int32_t &race = settings->m_race[slot];
        if (value == 6) {
            if (race == 0)
                race = 5;
            else
                --race;
            for (;;) {
                if (game::IsRace(race, game::RaceKind::DarkTribe)) {
                    --race;
                    continue;
                }
                if (game::IsRace(race, game::RaceKind::Trojans)) {
                    if ((::AddOnFlags::Bits() & 1) != 0)
                        break;
                    --race;
                    continue;
                }
                break;
            }
        } else {
            if (race == 5)
                race = 0;
            else
                ++race;
            for (;;) {
                if (game::IsRace(race, game::RaceKind::DarkTribe) || game::IsRace(race, game::RaceKind::Trojans)) {
                    if (game::IsRace(race, game::RaceKind::Trojans) && (::AddOnFlags::Bits() & 1) != 0)
                        break;
                    ++race;
                    if (race == 6)
                        race = 0;
                    continue;
                }
                break;
            }
        }
        break;
    }
    case 2: {
        game::CGameSettings *const settings = game::CGameSettings::Current();
        if (value == 6) {
            int32_t &team = settings->m_team[slot];
            if (--team == -1)
                team = settings->m_teamCount - 1;
        } else if (value == 7) {
            int32_t &team = settings->m_team[slot];
            if (++team == settings->m_teamCount)
                team = 0;
        }
        break;
    }
    case 4: {
        int32_t &count = game::CGameSettings::Current()->m_158[slot];
        if (value == 6) {
            --count;
            if (game::CGameSettings::Current()->m_158[slot] == -1)
                game::CGameSettings::Current()->m_158[slot] = 7;
        } else {
            if (++count == 8)
                count = 0;
        }
        break;
    }
    case 5:
        game::CGameSettings::Current()->m_1ac[slot] = value != 0 ? 6 : 0;
        break;
    case 9: {
        game::CGameSettings *const settings = game::CGameSettings::Current();
        int32_t                    found = 0;
        for (int32_t i = 0; i < 8; ++i) {
            if (settings->m_21c[i] == slot)
                found = i;
        }
        if (slot == value) {
            settings->m_21c[found] = -1;
            settings->m_21c[slot] = -1;
        } else {
            settings->m_21c[slot] = value;
        }
        break;
    }
    default:
        S4R_Trace("GameHost: Invalid Change Type %d from Slot %d!", request->kind, slot);
        break;
    }
    game::states::lobby::CStateLobbyGameSettings::RedrawStep();
    return true;
}

bool CC_THISCALL S4R_CGameHost_OnClearListBAndPushState(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnClearListBAndPushState(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnPlayerCountRecord(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnPlayerCountRecord(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSlotChangeRequest(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnSlotChangeRequest(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}
