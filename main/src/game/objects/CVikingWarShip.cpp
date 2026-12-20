/**
 * @file CVikingWarShip.cpp
 * @brief CVikingWarShip (CVikingWarShip.hpp): the Viking kind's getter.
 */
#include "s4.h"
#include "game/objects/CVikingWarShip.hpp"

namespace game::simulation {

/* 0x46D9A0 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C514. */
uint32_t CVikingWarShip::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C514);
}

} /* namespace game::simulation */

uint32_t CC_THISCALL S4R_CVikingWarShip_ReturnKindWord(game::simulation::CVikingWarShip *self)
{
    return self->ReturnKindWord();
}
