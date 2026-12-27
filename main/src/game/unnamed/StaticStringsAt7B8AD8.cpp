/* game/unnamed/StaticStringsAt7B8AD8.cpp - 0x4E26E0, the constructor of the two strings at 0x7B8AD8 (see the header) */
#include "util/ConstructorInitialise.hpp"
#include "game/unnamed/StaticStringsAt7B8AD8.hpp"

namespace game::unnamed {

/* 0x4E26E0 (thiscall, no arguments; ret 0): the original's flag byte is the top byte of ecx, then ptr, len and res are zero */
void StaticStringsAt7B8AD8::Construct()
{
    const uint8_t allocator = util::TopByteOfRegister(reinterpret_cast<uintptr_t>(this));
    util::InitString(stringAt10, allocator);
    util::InitString(stringAt44, allocator);
}

/* 0x4E2670 (thiscall, no arguments; ret 0): the two strings are released in the order of the original (+0x48, then +0x14) */
void StaticStringsAt7B8AD8::Destruct()
{
    stringAt44.ReleaseShared();
    stringAt10.ReleaseShared();
}

} /* namespace game::unnamed */

/* 0x4E26E0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_StaticStringsAt7B8AD8_Construct(game::unnamed::StaticStringsAt7B8AD8 *self)
{
    self->Construct();
    S4R_NO_TAIL_JUMP();
}

/* 0x4E2670 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_StaticStringsAt7B8AD8_Destruct(game::unnamed::StaticStringsAt7B8AD8 *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}
