/* game/unnamed/StaticStringsAt7B7618.cpp - 0x4CCF20, the destructor of the static object at 0x7B7618 */
#include "util/ConstructorInitialise.hpp"
#include "game/unnamed/StaticStringsAt7B7618.hpp"

namespace game::unnamed {

/* 0x4CCFF0 (thiscall, no arguments; ret 0): the flag byte is the top byte of ecx; the strings are set in the original's order */
void StaticStringsAt7B7618::Construct()
{
    const uint8_t allocator = util::TopByteOfRegister(reinterpret_cast<uintptr_t>(this));
    util::InitWideString(wideStringAt04, allocator);
    util::InitString(stringAt14, allocator);
    util::InitString(stringAt24, allocator);
    util::InitString(stringAt34, allocator);
}

/* 0x4CCF20: each string releases its buffer through the reference count, then ptr, len and res are cleared */
void StaticStringsAt7B7618::Destroy()
{
    stringAt34.ReleaseShared();
    stringAt24.ReleaseShared();
    stringAt14.ReleaseShared();
    wideStringAt04.ReleaseShared();
}

} /* namespace game::unnamed */

/* 0x4CCF20 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_StaticStringsAt7B7618_Destroy(game::unnamed::StaticStringsAt7B7618 *self)
{
    self->Destroy();
    S4R_NO_TAIL_JUMP();
}

/* 0x4CCFF0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_StaticStringsAt7B7618_Construct(game::unnamed::StaticStringsAt7B7618 *self)
{
    self->Construct();
    S4R_NO_TAIL_JUMP();
}
