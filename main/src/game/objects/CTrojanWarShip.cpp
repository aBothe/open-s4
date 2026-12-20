/**
 * @file CTrojanWarShip.cpp
 * @brief CTrojanWarShip (CTrojanWarShip.hpp): the Trojan kind's getter.
 */
#include "s4.h"
#include "game/objects/CTrojanWarShip.hpp"

namespace game::simulation {

/* 0x46DCD0 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C51C. */
uint32_t CTrojanWarShip::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C51C);
}

} /* namespace game::simulation */

uint32_t CC_THISCALL S4R_CTrojanWarShip_ReturnKindWord(game::simulation::CTrojanWarShip *self)
{
    return self->ReturnKindWord();
}
