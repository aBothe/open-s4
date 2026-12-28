/* game/ai/NearestKeyedEntry.hpp - the search for the nearest entry of a list whose cell record has a given key (0x508BB0, cdecl,
   six arguments: listArgument and listSecondArgument (the list head index 0x426020 on the object 0x6E4F80), x, y, the key and the output; plain ret; returns
   al: 1 when an entry was found, else 0). The name is a guess from the code. Namespace game::ai. */
#ifndef S4R_GAME_AI_NEARESTKEYEDENTRY_HPP
#define S4R_GAME_AI_NEARESTKEYEDENTRY_HPP

#include "msvc6.h"

namespace game::ai {
/* 0x508BB0: the list head is 0x426020 (thiscall on 0x6E4F80, arguments listArgument and listSecondArgument). Each entry of the list (the object table 0x738A4C,
   KeyedObjectEntry, the next id at +0x2A) whose cell's table-A word (0x9A4124) selects a record (0x9040FC + 20 * word) with the low
   word equal to the key is measured: the distance is HexDistance(low word of the anchor - x, low word of the anchor - y). The smallest
   distance below 0x4000 wins (the first one on a tie); the output gets {id, anchor low, anchor high, cell low, cell high, distance}.
   Without a winner the output's first dword is 0 and the result is 0. */
uint8_t FindNearestKeyedEntry(uint32_t listArgument, uint32_t listSecondArgument, uint32_t x, uint32_t y, uint32_t key, uint32_t *out);
}

/* the hook entry (cdecl, six arguments; the result is al) */
uint8_t CC_CDECL S4R_FindNearestKeyedEntry(uint32_t listArgument, uint32_t listSecondArgument, uint32_t x, uint32_t y, uint32_t key, uint32_t *out); /* 0x508BB0 */

#endif
