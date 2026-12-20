/**
 * @file CMayaCatapult.cpp
 * @brief CMayaCatapult (CMayaCatapult.hpp): the Maya kind's getter.
 */
#include "s4.h"
#include "game/objects/CMayaCatapult.hpp"
#include "game/objects/CCatapult.hpp"

namespace game::simulation {

/* 0x464A00 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C218. */
uint32_t CMayaCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C218);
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
        ((void(CC_CDECL *)(void *))0x00464B80)(this);
    return this;
}

/* 0x464A10 (thiscall, no arguments; ret 0): ClassConstant. Returns 8. */
uint32_t CMayaCatapult::ClassConstant()
{
    return 8;
}

} /* namespace game::simulation */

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

uint32_t CC_THISCALL S4R_CMayaCatapult_ReturnKindWord(game::simulation::CMayaCatapult *self)
{
    return self->ReturnKindWord();
}
