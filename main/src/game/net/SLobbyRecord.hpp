/* game/net/SLobbyRecord.hpp - the 0x77-byte player record of the lobby: 0x578F90 unpacks it into the game settings,
 * 0x577ED0 builds it from them (and sends it with SendToEachClient, kind 0x402 or 0x408).
 * Offsets are the record's own. The two wide names are not members: name 1 is a wide string at +5, name 2 at +0x45
 * (both read with wcslen, so their length is not fixed by the record). */
#ifndef S4R_SLOBBYRECORD_HPP
#define S4R_SLOBBYRECORD_HPP

#include <stdint.h>

namespace game::net {

struct __attribute__((packed)) SLobbyRecord {
    uint8_t  flag;            /* +0x00: 1 for a player record (the lobby tests it before 0x578F90) */
    uint8_t  openSlotCount;   /* +0x01: settings openSlotCount (the slots not yet taken) */
    uint8_t  sessionPlayers;  /* +0x02: settings m_sessionPlayerCount */
    uint8_t  playerIndex;     /* +0x03: the slot index of the player (the settings' per-player arrays) */
    uint8_t  unused04;        /* +0x04 */

    /* +0x05: wide name 1 (wcslen), stored as m_playerName[playerIndex] */
    const wchar_t *Name() const { return reinterpret_cast<const wchar_t *>(reinterpret_cast<const uint8_t *>(this) + 0x05); }
    /* +0x45: wide name 2 (wcslen), stored through CGameSettings::SetPlayerName2 */
    const wchar_t *Name2() const { return reinterpret_cast<const wchar_t *>(reinterpret_cast<const uint8_t *>(this) + 0x45); }

    uint8_t  pad05[0x51 - 0x05]; /* +0x05..+0x50: the two names (see Name, Name2), not members */
    uint32_t address;         /* +0x51: settings m_address[playerIndex] */
    uint32_t dbPlayerId;      /* +0x55: settings m_dbPlayerId[playerIndex] */
    uint8_t  race;            /* +0x59: settings m_race[playerIndex] */
    uint8_t  slot;            /* +0x5A: settings m_slot[playerIndex] */
    uint8_t  m158;            /* +0x5B: settings m_158[playerIndex] */
    uint8_t  team;            /* +0x5C: settings m_team[playerIndex] */
    uint8_t  playerType;      /* +0x5D: settings m_playerType[playerIndex] */
    uint8_t  closed;          /* +0x5E: settings m_1a0[playerIndex] (bytes); the lobby slot's closed flag */
    uint8_t  choiceValue;     /* +0x5F: settings m_1ac[playerIndex]; see SLobbyPlayerSlot::choiceValue */
    uint8_t  startResourceLevel; /* +0x60: settings m_startResourceLevel (StartResourceLevel as a byte) */
    uint8_t  m30c;            /* +0x61: settings m_30c */
    uint32_t head;            /* +0x62: settings m_2d4 */
    uint16_t word66;          /* +0x66: settings m_2d8 */
    uint8_t  byte68;          /* +0x68: settings m_2da */
    uint32_t slotOfPlayer;    /* +0x69: settings m_21c[playerIndex] (the player's slot; the name is from its use) */
    uint16_t timeDelayMs;     /* +0x6D: settings timeDelayMs */
    uint32_t dbGameId;        /* +0x6F: settings m_dbGameId */
    uint8_t  addOnFlags;      /* +0x73: settings addOnFlags */
    uint8_t  tail[0x77 - 0x74]; /* +0x74..+0x76 */
};

static_assert(sizeof(SLobbyRecord) == 0x77, "SLobbyRecord: 0x77 bytes (0x577ED0 sends 0x77)");
static_assert(__builtin_offsetof(SLobbyRecord, openSlotCount) == 0x01, "SLobbyRecord::openSlotCount");
static_assert(__builtin_offsetof(SLobbyRecord, playerIndex) == 0x03, "SLobbyRecord::playerIndex");
static_assert(__builtin_offsetof(SLobbyRecord, address) == 0x51, "SLobbyRecord::address");
static_assert(__builtin_offsetof(SLobbyRecord, dbPlayerId) == 0x55, "SLobbyRecord::dbPlayerId");
static_assert(__builtin_offsetof(SLobbyRecord, race) == 0x59, "SLobbyRecord::race");
static_assert(__builtin_offsetof(SLobbyRecord, slot) == 0x5A, "SLobbyRecord::slot");
static_assert(__builtin_offsetof(SLobbyRecord, team) == 0x5C, "SLobbyRecord::team");
static_assert(__builtin_offsetof(SLobbyRecord, m30c) == 0x61, "SLobbyRecord::m30c");
static_assert(__builtin_offsetof(SLobbyRecord, head) == 0x62, "SLobbyRecord::head");
static_assert(__builtin_offsetof(SLobbyRecord, slotOfPlayer) == 0x69, "SLobbyRecord::slotOfPlayer");
static_assert(__builtin_offsetof(SLobbyRecord, dbGameId) == 0x6F, "SLobbyRecord::dbGameId");
static_assert(__builtin_offsetof(SLobbyRecord, addOnFlags) == 0x73, "SLobbyRecord::addOnFlags");
static_assert(__builtin_offsetof(SLobbyRecord, timeDelayMs) == 0x6D, "SLobbyRecord::timeDelayMs");

}

#endif
