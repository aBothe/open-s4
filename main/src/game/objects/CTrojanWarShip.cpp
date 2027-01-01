/**
 * @file CTrojanWarShip.cpp
 * @brief CTrojanWarShip (CTrojanWarShip.hpp): the Trojan kind's getter.
 */
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/CTrojanWarShip.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

namespace {

/* the kind word of the Trojan warship (the dword at 0x62C51C) */
inline const uint32_t &TrojanKindWord() { return reinterpret_cast<const uint32_t &>(::game::persistence::PersistentClassIds::trojanWarShip); }

}

/* 0x46DCD0 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C51C. */
/* 0x46DD10 (thiscall, one argument: the stream; ret 4; returns this) */
CTrojanWarShip::CTrojanWarShip(io::stream::TextReader &stream) : CWarShip(stream)
{
    /* each kind reads one more version word; a throw runs the base destructor (C++'s cleanup of the base) */
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
}

uint32_t CTrojanWarShip::ReturnKindWord()
{
    return TrojanKindWord();
}

/* 0x46DCE0 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is CWarShip::DtorBody (0x46CF60,
   reached through the jump at 0x46DD00); the free is the helper 0x46D170, called by address. */
void *CTrojanWarShip::DeletingDestructor(uint32_t flags)
{
    this->CTrojanWarShip::~CTrojanWarShip();
    if (flags & 1u)
        CWarShip::FreeBlock(this); /* 0x46D170 */
    return this;
}

} /* namespace game::simulation */

void *CC_THISCALL S4R_CTrojanWarShip_DeletingDestructor(game::simulation::CTrojanWarShip *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CTrojanWarShip_ReturnKindWord(game::simulation::CTrojanWarShip *self)
{
    return self->ReturnKindWord();
}

void game::simulation::CTrojanWarShip::Save(io::stream::TextWriter &stream)
{
    SaveKindRecord(stream);
}

game::simulation::CTrojanWarShip *CC_THISCALL S4R_CTrojanWarShip_ConstructForLoad(game::simulation::CTrojanWarShip *self, void *stream)
{
    game::simulation::CTrojanWarShip *const result = new (self) game::simulation::CTrojanWarShip(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CTrojanWarShip_Save(game::simulation::CTrojanWarShip *self, io::stream::TextWriter *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

/* 0x46DC80 (thiscall, seven stack arguments; ret 0x1C; returns this): the constructor for a new object: CWarShip's
   constructor, then the kind's tables. */
CTrojanWarShip::CTrojanWarShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
    : CWarShip(x, static_cast<int32_t>(y), player, id, type, static_cast<int32_t>(heading), finished)
{
}

} /* namespace game::simulation */

game::simulation::CTrojanWarShip *CC_THISCALL S4R_CTrojanWarShip_Construct(game::simulation::CTrojanWarShip *self, int32_t x, uint32_t y, uint32_t player, uint32_t id,
                                 uint32_t type, uint32_t heading, uint32_t finished)
{
    new (self) game::simulation::CTrojanWarShip(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

namespace game::simulation {

int CTrojanWarShip::SaveClassId() { return static_cast<int>(ReturnKindWord()); }
void CTrojanWarShip::WriteSaveRecord(io::stream::TextWriter &stream) { Save(stream); }

} /* namespace game::simulation */
