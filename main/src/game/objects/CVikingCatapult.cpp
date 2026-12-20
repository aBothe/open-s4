/**
 * @file CVikingCatapult.cpp
 * @brief CVikingCatapult (CVikingCatapult.hpp): the Viking kind's getter.
 */
#include "s4.h"
#include "game/objects/CVikingCatapult.hpp"
#include "game/objects/CCatapult.hpp"

namespace game::simulation {

/* 0x464780 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C214. */
uint32_t CVikingCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C214);
}

/* 0x4647C0 (thiscall, no arguments; ret 0): DtorBody. A jump to CCatapult::DtorBody (0x463830) with the same this. */
void CVikingCatapult::DtorBody()
{
    reinterpret_cast<CCatapult *>(this)->DtorBody();
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CVikingCatapult_DtorBody(game::simulation::CVikingCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnKindWord(game::simulation::CVikingCatapult *self)
{
    return self->ReturnKindWord();
}
