/* game/states/lobby/CMapEntry.hpp - CMapEntry */
#ifndef S4R_GAME_STATES_LOBBY_CMAPENTRY_HPP
#define S4R_GAME_STATES_LOBBY_CMAPENTRY_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/StartResourceLevel.hpp"

namespace game::states::lobby {

/* one entry of the map list (0x58 bytes, from the scanner's new(0x58)). The three strings are released by the list
 * clear. The fields after +0x20 are named from the scanner (0x4D1DF0) and SelectEntry (0x4D31C0), written from their listings. */
struct CMapEntry {
    msvc6::MsvcString strA;   /* +0x00 (the ptr at +0x04) */
    msvc6::MsvcString strB;   /* +0x10 (the ptr at +0x14) */
    /* +0x20 .. +0x47: the sort keys of the map list comparator (CStateLobbyMapSettings::CompareEntries). The names are guesses
     * from that comparator; the scanner that writes them is not rebuilt. */
    uint32_t          key20;       /* +0x20: a signed key (compared with a signed less-or-equal) */
    uint32_t          key24;       /* +0x24: a signed key (compared with a signed less-or-equal) */
    uint32_t          playerCount; /* +0x28: the player count of the settings (a copy of key20) */
    int32_t           cycle;       /* +0x2C: the cycle value of the settings (+0x30C) */
    uint8_t           flag30;      /* +0x30: an unsigned byte key (settings +0x313) */
    uint8_t           flag31;      /* +0x31: an unsigned byte key (settings +0x312 when the global flag is 0, else 0) */
    uint8_t           flag32;      /* +0x32: settings +0x310; not read by the comparator */
    uint8_t           flag33;      /* +0x33: an unsigned byte key (settings +0x311; used when the global flag is not 0) */
    uint8_t           flag34;      /* +0x34: settings +0x314 */
    uint8_t           flag35;      /* +0x35: 0 (the scanner) */
    uint8_t           listAsMultiplayer; /* +0x36: settings +0x308 (the multiplayer list flag) */
    uint8_t           cycleA;      /* +0x37: 0 when settings +0x317 and +0x318 are both set */
    uint8_t           cycleB;      /* +0x38: 1 when settings +0x317 is 0 */
    uint8_t           cycleC;      /* +0x39: 1 when settings +0x316 is 0 */
    uint32_t          reserved3C;  /* +0x3C: 0 (the scanner) */
    int32_t           setupCount;  /* +0x40: settings +0x31C */
    ::game::StartResourceLevel startResourceLevel;   /* +0x44: settings +0x28 */
    msvc6::MsvcString strC;   /* +0x48 (the ptr at +0x4C): the player text of the settings (+0x2C4) */
};
static_assert(sizeof(CMapEntry) == 0x58, "CMapEntry is 0x58 bytes");
static_assert(offsetof(CMapEntry, strB) == 0x10, "CMapEntry::strB");
static_assert(offsetof(CMapEntry, key20) == 0x20, "CMapEntry::key20");
static_assert(offsetof(CMapEntry, key24) == 0x24, "CMapEntry::key24");
static_assert(offsetof(CMapEntry, flag30) == 0x30, "CMapEntry::flag30");
static_assert(offsetof(CMapEntry, flag31) == 0x31, "CMapEntry::flag31");
static_assert(offsetof(CMapEntry, flag33) == 0x33, "CMapEntry::flag33");
static_assert(offsetof(CMapEntry, strC) == 0x48, "CMapEntry::strC");
static_assert(offsetof(CMapEntry, playerCount) == 0x28, "CMapEntry::playerCount");
static_assert(offsetof(CMapEntry, cycle) == 0x2C, "CMapEntry::cycle");
static_assert(offsetof(CMapEntry, listAsMultiplayer) == 0x36, "CMapEntry::listAsMultiplayer");
static_assert(offsetof(CMapEntry, cycleA) == 0x37, "CMapEntry::cycleA");
static_assert(offsetof(CMapEntry, cycleC) == 0x39, "CMapEntry::cycleC");
static_assert(offsetof(CMapEntry, setupCount) == 0x40, "CMapEntry::setupCount");
static_assert(offsetof(CMapEntry, startResourceLevel) == 0x44, "CMapEntry::startResourceLevel");

} /* namespace game::states::lobby */

#endif
