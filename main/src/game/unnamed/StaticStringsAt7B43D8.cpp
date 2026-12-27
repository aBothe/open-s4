/* game/unnamed/StaticStringsAt7B43D8.cpp - 0x4C0D90, the destructor of the static object at 0x7B43D8 */
#include "game/unnamed/StaticStringsAt7B43D8.hpp"

namespace game::unnamed {

/* 0x4C0D90: each string releases its buffer through the reference count, then ptr, len and res are cleared */
void StaticStringsAt7B43D8::Destroy()
{
    stringAt34.ReleaseShared();
    stringAt24.ReleaseShared();
    stringAt14.ReleaseShared();
    stringAt04.ReleaseShared();
}

} /* namespace game::unnamed */

/* 0x4C0D90 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_StaticStringsAt7B43D8_Destroy(game::unnamed::StaticStringsAt7B43D8 *self)
{
    self->Destroy();
    S4R_NO_TAIL_JUMP();
}
