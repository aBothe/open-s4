/**
 * @file CS4ErrorException.cpp
 * @brief CS4ErrorException (global namespace): the destructor body and the scalar deleting destructor.
 */

/*
 * CS4ErrorException.cpp - the deleting destructor of CS4ErrorException (0x4E3B60). It calls the body (0x4E3B80), which calls
 * the base destructor in IAT 0x5C1068, then frees the object when bit 0 of the flags is set.
 */
#include "s4.h"
#include "CS4ErrorException.hpp"

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))
/* IAT 0x5C1068 (thiscall, no stack argument): the base destructor */
#define CS4ErrorException_BaseDestructor(self) ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C1068))((self))

void CS4ErrorException::DtorBody()
{
    CS4ErrorException_BaseDestructor(this);
}

void *CS4ErrorException::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_CS4ErrorException_DeletingDestructor(CS4ErrorException *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
