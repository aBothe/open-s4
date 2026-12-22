/**
 * @file CVikingWarShip.cpp
 * @brief CVikingWarShip (CVikingWarShip.hpp): the Viking kind's getter.
 */
#include "s4.h"
#include "game/objects/CVikingWarShip.hpp"
#include "game/objects/CWarShip.hpp"
#include "game/statistics/CStatistic.hpp"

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

namespace {

/* the count at 0x5D78AC + 8 (the original's global pointer to a record); 1 when it is not positive */
uint32_t StatCountOrOne()
{
    const int32_t n = *reinterpret_cast<int32_t *>(GAME_VAR(uint8_t *, 0x005D78ACu) + 8);
    return n > 0 ? static_cast<uint32_t>(n) : 1u;
}

/* the owner player of the object: the high nibble of the byte at +0x20 (ObjectBase::OwnerPlayer, the object is a CWarShip) */
uint32_t OwnerOf(const CVikingWarShip *self)
{
    return reinterpret_cast<const ObjectBase *>(self)->OwnerPlayer();
}

/* 0x4B72F0 (cdecl, one argument; ret 0): the owner's stat value A, rebuilt as S4R_StatValueA (CStatistic.hpp) */
uint32_t StatValueA(uint32_t player)
{
    return static_cast<uint32_t>(S4R_StatValueA(static_cast<int>(player)));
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
    const uint32_t r = StatValueA(OwnerOf(this));
    const uint32_t flag = (r >= n) ? 1u : 0u;
    return (r & 0xFFFFFF00u) | flag;
}

/* 0x46DAE0 (thiscall, no arguments; ret 0): see CVikingWarShip.hpp. div: unsigned quotient in eax. */
uint32_t CVikingWarShip::OwnerStatShare()
{
    const uint32_t n = StatCountOrOne();
    const uint32_t r = StatValueA(OwnerOf(this));
    return r / n;
}

/* 0x46DB10 (thiscall, no arguments; ret 0): see CVikingWarShip.hpp */
uint32_t CVikingWarShip::OwnerStatValue()
{
    return ((uint32_t(CC_CDECL *)(uint32_t))0x004B7500u)(OwnerOf(this));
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

void CC_THISCALL S4R_CVikingWarShip_Save(game::simulation::CVikingWarShip *self, msvc6::OStream *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}
