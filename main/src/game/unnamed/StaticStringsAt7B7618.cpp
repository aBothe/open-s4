/* game/unnamed/StaticStringsAt7B7618.cpp - 0x4CCF20, the destructor of the static object at 0x7B7618 */
#include "game/unnamed/StaticStringsAt7B7618.hpp"

namespace game::unnamed {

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
