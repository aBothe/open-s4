/* game/unnamed/LookupFieldByKey.hpp - finds a node of a sorted list by a key and returns a dword of the record it leads to (no class is
 * known; the name describes the code). The original 0x488750 (thiscall, two stack arguments: the key and a second argument;
 * ret 8). The list is at this + 4: 0x48E520 (thiscall, one stack argument: the key pointer; ret 4) gives the first node; the end
 * sentinel is the dword at this + 8. If the node is the end, or the key is below its dword at +0xC (signed), the end sentinel is taken.
 * Otherwise 0x48C370 (thiscall, one stack argument: the key pointer; ret 4) gives a record and 0x48D9C0 (thiscall, two stack arguments: an
 * out-pointer slot and a pointer to a copy of the second argument; ret 8) stores a pointer in the out slot. The result is the dword at that pointer + 0x10, or 0 when the
 * end was taken. */
#ifndef S4R_GAME_UNNAMED_LOOKUPFIELDBYKEY_HPP
#define S4R_GAME_UNNAMED_LOOKUPFIELDBYKEY_HPP

#include "msvc6.h"

namespace game::unnamed {

uint32_t LookupFieldByKey(void *self, uint32_t key, uint32_t secondArgument);

} /* namespace game::unnamed */

/* hook entry (thiscall, two stack arguments; ret 8; eax is the result above) */
uint32_t CC_THISCALL S4R_LookupFieldByKey_488750(void *self, uint32_t key, uint32_t secondArgument); /* 0x488750 */

#endif
