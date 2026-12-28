/**
 * @file IExtraCD.cpp
 * @brief IExtraCD (namespace addons): the scalar deleting destructor of the interface.
 */

/*
 * IExtraCD.cpp - the deleting destructor of IExtraCD (0x4E3F10, vtable 0x5DC2FC, slot 0). It stores the interface's vtable
 * and frees the object when bit 0 of the flags is set. The other slots are pure virtuals (0x5B037A, the game's _purecall);
 * the implementation is CExtraCD (addons/CExtraCD.cpp).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "addons/IExtraCD.hpp"

using addons::IExtraCD;

/* the game's vtable of IExtraCD (its slot 0 is the deleting destructor) */
#define VTBL_IExtraCD ((const void *)EXE_ADDRESS(0x005DC2FC))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

void *IExtraCD::DeletingDestructor(uint8_t flags)
{
    *reinterpret_cast<const void **>(this) = VTBL_IExtraCD;
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_IExtraCD_DeletingDestructor(IExtraCD *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E3F00 (thiscall, no arguments; ret 0): the constructor body of the interface, the vtable store only */
void IExtraCD::SetVtableOnly()
{
    StoreVtable(this, VTBL_IExtraCD);
}

void CC_THISCALL S4R_IExtraCD_SetVtableOnly(IExtraCD *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
