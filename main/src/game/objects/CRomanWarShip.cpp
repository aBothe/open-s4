/**
 * @file CRomanWarShip.cpp
 * @brief CRomanWarShip (CRomanWarShip.hpp): vtable slots 0 to 2 of the Roman warship.
 */
#include "s4.h"
#include "game/objects/CRomanWarShip.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

/* 0x46D850 (thiscall, no arguments; ret 0) */
uint32_t CRomanWarShip::ReturnKindWord()
{
    return GAME_VAR(uint32_t, 0x0062C510);
}

/* 0x46D920 (thiscall, one stack argument; ret 4) */
void CRomanWarShip::Save(msvc6::OStream &stream)
{
    reinterpret_cast<CWarShip *>(this)->SaveKindRecord(stream);
}

/* 0x46D860 (thiscall, one stack argument: the flags; ret 4) */
void *CRomanWarShip::DeletingDestructor(uint32_t flags)
{
    reinterpret_cast<CWarShip *>(this)->DtorBody();
    if (flags & 1u)
        game::simulation::CWarShip::FreeBlock(this);
    return this;
}

} /* namespace game::simulation */

uint32_t CC_THISCALL S4R_CRomanWarShip_ReturnKindWord(game::simulation::CRomanWarShip *self)
{
    const uint32_t result = self->ReturnKindWord();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CRomanWarShip_Save(game::simulation::CRomanWarShip *self, msvc6::OStream *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_CRomanWarShip_DeletingDestructor(game::simulation::CRomanWarShip *self, uint32_t flags)
{
    void *const result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
