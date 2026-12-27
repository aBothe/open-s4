/* game/unnamed/StaticStringsAt7B75D8.hpp - the strings of the static object at 0x7B75D8 (no class name is known; the name is
   its address). Its destructor 0x4CBE50 is the atexit entry of the static (the wrapper at 0x4CBE40 loads ECX). */
#ifndef S4R_GAME_UNNAMED_STATICSTRINGSAT7B75D8_HPP
#define S4R_GAME_UNNAMED_STATICSTRINGSAT7B75D8_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::unnamed {

struct StaticStringsAt7B75D8 {
    uint8_t            unknown00[0x10];
    msvc6::MsvcWString wideStringAt10; /* +0x10: wide */
    msvc6::MsvcString  stringAt20;     /* +0x20: narrow */

    /* 0x4CBE50 (thiscall, no arguments; ret 0): releases the strings in the original's order (+0x20, +0x10) */
    void Destroy();

    /* 0x4CBEC0 (thiscall, no arguments; ret 0): the two strings get the allocator byte of the object's address (the top byte
       of ecx), then ptr, len and res are zero */
    void Construct();
};

static_assert(offsetof(StaticStringsAt7B75D8, wideStringAt10) == 0x10, "wideStringAt10");
static_assert(offsetof(StaticStringsAt7B75D8, stringAt20) == 0x20, "stringAt20");

} /* namespace game::unnamed */

/* hook thunk of StaticStringsAt7B75D8::Destroy (0x4CBE50) */
void CC_THISCALL S4R_StaticStringsAt7B75D8_Destroy(game::unnamed::StaticStringsAt7B75D8 *self);
/* hook thunk of StaticStringsAt7B75D8::Construct (0x4CBEC0) */
void CC_THISCALL S4R_StaticStringsAt7B75D8_Construct(game::unnamed::StaticStringsAt7B75D8 *self);

#endif
