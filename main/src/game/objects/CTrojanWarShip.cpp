/**
 * @file CTrojanWarShip.cpp
 * @brief CTrojanWarShip (CTrojanWarShip.hpp): the Trojan kind's getter.
 */
#include "s4.h"
#include "game/objects/CTrojanWarShip.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

/* 0x46DCD0 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C51C. */
uint32_t CTrojanWarShip::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C51C);
}

/* 0x46DCE0 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is CWarShip::DtorBody (0x46CF60,
   reached through the jump at 0x46DD00); the free is the helper 0x46D170, called by address. */
void *CTrojanWarShip::DeletingDestructor(uint32_t flags)
{
    reinterpret_cast<CWarShip *>(this)->DtorBody();
    if (flags & 1u)
        ((void(CC_CDECL *)(void *))0x0046D170)(this);
    return this;
}

} /* namespace game::simulation */

void *CC_THISCALL S4R_CTrojanWarShip_DeletingDestructor(game::simulation::CTrojanWarShip *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

uint32_t CC_THISCALL S4R_CTrojanWarShip_ReturnKindWord(game::simulation::CTrojanWarShip *self)
{
    return self->ReturnKindWord();
}

void game::simulation::CTrojanWarShip::Save(msvc6::OStream &stream)
{
    reinterpret_cast<game::simulation::CWarShip *>(this)->SaveKindRecord(stream);
}

void CC_THISCALL S4R_CTrojanWarShip_Save(game::simulation::CTrojanWarShip *self, msvc6::OStream *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}
