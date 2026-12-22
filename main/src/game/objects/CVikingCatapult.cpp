/**
 * @file CVikingCatapult.cpp
 * @brief CVikingCatapult (CVikingCatapult.hpp): the Viking kind's getter.
 */
#include "s4.h"
#include "game/objects/CVikingCatapult.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CCatapult.hpp"

namespace game::simulation {

/* 0x464780 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C214. */
uint32_t CVikingCatapult::ReturnKindWord()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C214);
}

/* 0x4647C0 (thiscall, no arguments; ret 0): DtorBody. A jump to CCatapult::DtorBody (0x463830) with the same this. */
void CVikingCatapult::DtorBody()
{
    reinterpret_cast<CCatapult *>(this)->DtorBody();
}

/* 0x4647A0 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. */
void *CVikingCatapult::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if (flags & 1u)
        ((void(CC_CDECL *)(void *))0x00464900)(this);
    return this;
}

/* 0x4649A0 (thiscall, no arguments; ret 0): ReturnByte20HighNibble. The byte at +0x20 of the object, shifted right by four. */
uint32_t CVikingCatapult::ReturnByte20HighNibble()
{
    return reinterpret_cast<const ObjectBase *>(this)->OwnerPlayer();
}

/* 0x464790 (thiscall, one stack argument, ret 4): IgnoreArgument. The original is a bare ret 4: nothing happens. */
void CVikingCatapult::IgnoreArgument(uint32_t argument)
{
    (void)argument;
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CVikingCatapult_IgnoreArgument(game::simulation::CVikingCatapult *self, uint32_t argument)
{
    self->IgnoreArgument(argument);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnByte20HighNibble(game::simulation::CVikingCatapult *self)
{
    const uint32_t result = self->ReturnByte20HighNibble();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

void *CC_THISCALL S4R_CVikingCatapult_DeletingDestructor(game::simulation::CVikingCatapult *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}
void CC_THISCALL S4R_CVikingCatapult_DtorBody(game::simulation::CVikingCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnKindWord(game::simulation::CVikingCatapult *self)
{
    return self->ReturnKindWord();
}
