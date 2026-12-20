/**
 * @file CMayaCatapult.cpp
 * @brief CMayaCatapult (CMayaCatapult.hpp): the Maya kind's getter.
 */
#include "s4.h"
#include "game/objects/CMayaCatapult.hpp"
#include "game/objects/CCatapult.hpp"

namespace game::simulation {

/* 0x464A00 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C218. */
uint32_t CMayaCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C218);
}

/* 0x464A40 (thiscall, no arguments; ret 0): DtorBody. A jump to CCatapult::DtorBody (0x463830) with the same this. */
void CMayaCatapult::DtorBody()
{
    reinterpret_cast<CCatapult *>(this)->DtorBody();
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CMayaCatapult_DtorBody(game::simulation::CMayaCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

uint32_t CC_THISCALL S4R_CMayaCatapult_ReturnKindWord(game::simulation::CMayaCatapult *self)
{
    return self->ReturnKindWord();
}
