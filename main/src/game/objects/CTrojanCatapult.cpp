/**
 * @file CTrojanCatapult.cpp
 * @brief CTrojanCatapult (CTrojanCatapult.hpp): the Trojan kind's body, a forward to the catapult base body.
 */
#include "s4.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/CTrojanCatapult.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CCatapult.hpp"
#include "util/BlockPool.hpp"

namespace game::simulation {

/* 0x464C40 (thiscall, no arguments; ret 0): DtorBody. A jump to CCatapult::DtorBody (0x463830) with the same this. */
void CTrojanCatapult::DtorBody()
{
    reinterpret_cast<CCatapult *>(this)->DtorBody();
}

/* 0x464C20 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. */
void *CTrojanCatapult::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if (flags & 1u)
        FreeBlock(this);
    return this;
}

/* 0x464D80 (cdecl, one argument: the block; ret 0): the pool free on the table at 0x731EF8, the same code as
   util::BlockPool::FreeShipPool. */
void CTrojanCatapult::FreeBlock(void *block)
{
    util::BlockPool::FreeShipPool(block);
}

/* 0x464C10 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C21C. */
uint32_t CTrojanCatapult::ReturnKindWord()
{
    return reinterpret_cast<const uint32_t &>(::game::persistence::PersistentClassIds::trojanCatapult);
}

/* 0x464CE0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
   runs on this, then ' ' 1 ' '. */
void CTrojanCatapult::Dump(msvc6::OStream &os)
{
    reinterpret_cast<CCatapult *>(this)->Dump(os);
    os << ' ' << 1u << ' ';
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CTrojanCatapult_Dump(game::simulation::CTrojanCatapult *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

uint32_t CC_THISCALL S4R_CTrojanCatapult_ReturnKindWord(game::simulation::CTrojanCatapult *self)
{
    return self->ReturnKindWord();
}

void *CC_THISCALL S4R_CTrojanCatapult_DeletingDestructor(game::simulation::CTrojanCatapult *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

void CC_THISCALL S4R_CTrojanCatapult_DtorBody(game::simulation::CTrojanCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_CDECL S4R_CTrojanCatapult_FreeBlock_464D80(void *block)
{
    game::simulation::CTrojanCatapult::FreeBlock(block);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
}
namespace game::simulation {

/* 0x464BC0 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The catapult constructor 0x463700
   (CCatapult::Construct) runs first on this with the seven arguments; then the kind's vtable and the mixin vtable
   are stored, as the original does. */
CTrojanCatapult *CTrojanCatapult::Construct(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                  uint32_t finished)
{
    reinterpret_cast<CCatapult *>(this)->Construct(x, y, player, id, type, heading, finished);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005CA168u);
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xB0) = reinterpret_cast<void *>(0x005CA150u);
    return this;
}

} /* namespace game::simulation */

game::simulation::CTrojanCatapult *CC_THISCALL S4R_CTrojanCatapult_Construct(game::simulation::CTrojanCatapult *self, int32_t x, uint32_t y, uint32_t player,
                                                   uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

/* 0x464C50 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of the Trojan kind. CCatapult::ConstructForLoad
   (0x463850) runs first; its unwind action is the base body CCatapult::DtorBody (0x463830). Then the kind's vtable, the mixin's
   vtable, and the version (must be 1; else the invalid-map exception). */
game::simulation::CTrojanCatapult *game::simulation::CTrojanCatapult::ConstructForLoad(msvc6::IStream &stream)
{
    CCatapult *base = reinterpret_cast<CCatapult *>(this);
    base->ConstructForLoad(stream);

    msvc6::UnwindGuard onThrow([base] { base->DtorBody(); });
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005CA168u);
    base->mixin.vtbl = reinterpret_cast<void *>(0x005CA150u);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    onThrow.Dismiss();
    return this;
}

game::simulation::CTrojanCatapult *CC_THISCALL S4R_CTrojanCatapult_ConstructForLoad(game::simulation::CTrojanCatapult *self, void *stream)
{
    game::simulation::CTrojanCatapult *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
