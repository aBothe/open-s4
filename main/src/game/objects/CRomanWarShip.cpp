/**
 * @file CRomanWarShip.cpp
 * @brief CRomanWarShip (CRomanWarShip.hpp): vtable slots 0 to 2 of the Roman warship.
 */
#include "msvc6.h"
#include "game/objects/CRomanWarShip.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

/* 0x46D890 (thiscall, one argument: the stream; ret 4; returns this) */
CRomanWarShip::CRomanWarShip(io::stream::TextReader &stream) : CWarShip(stream)
{
    /* each kind reads one more version word; a throw runs the base destructor (C++'s cleanup of the base) */
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
}

/* 0x46D850 (thiscall, no arguments; ret 0) */
uint32_t CRomanWarShip::ReturnKindWord()
{
    return Global62C510();
}

/* 0x46D920 (thiscall, one stack argument; ret 4) */
void CRomanWarShip::Save(io::stream::TextWriter &stream)
{
    SaveKindRecord(stream);
}

/* 0x46D860 (thiscall, one stack argument: the flags; ret 4) */
void *CRomanWarShip::DeletingDestructor(uint32_t flags)
{
    this->CRomanWarShip::~CRomanWarShip();
    if (flags & 1u)
        game::simulation::CWarShip::FreeBlock(this);
    return this;
}

} /* namespace game::simulation */

game::simulation::CRomanWarShip *CC_THISCALL S4R_CRomanWarShip_ConstructForLoad(game::simulation::CRomanWarShip *self, void *stream)
{
    game::simulation::CRomanWarShip *const result = new (self) game::simulation::CRomanWarShip(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

uint32_t CC_THISCALL S4R_CRomanWarShip_ReturnKindWord(game::simulation::CRomanWarShip *self)
{
    const uint32_t result = self->ReturnKindWord();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CRomanWarShip_Save(game::simulation::CRomanWarShip *self, io::stream::TextWriter *stream)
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

/* 0x0046D800 (thiscall, seven stack arguments; ret 0x1C; returns this): the constructor for a new object: CWarShip's
   constructor, then the kind's tables. */
CRomanWarShip::CRomanWarShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
    : CWarShip(x, static_cast<int32_t>(y), player, id, type, static_cast<int32_t>(heading), finished)
{
}

} /* namespace game::simulation */

game::simulation::CRomanWarShip *CC_THISCALL S4R_CRomanWarShip_Construct(game::simulation::CRomanWarShip *self, int32_t x, uint32_t y, uint32_t player,
                                                   uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    new (self) game::simulation::CRomanWarShip(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

namespace game::simulation {

int CRomanWarShip::SaveClassId() { return static_cast<int>(ReturnKindWord()); }
void CRomanWarShip::WriteSaveRecord(io::stream::TextWriter &stream) { Save(stream); }

} /* namespace game::simulation */
