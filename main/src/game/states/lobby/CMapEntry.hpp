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
    uint8_t           raw20[0x28]; /* +0x20 .. +0x47: words and bytes, written by the scanner (not verified) */
    msvc6::MsvcString strC;   /* +0x48 (the ptr at +0x4C) */
};
static_assert(sizeof(CMapEntry) == 0x58, "CMapEntry is 0x58 bytes");
static_assert(offsetof(CMapEntry, strB) == 0x10, "CMapEntry::strB");
static_assert(offsetof(CMapEntry, strC) == 0x48, "CMapEntry::strC");

} /* namespace game::states::lobby */

#endif
