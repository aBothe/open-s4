/**
 * @file CRomanWarShip.cpp
 * @brief CRomanWarShip (CRomanWarShip.hpp): vtable slots 0 to 2 of the Roman warship.
 */
#include "s4.h"
#include "game/objects/CRomanWarShip.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

/* 0x46D890 (thiscall, one argument: the stream; ret 4; returns this) */
CRomanWarShip *CRomanWarShip::ConstructForLoad(msvc6::IStream &stream)
{
    reinterpret_cast<CWarShip *>(this)->LoadKindRecord(stream, 0x005CB34Cu, 0x005CB334u);
    return this;
}

/* 0x46D850 (thiscall, no arguments; ret 0) */
uint32_t CRomanWarShip::ReturnKindWord()
{
    return Global62C510();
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

game::simulation::CRomanWarShip *CC_THISCALL S4R_CRomanWarShip_ConstructForLoad(game::simulation::CRomanWarShip *self, void *stream)
{
    game::simulation::CRomanWarShip *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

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
namespace game::simulation {

/* 0x0046D800 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The warship constructor 0x46CE80 runs first
   on this (called by address); then the vtables are stored as the original does. */
CRomanWarShip *CRomanWarShip::Construct(int32_t id, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6,
                  uint32_t runSlot47Flag)
{
    reinterpret_cast<game::simulation::CWarShip *>(this)->Construct(id, arg2, arg3, arg4, arg5, arg6, runSlot47Flag);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005CB34C);
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xA8) = reinterpret_cast<void *>(0x005CB334);
    return this;
}

} /* namespace game::simulation */

game::simulation::CRomanWarShip *CC_THISCALL S4R_CRomanWarShip_Construct(game::simulation::CRomanWarShip *self, int32_t id, uint32_t arg2, uint32_t arg3,
                                                   uint32_t arg4, uint32_t arg5, uint32_t arg6, uint32_t runSlot47Flag)
{
    self->Construct(id, arg2, arg3, arg4, arg5, arg6, runSlot47Flag);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}
