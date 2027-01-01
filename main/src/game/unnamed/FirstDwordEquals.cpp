/**
 * @file FirstDwordEquals.cpp
 * @brief game::unnamed::FirstDwordEquals (FirstDwordEquals.hpp): compares the first dword of two objects.
 */
#include "msvc6.h"
#include "game/unnamed/FirstDwordEquals.hpp"

namespace game::unnamed {

/* 0x48D8B0 (thiscall; ret 4): eax = [self]; esi = [other]; al = (eax == esi) */
bool FirstDwordEquals(const void *self, const void *other)
{
    const uint32_t selfFirstDword = *static_cast<const uint32_t *>(self);
    const uint32_t otherFirstDword = *static_cast<const uint32_t *>(other);
    return selfFirstDword == otherFirstDword;
}

} /* namespace game::unnamed */

bool CC_THISCALL S4R_FirstDwordEquals_48D8B0(void *self, const void *other)
{
    const bool equal = game::unnamed::FirstDwordEquals(self, other);
    S4R_NO_TAIL_JUMP();
    return equal;
}
