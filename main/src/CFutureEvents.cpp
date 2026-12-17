/**
 * @file CFutureEvents.cpp
 * @brief CFutureEvents (global namespace): the destructor body and the scalar deleting destructor.
 */

/*
 * CFutureEvents.cpp - the deleting destructor of CFutureEvents (0x4A48A0). The body (0x4A48D0) stores the vtable 0x5D6FE0.
 * The original computes the store address as (this == 4 ? 0 : this), a compiled null check on the pointer adjustment; the
 * rebuild stores at this directly, which differs only for the impossible object address 4, where the original faults.
 * The block freed is this-4, and the destructor returns the block address on both paths.
 */
#include "s4.h"
#include "CFutureEvents.hpp"

/* the base vtable stored by the body (the same as CLogic's base vtable) */
#define VTBL_CFutureEvents_Base ((const void *)0x005D6FE0)
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

void CFutureEvents::DtorBody()
{
    *reinterpret_cast<const void **>(this) = VTBL_CFutureEvents_Base;
}

void *CFutureEvents::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    void *block = reinterpret_cast<uint8_t *>(this) - 4;
    if (flags & 1)
        OPERATOR_DELETE(block);
    return block;
}

void *CC_THISCALL S4R_CFutureEvents_DeletingDestructor(CFutureEvents *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
