/**
 * @file CVikingWarShip.cpp
 * @brief CVikingWarShip (CVikingWarShip.hpp): the Viking kind's getter.
 */
#include "config/ConfigVariables.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/objects/CVikingWarShip.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CWarShip.hpp"
#include "game/statistics/CStatistic.hpp"

namespace game::simulation {

/* 0x46D9A0 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C514. */
/* 0x46D9F0 (thiscall, one argument: the stream; ret 4; returns this) */
CVikingWarShip::CVikingWarShip(io::stream::TextReader &stream) : CWarShip(stream)
{
    /* each kind reads one more version word; a throw runs the base destructor (C++'s cleanup of the base) */
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
}

uint32_t CVikingWarShip::ReturnKindWord()
{
    return reinterpret_cast<const uint32_t &>(::game::persistence::PersistentClassIds::vikingWarShip);
}

/* 0x46D9C0 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is CWarShip::DtorBody (0x46CF60,
   reached through the jump at 0x46D9E0); the free is the helper 0x46D170, called by address. */
void *CVikingWarShip::DeletingDestructor(uint32_t flags)
{
    this->CVikingWarShip::~CVikingWarShip();
    if (flags & 1u)
        CWarShip::FreeBlock(this); /* 0x46D170 */
    return this;
}

namespace {

/* the configured shot cost; 1 when it is not positive */
uint32_t StatCountOrOne()
{
    const int32_t n = ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_VikingWarmachineShotCost);
    return n > 0 ? static_cast<uint32_t>(n) : 1u;
}

/* the owner player of the object: the high nibble of the byte at +0x20 (ObjectBase::Player, the object is a CWarShip) */
uint32_t OwnerOf(const CVikingWarShip *self)
{
    return reinterpret_cast<const ObjectBase *>(self)->Player();
}

/* 0x4B72F0 (cdecl, one argument; ret 0): the owner's mana, rebuilt as S4R_PlayerMana (CStatistic.hpp) */
uint32_t OwnerMana(uint32_t player)
{
    return static_cast<uint32_t>(S4R_PlayerMana(static_cast<int>(player)));
}

} /* namespace */

/* 0x46D9B0 (thiscall, one argument, unused; ret 4): nothing (see CVikingWarShip.hpp) */
void CVikingWarShip::NoOpArg(int32_t unused)
{
    (void)unused;
}

/* 0x46DAB0 (thiscall, no arguments; ret 0): see CVikingWarShip.hpp. setae al: only the low byte is the result. */
uint32_t CVikingWarShip::CompareOwnerStat()
{
    const uint32_t n = StatCountOrOne();
    const uint32_t r = OwnerMana(OwnerOf(this));
    const uint32_t flag = (r >= n) ? 1u : 0u;
    return (r & 0xFFFFFF00u) | flag;
}

/* 0x46DAE0 (thiscall, no arguments; ret 0): see CVikingWarShip.hpp. div: unsigned quotient in eax. */
uint32_t CVikingWarShip::OwnerStatShare()
{
    const uint32_t n = StatCountOrOne();
    const uint32_t r = OwnerMana(OwnerOf(this));
    return r / n;
}

/* 0x46DB10 (thiscall, no arguments; ret 0): see CVikingWarShip.hpp */
uint32_t CVikingWarShip::OwnerStatValue()
{
    return game::statistics::CStatistic::SubtractClampedAmount(OwnerOf(this));
}

} /* namespace game::simulation */

void *CC_THISCALL S4R_CVikingWarShip_DeletingDestructor(game::simulation::CVikingWarShip *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CVikingWarShip_ReturnKindWord(game::simulation::CVikingWarShip *self)
{
    return self->ReturnKindWord();
}

void CC_THISCALL S4R_CVikingWarShip_NoOpArg(game::simulation::CVikingWarShip *self, int32_t unused)
{
    self->NoOpArg(unused);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_CVikingWarShip_CompareOwnerStat(game::simulation::CVikingWarShip *self)
{
    const uint32_t result = self->CompareOwnerStat();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CVikingWarShip_OwnerStatShare(game::simulation::CVikingWarShip *self)
{
    const uint32_t result = self->OwnerStatShare();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CVikingWarShip_OwnerStatValue(game::simulation::CVikingWarShip *self)
{
    const uint32_t result = self->OwnerStatValue();
    S4R_NO_TAIL_JUMP();
    return result;
}

void game::simulation::CVikingWarShip::Save(io::stream::TextWriter &stream)
{
    SaveKindRecord(stream);
}

game::simulation::CVikingWarShip *CC_THISCALL S4R_CVikingWarShip_ConstructForLoad(game::simulation::CVikingWarShip *self, void *stream)
{
    game::simulation::CVikingWarShip *const result = new (self) game::simulation::CVikingWarShip(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CVikingWarShip_Save(game::simulation::CVikingWarShip *self, io::stream::TextWriter *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}
namespace game::simulation {

/* 0x0046D950 (thiscall, seven stack arguments; ret 0x1C; returns this): the constructor for a new object: CWarShip's
   constructor, then the kind's tables. */
CVikingWarShip::CVikingWarShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
    : CWarShip(x, static_cast<int32_t>(y), player, id, type, static_cast<int32_t>(heading), finished)
{
}

} /* namespace game::simulation */

game::simulation::CVikingWarShip *CC_THISCALL S4R_CVikingWarShip_Construct(game::simulation::CVikingWarShip *self, int32_t x, uint32_t y, uint32_t player,
                                                   uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    new (self) game::simulation::CVikingWarShip(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

namespace game::simulation {

int CVikingWarShip::SaveClassId() { return static_cast<int>(ReturnKindWord()); }
void CVikingWarShip::WriteSaveRecord(io::stream::TextWriter &stream) { Save(stream); }
void CVikingWarShip::VirtualAddByte6B(uint32_t amount) { NoOpArg(static_cast<int32_t>(amount)); }
uint32_t CVikingWarShip::VirtualHasByte6B() { return CompareOwnerStat(); }
uint32_t CVikingWarShip::VirtualReadByte6B() { return OwnerStatShare(); }
uint32_t CVikingWarShip::VirtualSlot53() { return OwnerStatValue(); }

} /* namespace game::simulation */
