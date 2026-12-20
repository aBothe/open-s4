/**
 * @file CMayaCatapult.cpp
 * @brief CMayaCatapult (CMayaCatapult.hpp): the Maya kind's getter.
 */
#include "s4.h"
#include "game/objects/CMayaCatapult.hpp"

namespace game::simulation {

/* 0x464A00 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C218. */
uint32_t CMayaCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C218);
}

} /* namespace game::simulation */

uint32_t CC_THISCALL S4R_CMayaCatapult_ReturnKindWord(game::simulation::CMayaCatapult *self)
{
    return self->ReturnKindWord();
}
