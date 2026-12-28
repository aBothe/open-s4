/**
 * @file CMayaCatapult.cpp
 * @brief CMayaCatapult (CMayaCatapult.hpp): the Maya kind's getter.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/objects/CMayaCatapult.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CCatapult.hpp"
#include "util/BlockPool.hpp"

namespace game::simulation {

/* 0x464A00 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C218. */
uint32_t CMayaCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0062C218));
}

/* 0x464A40 (thiscall, no arguments; ret 0): DtorBody. A jump to CCatapult::DtorBody (0x463830) with the same this. */
void CMayaCatapult::DtorBody()
{
    reinterpret_cast<CCatapult *>(this)->DtorBody();
}

/* 0x464A20 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. */
void *CMayaCatapult::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if (flags & 1u)
        FreeBlock(this);
    return this;
}

/* 0x464B80 (cdecl, one argument: the block; ret 0): the pool free on the table at 0x731EF8, the same code as
   util::BlockPool::FreeShipPool. */
void CMayaCatapult::FreeBlock(void *block)
{
    util::BlockPool::FreeShipPool(block);
}

/* 0x464A10 (thiscall, no arguments; ret 0): ClassConstant. Returns 8. */
uint32_t CMayaCatapult::ClassConstant()
{
    return 8;
}

/* 0x464AE0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
   runs on this, then ' ' 1 ' '. */
void CMayaCatapult::Dump(msvc6::OStream &os)
{
    reinterpret_cast<CCatapult *>(this)->Dump(os);
    os << ' ' << 1u << ' ';
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CMayaCatapult_Dump(game::simulation::CMayaCatapult *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

uint32_t CC_THISCALL S4R_CMayaCatapult_ClassConstant(game::simulation::CMayaCatapult *self)
{
    const uint32_t result = self->ClassConstant();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

void *CC_THISCALL S4R_CMayaCatapult_DeletingDestructor(game::simulation::CMayaCatapult *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

void CC_THISCALL S4R_CMayaCatapult_DtorBody(game::simulation::CMayaCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_CDECL S4R_CMayaCatapult_FreeBlock_464B80(void *block)
{
    game::simulation::CMayaCatapult::FreeBlock(block);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
}

uint32_t CC_THISCALL S4R_CMayaCatapult_ReturnKindWord(game::simulation::CMayaCatapult *self)
{
    return self->ReturnKindWord();
}
namespace game::simulation {

/* 0x4649B0 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The catapult constructor 0x463700
   (CCatapult::Construct) runs first on this with the seven arguments; then the kind's vtable and the mixin vtable
   are stored, as the original does. */
CMayaCatapult *CMayaCatapult::Construct(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                  uint32_t finished)
{
    reinterpret_cast<CCatapult *>(this)->Construct(x, y, player, id, type, heading, finished);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CA064));
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xB0) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CA04C));
    return this;
}

} /* namespace game::simulation */

game::simulation::CMayaCatapult *CC_THISCALL S4R_CMayaCatapult_Construct(game::simulation::CMayaCatapult *self, int32_t x, uint32_t y, uint32_t player,
                                                   uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

/* 0x464A50 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of the Maya kind. CCatapult::ConstructForLoad
   (0x463850) runs first; its unwind action is the base body CCatapult::DtorBody (0x463830). Then the kind's vtable, the mixin's
   vtable, and the version (must be 1; else the invalid-map exception). */
game::simulation::CMayaCatapult *game::simulation::CMayaCatapult::ConstructForLoad(msvc6::IStream &stream)
{
    CCatapult *base = reinterpret_cast<CCatapult *>(this);
    base->ConstructForLoad(stream);

    msvc6::UnwindGuard onThrow([base] { base->DtorBody(); });
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CA064u));
    base->mixin.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005CA04Cu));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    onThrow.Dismiss();
    return this;
}

game::simulation::CMayaCatapult *CC_THISCALL S4R_CMayaCatapult_ConstructForLoad(game::simulation::CMayaCatapult *self, void *stream)
{
    game::simulation::CMayaCatapult *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
