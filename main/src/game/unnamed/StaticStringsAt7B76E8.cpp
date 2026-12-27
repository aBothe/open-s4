/* game/unnamed/StaticStringsAt7B76E8.cpp - 0x4D17A0, the destructor of the static object at 0x7B76E8 */
#include "game/unnamed/StaticStringsAt7B76E8.hpp"

namespace game::unnamed {

/* 0x4D17A0: each string releases its buffer through the reference count, then ptr, len and res are cleared */
void StaticStringsAt7B76E8::Destroy()
{
    stringAt54.ReleaseShared();
    wideStringAt44.ReleaseShared();
    stringAt2C.ReleaseShared();
}

} /* namespace game::unnamed */

/* 0x4D17A0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_StaticStringsAt7B76E8_Destroy(game::unnamed::StaticStringsAt7B76E8 *self)
{
    self->Destroy();
    S4R_NO_TAIL_JUMP();
}
