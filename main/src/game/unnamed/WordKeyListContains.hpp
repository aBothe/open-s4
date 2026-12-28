/* game/unnamed/WordKeyListContains.hpp - whether a circular list has a node whose word key equals a dword argument (no class is known;
 * the name describes the code). The original 0x47A2C0 (thiscall, one stack argument: the key; ret 4; returns al as a bool). The list
 * sentinel is the node at this + 4; an empty list returns false. The key is compared as a zero-extended word against the full dword. */
#ifndef S4R_GAME_UNNAMED_WORDKEYLISTCONTAINS_HPP
#define S4R_GAME_UNNAMED_WORDKEYLISTCONTAINS_HPP

#include "msvc6.h"

namespace game::unnamed {

bool WordKeyListContains(void *self, uint32_t key);

} /* namespace game::unnamed */

/* hook entry (thiscall, one stack argument; ret 4; the bool is returned in al) */
bool CC_THISCALL S4R_WordKeyListContains_47A2C0(void *self, uint32_t key); /* 0x47A2C0 */

#endif
