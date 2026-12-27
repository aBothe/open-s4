/* game/unnamed/StaticStringsAt7B7618.hpp - the strings of the static object at 0x7B7618 (no class name is known: the
   object has no vtable and its owner is not identified; the name is its address). Its destructor 0x4CCF20 is the
   atexit entry of the static (the wrapper at 0x4CCF10 loads ECX with the object). */
#ifndef S4R_GAME_UNNAMED_STATICSTRINGSAT7B7618_HPP
#define S4R_GAME_UNNAMED_STATICSTRINGSAT7B7618_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::unnamed {

struct StaticStringsAt7B7618 {
    uint8_t            unknown00[4];
    msvc6::MsvcWString wideStringAt04; /* +0x04: a std::wstring (its count is released as a 2-byte element) */
    msvc6::MsvcString  stringAt14;     /* +0x14 */
    msvc6::MsvcString  stringAt24;     /* +0x24 */
    msvc6::MsvcString  stringAt34;     /* +0x34 */

    /* 0x4CCF20 (thiscall, no arguments; ret 0): releases the strings in the original's order (+0x34, +0x24, +0x14, +0x04) */
    void Destroy();

    /* 0x4CCFF0 (thiscall, no arguments; ret 0): the four strings get the allocator byte of the object's address (the top byte
       of ecx), then ptr, len and res are zero */
    void Construct();
};

static_assert(offsetof(StaticStringsAt7B7618, wideStringAt04) == 0x04, "wideStringAt04");
static_assert(offsetof(StaticStringsAt7B7618, stringAt14) == 0x14, "stringAt14");
static_assert(offsetof(StaticStringsAt7B7618, stringAt24) == 0x24, "stringAt24");
static_assert(offsetof(StaticStringsAt7B7618, stringAt34) == 0x34, "stringAt34");

} /* namespace game::unnamed */

/* hook thunk of StaticStringsAt7B7618::Destroy (0x4CCF20) */
void CC_THISCALL S4R_StaticStringsAt7B7618_Destroy(game::unnamed::StaticStringsAt7B7618 *self);
/* hook thunk of StaticStringsAt7B7618::Construct (0x4CCFF0) */
void CC_THISCALL S4R_StaticStringsAt7B7618_Construct(game::unnamed::StaticStringsAt7B7618 *self);

#endif
