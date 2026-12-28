/* game/unnamed/FirstDwordEquals.hpp - compares the first dword of this object with the first dword of another (no class is known
 * for either: the name describes the code). The original 0x48D8B0 (thiscall, one stack argument: the other object; ret 4; returns al
 * as a bool). It reads [self] and [other] and returns whether they are equal, which for objects with a vtable at +0 means they have
 * the same vtable. */
#ifndef S4R_GAME_UNNAMED_FIRSTDWORDEQUALS_HPP
#define S4R_GAME_UNNAMED_FIRSTDWORDEQUALS_HPP

#include "msvc6.h"

namespace game::unnamed {

bool FirstDwordEquals(const void *self, const void *other);

} /* namespace game::unnamed */

/* hook entry (thiscall, one stack argument; ret 4; the bool is returned in al) */
bool CC_THISCALL S4R_FirstDwordEquals_48D8B0(void *self, const void *other); /* 0x48D8B0 */

#endif
