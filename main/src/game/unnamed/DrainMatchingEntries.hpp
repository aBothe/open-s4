/* game/unnamed/DrainMatchingEntries.hpp - repeatedly looks up an entry of a global table and calls helpers on it until a helper result
 * matches a word of the object (no class is known; the names describe the code). The original 0x49B720 (thiscall, no stack arguments;
 * plain ret; eax is 0 on return). The first call (0x426020, thiscall, two stack arguments: the byte at this + 0x12 and 0x22) gives an
 * index; zero returns 0 at once. The loop reads table 0x738A4C [index] and keeps the entry only when its byte at +0xA is 8; then it
 * calls 0x4202D0 on the entry (thiscall, no arguments) and, when the result equals the word at this + 0x10, calls 0x43AED0 (thiscall,
 * one stack argument) with ecx = [entry + 0x58]. The loop repeats until a callee changes the state; nothing else leaves it. */
#ifndef S4R_GAME_UNNAMED_DRAINMATCHINGENTRIES_HPP
#define S4R_GAME_UNNAMED_DRAINMATCHINGENTRIES_HPP

#include "msvc6.h"

namespace game::unnamed {

uint32_t DrainMatchingEntries(void *self);

} /* namespace game::unnamed */

/* hook entry (thiscall, no stack arguments; plain ret) */
uint32_t CC_THISCALL S4R_DrainMatchingEntries_49B720(void *self); /* 0x49B720 */

#endif
