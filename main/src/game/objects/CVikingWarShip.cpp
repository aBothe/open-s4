/**
 * @file CVikingWarShip.cpp
 * @brief CVikingWarShip (CVikingWarShip.hpp): the Viking kind's getter.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/objects/CVikingWarShip.hpp"
#include "game/objects/CWarShip.hpp"
#include "game/statistics/CStatistic.hpp"

namespace game::simulation {

/* 0x46D9A0 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C514. */
/* 0x46D9F0 (thiscall, one argument: the stream; ret 4; returns this) */
CVikingWarShip *CVikingWarShip::ConstructForLoad(msvc6::IStream &stream)
{
    reinterpret_cast<CWarShip *>(this)->LoadKindRecord(stream, EXE_ADDRESS(0x005CB448u), EXE_ADDRESS(0x005CB430u));
    return this;
}

uint32_t CVikingWarShip::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0062C514));
}

/* 0x46D9C0 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is CWarShip::DtorBody (0x46CF60,
   reached through the jump at 0x46D9E0); the free is the helper 0x46D170, called by address. */
void *CVikingWarShip::DeletingDestructor(uint32_t flags)
{
    reinterpret_cast<CWarShip *>(this)->DtorBody();
    if (flags & 1u)
        CWarShip::FreeBlock(this); /* 0x46D170 */
    return this;
}

namespace {

/* the global pointer at 0x5D78AC to a record (the original's; its dword at +8 is the count) */
uint8_t *GlobalRecordPointer() { return GAME_VAR(uint8_t *, EXE_ADDRESS(0x005D78ACu)); }

/* the count at 0x5D78AC + 8 (the original's global pointer to a record); 1 when it is not positive */
uint32_t StatCountOrOne()
{
    const int32_t n = *reinterpret_cast<int32_t *>(GlobalRecordPointer() + 8);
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
    __asm__ __volatile__("" ::: "memory");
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

void game::simulation::CVikingWarShip::Save(msvc6::OStream &stream)
{
    reinterpret_cast<game::simulation::CWarShip *>(this)->SaveKindRecord(stream);
}

game::simulation::CVikingWarShip *CC_THISCALL S4R_CVikingWarShip_ConstructForLoad(game::simulation::CVikingWarShip *self, void *stream)
{
    game::simulation::CVikingWarShip *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CVikingWarShip_Save(game::simulation::CVikingWarShip *self, msvc6::OStream *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}
namespace game::simulation {

/* 0x0046D950 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The warship constructor 0x46CE80 runs first
   on this (called by address); then the vtables are stored as the original does. */
CVikingWarShip *CVikingWarShip::Construct(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                  uint32_t finished)
{
    reinterpret_cast<game::simulation::CWarShip *>(this)->Construct(x, y, player, id, type, heading, finished);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB448));
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xA8) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB430));
    return this;
}

} /* namespace game::simulation */

game::simulation::CVikingWarShip *CC_THISCALL S4R_CVikingWarShip_Construct(game::simulation::CVikingWarShip *self, int32_t x, uint32_t y, uint32_t player,
                                                   uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}
