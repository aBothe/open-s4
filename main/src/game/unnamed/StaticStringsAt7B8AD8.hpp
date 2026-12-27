/* game/unnamed/StaticStringsAt7B8AD8.hpp - two strings of the static object at 0x7B8AD8 (no class name is known; the name is
   its address). The object is the address of the system information block (util/SSystemInfo.hpp); the constructor 0x4E26E0
   writes these two strings into it, and the owner is not resolved. The object has no destructor in the port: the width of
   the strings is not known, so both are narrow. The constructor is called through the static wrapper at 0x4E2630 (loads ECX). */
#ifndef S4R_GAME_UNNAMED_STATICSTRINGSAT7B8AD8_HPP
#define S4R_GAME_UNNAMED_STATICSTRINGSAT7B8AD8_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::unnamed {

struct StaticStringsAt7B8AD8 {
    uint8_t           unknown00[0x10];
    msvc6::MsvcString stringAt10; /* +0x10 */
    uint8_t           unknown20[0x24];
    msvc6::MsvcString stringAt44; /* +0x44 */

    /* 0x4E26E0 (thiscall, no arguments; ret 0): both strings get the allocator byte of the object's address, no buffer */
    void Construct();
};

static_assert(offsetof(StaticStringsAt7B8AD8, stringAt10) == 0x10, "stringAt10");
static_assert(offsetof(StaticStringsAt7B8AD8, stringAt44) == 0x44, "stringAt44");

} /* namespace game::unnamed */

/* hook thunk of StaticStringsAt7B8AD8::Construct (0x4E26E0) */
void CC_THISCALL S4R_StaticStringsAt7B8AD8_Construct(game::unnamed::StaticStringsAt7B8AD8 *self);

#endif
