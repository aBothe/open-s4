/**
 * @file CVikingWarShip.cpp
 * @brief CVikingWarShip (CVikingWarShip.hpp): the Viking kind's getter.
 */
#include "s4.h"
#include "game/objects/CVikingWarShip.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

/* 0x46D9A0 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C514. */
uint32_t CVikingWarShip::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C514);
}

/* 0x46D9C0 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is CWarShip::DtorBody (0x46CF60,
   reached through the jump at 0x46D9E0); the free is the helper 0x46D170, called by address. */
void *CVikingWarShip::DeletingDestructor(uint32_t flags)
{
    reinterpret_cast<CWarShip *>(this)->DtorBody();
    if (flags & 1u)
        ((void(CC_CDECL *)(void *))0x0046D170)(this);
    return this;
}

} /* namespace game::simulation */

void *CC_THISCALL S4R_CVikingWarShip_DeletingDestructor(game::simulation::CVikingWarShip *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

uint32_t CC_THISCALL S4R_CVikingWarShip_ReturnKindWord(game::simulation::CVikingWarShip *self)
{
    return self->ReturnKindWord();
}
