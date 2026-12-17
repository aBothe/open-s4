/**
 * @file CRingBuffer_CEvn_Logic.cpp
 * @brief The ring-buffer instance for CEvn_Logic (global namespace): the scalar deleting destructor.
 */

/*
 * CRingBuffer_CEvn_Logic.cpp - the deleting destructor of the CEvn_Logic ring buffer (0x4E73B0, vtable 0x5DC41C). The pointer
 * at +0x14 is read first, then the vtable is stored; the child's slot 2 is called with flag 3 when the pointer is set, and the
 * object is freed when bit 0 of the flags is set.
 */
#include "s4.h"
#include "CRingBuffer_CEvn_Logic.hpp"

/* the game's vtable of this instance (its slot 0 is the deleting destructor) */
#define VTBL_CRingBuffer_CEvn_Logic ((const void *)0x005DC41C)
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

void *CRingBuffer_CEvn_Logic::DeletingDestructor(uint8_t flags)
{
    void *child = owned14;
    *reinterpret_cast<const void **>(this) = VTBL_CRingBuffer_CEvn_Logic;
    if (child)
        ((void (CC_THISCALL *)(void *, int))VFUNC(child, 2))(child, 3);
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DeletingDestructor(CRingBuffer_CEvn_Logic *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
