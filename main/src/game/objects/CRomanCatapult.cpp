/**
 * @file CRomanCatapult.cpp
 * @brief CRomanCatapult (CRomanCatapult.hpp): the Roman kind's body, forwarded to the CCatapult base body.
 */
#include "s4.h"
#include "game/objects/CCatapult.hpp"
#include "game/objects/CRomanCatapult.hpp"

namespace game::simulation {

/* 0x4645B0 (thiscall, no arguments; ret 0): DtorBody. The original is a jump to 0x463830 (CCatapult::DtorBody) with ecx unchanged,
   so the object is the CCatapult itself. */
void CRomanCatapult::DtorBody()
{
    reinterpret_cast<CCatapult *>(this)->DtorBody();
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CRomanCatapult_DtorBody(game::simulation::CRomanCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
