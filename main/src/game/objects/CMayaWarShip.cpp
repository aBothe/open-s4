/**
 * @file CMayaWarShip.cpp
 * @brief CMayaWarShip (CMayaWarShip.hpp): the Maya kind's getter.
 */
#include "s4.h"
#include "game/objects/CMayaWarShip.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

/* 0x46DB70 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C518. */
uint32_t CMayaWarShip::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C518);
}

/* 0x46DB80 (thiscall, no arguments; ret 0): ReturnEight. The original is mov eax, 8; ret. */
uint32_t CMayaWarShip::ReturnEight()
{
    return 8u;
}

/* 0x46DB90 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is CWarShip::DtorBody (0x46CF60,
   reached through the jump at 0x46DBB0); the free is the helper 0x46D170, called by address. */
void *CMayaWarShip::DeletingDestructor(uint32_t flags)
{
    reinterpret_cast<CWarShip *>(this)->DtorBody();
    if (flags & 1u)
        ((void(CC_CDECL *)(void *))0x0046D170)(this);
    return this;
}

} /* namespace game::simulation */

void *CC_THISCALL S4R_CMayaWarShip_DeletingDestructor(game::simulation::CMayaWarShip *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

uint32_t CC_THISCALL S4R_CMayaWarShip_ReturnKindWord(game::simulation::CMayaWarShip *self)
{
    return self->ReturnKindWord();
}

uint32_t CC_THISCALL S4R_CMayaWarShip_ReturnEight(game::simulation::CMayaWarShip *self)
{
    const uint32_t result = self->ReturnEight();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

void game::simulation::CMayaWarShip::Save(msvc6::OStream &stream)
{
    reinterpret_cast<game::simulation::CWarShip *>(this)->SaveKindRecord(stream);
}

void CC_THISCALL S4R_CMayaWarShip_Save(game::simulation::CMayaWarShip *self, msvc6::OStream *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}
