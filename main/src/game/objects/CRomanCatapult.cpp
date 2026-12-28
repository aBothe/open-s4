/**
 * @file CRomanCatapult.cpp
 * @brief CRomanCatapult (CRomanCatapult.hpp): the Roman kind's body, forwarded to the CCatapult base body.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CCatapult.hpp"
#include "game/objects/CRomanCatapult.hpp"
#include "util/BlockPool.hpp"

namespace game::simulation {

/* 0x4645B0 (thiscall, no arguments; ret 0): DtorBody. The original is a jump to 0x463830 (CCatapult::DtorBody) with ecx unchanged,
   so the object is the CCatapult itself. */
void CRomanCatapult::DtorBody()
{
    reinterpret_cast<CCatapult *>(this)->DtorBody();
}

/* 0x464580 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C210 (the Roman kind's constant). */
uint32_t CRomanCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0062C210));
}

/* 0x464590 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. The body is DtorBody (0x4645B0); the free is the
   helper 0x4646F0, called by address. */
void *CRomanCatapult::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if (flags & 1u)
        FreeBlock(this);
    return this;
}

/* 0x4646F0 (cdecl, one argument: the block; ret 0): the pool free on the table at 0x731EF8, the same code as
   util::BlockPool::FreeShipPool (the pool's debug check, then the push onto its free list). */
void CRomanCatapult::FreeBlock(void *block)
{
    util::BlockPool::FreeShipPool(block);
}

/* 0x464650 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
   runs on this, then ' ' 1 ' '. */
void CRomanCatapult::Dump(msvc6::OStream &os)
{
    reinterpret_cast<CCatapult *>(this)->Dump(os);
    os << ' ' << 1u << ' ';
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CRomanCatapult_Dump(game::simulation::CRomanCatapult *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

void *CC_THISCALL S4R_CRomanCatapult_DeletingDestructor(game::simulation::CRomanCatapult *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

uint32_t CC_THISCALL S4R_CRomanCatapult_ReturnKindWord(game::simulation::CRomanCatapult *self)
{
    return self->ReturnKindWord();
}

void CC_THISCALL S4R_CRomanCatapult_DtorBody(game::simulation::CRomanCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_CDECL S4R_CRomanCatapult_FreeBlock_4646F0(void *block)
{
    game::simulation::CRomanCatapult::FreeBlock(block);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
}

namespace game::simulation {

/* 0x464530 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The catapult constructor 0x463700 runs first
   on this (called by address); then the vtables are stored as the original does. */
CRomanCatapult *CRomanCatapult::Construct(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                  uint32_t finished)
{
    reinterpret_cast<CCatapult *>(this)->Construct(x, y, player, id, type, heading, finished);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9E5Cu));
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xB0) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9E44u));
    return this;
}

} /* namespace game::simulation */

game::simulation::CRomanCatapult *CC_THISCALL S4R_CRomanCatapult_Construct(game::simulation::CRomanCatapult *self, int32_t x, uint32_t y,
                                 uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

/* 0x4645C0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of the Roman kind. CCatapult::ConstructForLoad
   (0x463850) runs first; its unwind action is the base body CCatapult::DtorBody (0x463830). Then the kind's vtable, the mixin's
   vtable, and the version (must be 1; else the invalid-map exception). */
game::simulation::CRomanCatapult *game::simulation::CRomanCatapult::ConstructForLoad(msvc6::IStream &stream)
{
    CCatapult *base = reinterpret_cast<CCatapult *>(this);
    base->ConstructForLoad(stream);

    msvc6::UnwindGuard onThrow([base] { base->DtorBody(); });
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9E5Cu));
    base->mixin.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9E44u));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    onThrow.Dismiss();
    return this;
}

game::simulation::CRomanCatapult *CC_THISCALL S4R_CRomanCatapult_ConstructForLoad(game::simulation::CRomanCatapult *self, void *stream)
{
    game::simulation::CRomanCatapult *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
