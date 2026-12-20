/**
 * @file CVikingCatapult.cpp
 * @brief CVikingCatapult (CVikingCatapult.hpp): the Viking kind's getter.
 */
#include "s4.h"
#include "game/objects/CVikingCatapult.hpp"

namespace game::simulation {

/* 0x464780 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C214. */
uint32_t CVikingCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C214);
}

} /* namespace game::simulation */

uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnKindWord(game::simulation::CVikingCatapult *self)
{
    return self->ReturnKindWord();
}
