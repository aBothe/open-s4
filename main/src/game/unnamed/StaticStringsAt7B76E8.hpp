/* game/unnamed/StaticStringsAt7B76E8.hpp - the strings of the static object at 0x7B76E8 (no class name is known; the name is
   its address). Its destructor 0x4D17A0 is the atexit entry of the static (the wrapper at 0x4D1790 loads ECX). */
#ifndef S4R_GAME_UNNAMED_STATICSTRINGSAT7B76E8_HPP
#define S4R_GAME_UNNAMED_STATICSTRINGSAT7B76E8_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::unnamed {

struct StaticStringsAt7B76E8 {
    uint8_t                unknown00[0x2C];
    msvc6::MsvcString      stringAt2C;      /* +0x2C: narrow */
    uint8_t                unknown3C[8];
    msvc6::MsvcWString     wideStringAt44;  /* +0x44: wide */
    msvc6::MsvcString      stringAt54;      /* +0x54: narrow */

    /* 0x4D17A0 (thiscall, no arguments; ret 0): releases the strings in the original's order (+0x54, +0x44, +0x2C) */
    void Destroy();

    /* 0x4D1840 (thiscall, no arguments; ret 0): the three strings get the allocator byte of the object's address (the top byte
       of ecx), then ptr, len and res are zero */
    void Construct();
};

static_assert(offsetof(StaticStringsAt7B76E8, stringAt2C) == 0x2C, "stringAt2C");
static_assert(offsetof(StaticStringsAt7B76E8, wideStringAt44) == 0x44, "wideStringAt44");
static_assert(offsetof(StaticStringsAt7B76E8, stringAt54) == 0x54, "stringAt54");

} /* namespace game::unnamed */

/* hook thunk of StaticStringsAt7B76E8::Destroy (0x4D17A0) */
void CC_THISCALL S4R_StaticStringsAt7B76E8_Destroy(game::unnamed::StaticStringsAt7B76E8 *self);
/* hook thunk of StaticStringsAt7B76E8::Construct (0x4D1840) */
void CC_THISCALL S4R_StaticStringsAt7B76E8_Construct(game::unnamed::StaticStringsAt7B76E8 *self);

#endif
