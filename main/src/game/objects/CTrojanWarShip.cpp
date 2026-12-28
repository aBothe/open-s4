/**
 * @file CTrojanWarShip.cpp
 * @brief CTrojanWarShip (CTrojanWarShip.hpp): the Trojan kind's getter.
 */
#include "s4.h"
#include "game/objects/CTrojanWarShip.hpp"
#include "game/objects/CWarShip.hpp"

namespace game::simulation {

namespace {

/* the kind word of the Trojan warship (the dword at 0x62C51C) */
inline const uint32_t &TrojanKindWord() { return *reinterpret_cast<const uint32_t *>(0x0062C51C); }

}

/* 0x46DCD0 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C51C. */
/* 0x46DD10 (thiscall, one argument: the stream; ret 4; returns this) */
CTrojanWarShip *CTrojanWarShip::ConstructForLoad(msvc6::IStream &stream)
{
    reinterpret_cast<CWarShip *>(this)->LoadKindRecord(stream, 0x005CB640u, 0x005CB628u);
    return this;
}

uint32_t CTrojanWarShip::ReturnKindWord()
{
    return TrojanKindWord();
}

/* 0x46DCE0 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is CWarShip::DtorBody (0x46CF60,
   reached through the jump at 0x46DD00); the free is the helper 0x46D170, called by address. */
void *CTrojanWarShip::DeletingDestructor(uint32_t flags)
{
    reinterpret_cast<CWarShip *>(this)->DtorBody();
    if (flags & 1u)
        CWarShip::FreeBlock(this); /* 0x46D170 */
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

game::simulation::CTrojanWarShip *CC_THISCALL S4R_CTrojanWarShip_ConstructForLoad(game::simulation::CTrojanWarShip *self, void *stream)
{
    game::simulation::CTrojanWarShip *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CTrojanWarShip_Save(game::simulation::CTrojanWarShip *self, msvc6::OStream *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

/* 0x46DC80 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The warship constructor 0x46CE80 runs first
   on this (called by address); then the vtables are stored as the original does. */
CTrojanWarShip *CTrojanWarShip::Construct(int32_t id, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6,
                  uint32_t runSlot47Flag)
{
    reinterpret_cast<game::simulation::CWarShip *>(this)->Construct(id, arg2, arg3, arg4, arg5, arg6, runSlot47Flag);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005CB640);
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xA8) = reinterpret_cast<void *>(0x005CB628);
    return this;
}

} /* namespace game::simulation */

game::simulation::CTrojanWarShip *CC_THISCALL S4R_CTrojanWarShip_Construct(game::simulation::CTrojanWarShip *self, int32_t id, uint32_t arg2, uint32_t arg3, uint32_t arg4,
                                 uint32_t arg5, uint32_t arg6, uint32_t runSlot47Flag)
{
    self->Construct(id, arg2, arg3, arg4, arg5, arg6, runSlot47Flag);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}
