/**
 * @file CMayaWarShip.cpp
 * @brief CMayaWarShip (CMayaWarShip.hpp): the Maya kind's getter.
 */
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/CMayaWarShip.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

namespace {

/* the kind word of the Maya warship (the dword at 0x62C518) */
inline const uint32_t &MayaKindWord() { return reinterpret_cast<const uint32_t &>(::game::persistence::PersistentClassIds::mayaWarShip); }

}

/* 0x46DB70 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C518. */
/* 0x46DBC0 (thiscall, one argument: the stream; ret 4; returns this) */
CMayaWarShip::CMayaWarShip(io::stream::TextReader &stream) : CWarShip(stream)
{
    /* each kind reads one more version word; a throw runs the base destructor (C++'s cleanup of the base) */
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
}

uint32_t CMayaWarShip::ReturnKindWord()
{
    return MayaKindWord();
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
    this->CMayaWarShip::~CMayaWarShip();
    if (flags & 1u)
        CWarShip::FreeBlock(this); /* 0x46D170 */
    return this;
}

} /* namespace game::simulation */

void *CC_THISCALL S4R_CMayaWarShip_DeletingDestructor(game::simulation::CMayaWarShip *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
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
    S4R_NO_TAIL_JUMP();
    return result;
}

void game::simulation::CMayaWarShip::Save(io::stream::TextWriter &stream)
{
    SaveKindRecord(stream);
}

game::simulation::CMayaWarShip *CC_THISCALL S4R_CMayaWarShip_ConstructForLoad(game::simulation::CMayaWarShip *self, void *stream)
{
    game::simulation::CMayaWarShip *const result = new (self) game::simulation::CMayaWarShip(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CMayaWarShip_Save(game::simulation::CMayaWarShip *self, io::stream::TextWriter *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

/* 0x46DB20 (thiscall, seven stack arguments; ret 0x1C; returns this): the constructor for a new object: CWarShip's
   constructor, then the kind's tables. */
CMayaWarShip::CMayaWarShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
    : CWarShip(x, static_cast<int32_t>(y), player, id, type, static_cast<int32_t>(heading), finished)
{
}

} /* namespace game::simulation */

game::simulation::CMayaWarShip *CC_THISCALL S4R_CMayaWarShip_Construct(game::simulation::CMayaWarShip *self, int32_t x, uint32_t y, uint32_t player, uint32_t id,
                                 uint32_t type, uint32_t heading, uint32_t finished)
{
    new (self) game::simulation::CMayaWarShip(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

namespace game::simulation {

int CMayaWarShip::SaveClassId() { return static_cast<int>(ReturnKindWord()); }
void CMayaWarShip::WriteSaveRecord(io::stream::TextWriter &stream) { Save(stream); }
uint32_t CMayaWarShip::VirtualClassConstant() { return ReturnEight(); }

} /* namespace game::simulation */
