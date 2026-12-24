/**
 * @file CNet_Event.cpp
 * @brief game::net::CNet_Event: the destructor body and the deleting destructor (vtable slot 2).
 */
#include "engine/IEventEngine.hpp"
#include "s4.h"
#include "game/net/CNet_Event.hpp"

namespace game::net {

/* the vtable of CNet_Event (RTTI CNet_Event) */
#define VTBL_CNet_Event ((const void *)0x00603F70)
/* 0x5AFEF6 (cdecl, one argument): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x574EF0 (thiscall, no stack argument; plain ret). The base's vtable is the imported data at 0x5C10A8 (IAT_PTR reads it,
   as the original's mov eax, [0x5c10a8] does) */
void CNet_Event::DestructBody()
{
    *reinterpret_cast<const void **>(this) = VTBL_CNet_Event;
    *reinterpret_cast<void **>(this) = CEvn_Event_vftable;
}

/* 0x574F00 (vtable slot 2; thiscall, one stack argument; ret 4; returns this) */
CNet_Event *CNet_Event::DeletingDestructor(uint8_t flags)
{
    DestructBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

} /* namespace game::net */

game::net::CNet_Event *CC_THISCALL S4R_CNet_Event_DeletingDestructor(game::net::CNet_Event *self, uint8_t flags)
{
    game::net::CNet_Event *const result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x574EF0 (thiscall, no stack argument; plain ret): the destructor body only */
void CC_THISCALL S4R_CNet_Event_DestructBody(game::net::CNet_Event *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}
