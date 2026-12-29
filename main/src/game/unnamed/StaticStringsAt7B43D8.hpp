/* game/unnamed/StaticStringsAt7B43D8.hpp - the strings of the static object at 0x7B43D8 (no class name is known; the name is
   its address). Its destructor 0x4C0D90 is the atexit entry of the static (the wrapper at 0x4C0D80 loads ECX). All four
   strings are narrow. */
#ifndef S4R_GAME_UNNAMED_STATICSTRINGSAT7B43D8_HPP
#define S4R_GAME_UNNAMED_STATICSTRINGSAT7B43D8_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::unnamed {

struct StaticStringsAt7B43D8 {
    uint8_t           unknown00[4];
    msvc6::MsvcString stringAt04; /* +0x04 */
    msvc6::MsvcString stringAt14; /* +0x14 */
    msvc6::MsvcString stringAt24; /* +0x24 */
    msvc6::MsvcString stringAt34; /* +0x34 */

    static StaticStringsAt7B43D8 &Instance()
    {
        alignas(4) static uint8_t storage[0x44]{};
        static_assert(sizeof(StaticStringsAt7B43D8) == sizeof storage, "StaticStringsAt7B43D8 size");
        return reinterpret_cast<StaticStringsAt7B43D8 &>(storage);
    }

    /* 0x4C0D90 (thiscall, no arguments; ret 0): releases the strings in the original's order (+0x34, +0x24, +0x14, +0x04) */
    void Destroy();

    /* 0x4C0E60 (thiscall, no arguments; ret 0): the four strings get the allocator byte of the object's address (the top byte
       of ecx), then ptr, len and res are zero */
    void Construct();
};

static_assert(offsetof(StaticStringsAt7B43D8, stringAt04) == 0x04, "stringAt04");
static_assert(offsetof(StaticStringsAt7B43D8, stringAt14) == 0x14, "stringAt14");
static_assert(offsetof(StaticStringsAt7B43D8, stringAt24) == 0x24, "stringAt24");
static_assert(offsetof(StaticStringsAt7B43D8, stringAt34) == 0x34, "stringAt34");

} /* namespace game::unnamed */

/* hook thunk of StaticStringsAt7B43D8::Destroy (0x4C0D90) */
void CC_THISCALL S4R_StaticStringsAt7B43D8_Destroy(game::unnamed::StaticStringsAt7B43D8 *self);
/* hook thunk of StaticStringsAt7B43D8::Construct (0x4C0E60) */
void CC_THISCALL S4R_StaticStringsAt7B43D8_Construct(game::unnamed::StaticStringsAt7B43D8 *self);

#endif
