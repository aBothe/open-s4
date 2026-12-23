/**
 * @file CTrojanCatapult.cpp
 * @brief CTrojanCatapult (CTrojanCatapult.hpp): the Trojan kind's body, a forward to the catapult base body.
 */
#include "s4.h"
#include "game/objects/CTrojanCatapult.hpp"
#include "msvc6_stream.h"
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
    return *reinterpret_cast<const uint32_t *>(0x0062C21C);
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
