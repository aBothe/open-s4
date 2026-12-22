/*
 * TStaticConfigIntArray.cpp - the template TStaticConfigIntArray<N> of S4_Main.exe (see TStaticConfigIntArray.hpp)
 */
#include "s4.h"
#include "StoreVtable.hpp"
#include "config/TStaticConfigIntArray.hpp"

namespace config {

/* 0x4B30C0, 0x48B430, 0x4F0970 (destructor body; thiscall, plain ret): the vtable 0x5C5A40 is stored at +0, nothing else */
void TStaticConfigIntArray::DestructBody()
{
    StoreVtable<0x005C5A40>(this);
}

/* 0x4B30A0, 0x48B410, 0x4F0950 (slot 9; thiscall, ret 4; returns this): call the body, then operator delete (0x5AFEF6, cdecl)
 * on this when bit 0 of the flags is set (test byte [esp+8], 1) */
TStaticConfigIntArray *TStaticConfigIntArray::DeletingDestructor(uint8_t flags)
{
    DestructBody();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x4B7950, 0x4B7960, 0x4F0C70, 0x4F0C80 (thiscall, plain ret): lea eax, [ecx+8] */
void *TStaticConfigIntArray::ReturnDataAddress()
{
    return reinterpret_cast<uint8_t *>(this) + 8;
}

} /* namespace config */

config::TStaticConfigIntArray *CC_THISCALL S4R_TStaticConfigIntArray_DeletingDestructor(config::TStaticConfigIntArray *self,
                                                                                    uint8_t flags)
{
    config::TStaticConfigIntArray *const result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_TStaticConfigIntArray_ReturnDataAddress(config::TStaticConfigIntArray *self)
{
    void *const result = self->ReturnDataAddress();
    S4R_NO_TAIL_JUMP();
    return result;
}
