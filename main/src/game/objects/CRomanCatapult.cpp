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

/* 0x464580 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C210 (the Roman kind's constant). */
uint32_t CRomanCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C210);
}

/* 0x464590 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is DtorBody (0x4645B0); the free is the
   helper 0x4646F0, called by address. */
void *CRomanCatapult::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if (flags & 1u)
        ((void(CC_CDECL *)(void *))0x004646F0)(this);
    return this;
}

} /* namespace game::simulation */

void *CC_THISCALL S4R_CRomanCatapult_DeletingDestructor(game::simulation::CRomanCatapult *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

uint32_t CC_THISCALL S4R_CRomanCatapult_ReturnKindWord(game::simulation::CRomanCatapult *self)
{
    return self->ReturnKindWord();
}

void CC_THISCALL S4R_CRomanCatapult_DtorBody(game::simulation::CRomanCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
