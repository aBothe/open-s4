/**
 * @file CTrojanCatapult.cpp
 * @brief CTrojanCatapult (CTrojanCatapult.hpp): the Trojan kind's body, a forward to the catapult base body.
 */
#include "s4.h"
#include "game/objects/CTrojanCatapult.hpp"
#include "game/objects/CCatapult.hpp"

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
        ((void(CC_CDECL *)(void *))0x00464D80)(this);
    return this;
}

} /* namespace game::simulation */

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
