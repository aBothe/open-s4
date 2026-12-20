/**
 * @file CMayaWarShip.cpp
 * @brief CMayaWarShip (CMayaWarShip.hpp): the Maya kind's getter.
 */
#include "s4.h"
#include "game/objects/CMayaWarShip.hpp"

namespace game::simulation {

/* 0x46DB70 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C518. */
uint32_t CMayaWarShip::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C518);
}

} /* namespace game::simulation */

uint32_t CC_THISCALL S4R_CMayaWarShip_ReturnKindWord(game::simulation::CMayaWarShip *self)
{
    return self->ReturnKindWord();
}
