/**
 * @file IEventHandler.cpp
 * @brief IEventHandler (global namespace): the deleting destructor.
 */

/*
 * IEventHandler.cpp - the deleting destructor (0x4A99A0) reads the block at +4, stores the vtable 0x5D7608 at this, frees the
 * block read (no null test: operator delete takes a null pointer), then frees this when bit 0 of the flags is set.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "IEventHandler.hpp"

/* the vtable stored by the destructor (0x5D7608, the base vtable that CInputProcessor ends with) */
#define VTBL_IEventHandler ((const void *)EXE_ADDRESS(0x005D7608))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

void *IEventHandler::DeletingDestructor(uint8_t flags)
{
    void *block4 = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 4);
    *reinterpret_cast<const void **>(this) = VTBL_IEventHandler;
    OPERATOR_DELETE(block4);
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_IEventHandler_DeletingDestructor(IEventHandler *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
