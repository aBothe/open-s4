/**
 * @file CMayaWarShip.cpp
 * @brief CMayaWarShip (CMayaWarShip.hpp): the Maya kind's getter.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/objects/CMayaWarShip.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

namespace {

/* the kind word of the Maya warship (the dword at 0x62C518) */
inline const uint32_t &MayaKindWord() { return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0062C518)); }

}

/* 0x46DB70 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C518. */
/* 0x46DBC0 (thiscall, one argument: the stream; ret 4; returns this) */
CMayaWarShip *CMayaWarShip::ConstructForLoad(msvc6::IStream &stream)
{
    reinterpret_cast<CWarShip *>(this)->LoadKindRecord(stream, EXE_ADDRESS(0x005CB544u), EXE_ADDRESS(0x005CB52Cu));
    return this;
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
    reinterpret_cast<CWarShip *>(this)->DtorBody();
    if (flags & 1u)
        CWarShip::FreeBlock(this); /* 0x46D170 */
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

game::simulation::CMayaWarShip *CC_THISCALL S4R_CMayaWarShip_ConstructForLoad(game::simulation::CMayaWarShip *self, void *stream)
{
    game::simulation::CMayaWarShip *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CMayaWarShip_Save(game::simulation::CMayaWarShip *self, msvc6::OStream *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

/* 0x46DB20 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The warship constructor 0x46CE80 runs first
   on this (called by address); then the vtables are stored as the original does. */
CMayaWarShip *CMayaWarShip::Construct(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                  uint32_t finished)
{
    reinterpret_cast<game::simulation::CWarShip *>(this)->Construct(x, y, player, id, type, heading, finished);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB544));
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xA8) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB52C));
    return this;
}

} /* namespace game::simulation */

game::simulation::CMayaWarShip *CC_THISCALL S4R_CMayaWarShip_Construct(game::simulation::CMayaWarShip *self, int32_t x, uint32_t y, uint32_t player, uint32_t id,
                                 uint32_t type, uint32_t heading, uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}
