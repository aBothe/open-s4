/* game/states/lobby/CMapEntry.hpp - CMapEntry */
#ifndef S4R_GAME_STATES_LOBBY_CMAPENTRY_HPP
#define S4R_GAME_STATES_LOBBY_CMAPENTRY_HPP

#include <stddef.h>
#include "msvc6.h"

namespace game::states::lobby {

/* one entry of the map list (0x58 bytes, from the scanner's new(0x58)). The three strings are released by the list
 * clear; the meaning of the strings and of the words between them is not verified (the scanner is not rebuilt). */
struct CMapEntry {
    msvc6::MsvcString strA;   /* +0x00 (the ptr at +0x04) */
    msvc6::MsvcString strB;   /* +0x10 (the ptr at +0x14) */
    /* +0x20 .. +0x47: the sort keys of the map list comparator (CStateLobbyMapSettings::CompareEntries). The names are guesses
     * from that comparator; the scanner that writes them is not rebuilt. */
    uint32_t          key20;       /* +0x20: a signed key (compared with a signed less-or-equal) */
    uint32_t          key24;       /* +0x24: a signed key (compared with a signed less-or-equal) */
    uint8_t           raw28[0x08]; /* +0x28 .. +0x2F: not read by the comparator */
    uint8_t           flag30;      /* +0x30: an unsigned byte key */
    uint8_t           flag31;      /* +0x31: an unsigned byte key (used when the global flag is 0) */
    uint8_t           raw32;       /* +0x32: not read by the comparator */
    uint8_t           flag33;      /* +0x33: an unsigned byte key (used when the global flag is not 0) */
    uint8_t           raw34[0x14]; /* +0x34 .. +0x47: not read by the comparator */
    msvc6::MsvcString strC;   /* +0x48 (the ptr at +0x4C) */
};
static_assert(sizeof(CMapEntry) == 0x58, "CMapEntry is 0x58 bytes");
static_assert(offsetof(CMapEntry, strB) == 0x10, "CMapEntry::strB");
static_assert(offsetof(CMapEntry, key20) == 0x20, "CMapEntry::key20");
static_assert(offsetof(CMapEntry, key24) == 0x24, "CMapEntry::key24");
static_assert(offsetof(CMapEntry, flag30) == 0x30, "CMapEntry::flag30");
static_assert(offsetof(CMapEntry, flag31) == 0x31, "CMapEntry::flag31");
static_assert(offsetof(CMapEntry, flag33) == 0x33, "CMapEntry::flag33");
static_assert(offsetof(CMapEntry, strC) == 0x48, "CMapEntry::strC");

} /* namespace game::states::lobby */

#endif
