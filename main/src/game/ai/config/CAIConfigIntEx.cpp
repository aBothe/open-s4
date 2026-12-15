/**
 * @file CAIConfigIntEx.cpp
 * @brief CAIConfigIntEx (namespace game::ai::config): the second AI integer configuration variable (CAIConfigIntEx.hpp).
 */

/*
 * CAIConfigIntEx.cpp - the three slots of CAIConfigIntEx (vtable 0x5F6F4C) that are not CConfigVar defaults. The base destructor
 * body 0x50ED20 is called as the rebuilt CConfigVar body (config/CConfigVar.cpp).
 */
#include "s4.h"
#include "config/CConfigVar.hpp"
#include "game/ai/config/CAIConfigIntEx.hpp"

using game::ai::config::CAIConfigIntEx;

/* 0x5100A0 (slot 3) and 0x510090 (slot 4): lea eax, [ecx+8]; ret (no arguments, the address of the value) */
int32_t *CC_THISCALL S4R_CAIConfigIntEx_ValueAddress(CAIConfigIntEx *self)
{
    return &self->m_value;
}

/* 0x50ED00 (slot 9): scalar deleting destructor. push esi; mov esi, ecx; call 0x50ED20 (the base body stores the vtable 0x5C5A40);
 * delete when the flags argument has bit 0 (test byte [esp+8], 1; call 0x5AFEF6); returns the object. ret 4. */
CAIConfigIntEx *CC_THISCALL S4R_CAIConfigIntEx_DeletingDestructor(CAIConfigIntEx *self, int32_t flags)
{
    S4R_CConfigVar_DtorBody(reinterpret_cast<config::CConfigVar *>(self));
    if (flags & 1)
        operator delete(self);
    return self;
}
