/* game/unnamed/StaticStringsAt7B75D8.cpp - 0x4CBE50, the destructor of the static object at 0x7B75D8 */
#include "game/unnamed/StaticStringsAt7B75D8.hpp"

namespace game::unnamed {

/* 0x4CBE50: each string releases its buffer through the reference count, then ptr, len and res are cleared */
void StaticStringsAt7B75D8::Destroy()
{
    stringAt20.ReleaseShared();
    wideStringAt10.ReleaseShared();
}

} /* namespace game::unnamed */

/* 0x4CBE50 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_StaticStringsAt7B75D8_Destroy(game::unnamed::StaticStringsAt7B75D8 *self)
{
    self->Destroy();
    S4R_NO_TAIL_JUMP();
}
