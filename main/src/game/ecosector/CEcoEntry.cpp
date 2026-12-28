/* game/ecosector/CEcoEntry.cpp - CEcoEntry::SetByte1E (0x49DB70), with its thunk. */
#include "game/ecosector/CEcoEntry.hpp"

namespace game::ecosector {

/* 0x49DB70 (thiscall, one stack argument, ret 4): values below 0 become 0 and values above 0x63 become 0x63. The clamped value
   is stored at +0x1E and returned in eax. */
uint32_t CEcoEntry::SetByte1E(int32_t value)
{
    if (value < 0)
        value = 0;
    else if (value > 0x63)
        value = 0x63;
    limitMargin = static_cast<uint8_t>(value);
    return static_cast<uint32_t>(value);
}

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoEntry_SetByte1E(game::ecosector::CEcoEntry *self, int32_t value)
{
    const uint32_t r = self->SetByte1E(value);
    /* the call is not a tail jump, so the thunk keeps its own ret 4 (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
