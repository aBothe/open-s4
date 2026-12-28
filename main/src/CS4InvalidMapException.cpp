/**
 * @file CS4InvalidMapException.cpp
 * @brief CS4InvalidMapException (global namespace): the destructor body and the scalar deleting destructor.
 */

/*
 * CS4InvalidMapException.cpp - the deleting destructor of CS4InvalidMapException (0x4041E0). Its body (0x4041D0) stores the
 * exception's vtable (0x5C1B88) and tail-jumps to the base destructor in IAT 0x5C1068; the deleting destructor calls the
 * body, then frees the object when bit 0 of the flags is set.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "CS4InvalidMapException.hpp"
#include "StoreVtable.hpp"
#include "BBSupportImports.h"

/* the game's vtable of CS4InvalidMapException (its slot 0 is the deleting destructor) */
#define VTBL_CS4InvalidMapException ((const void *)EXE_ADDRESS(0x005C1B88))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))
/* IAT 0x5C1068 (thiscall, no stack argument): the base destructor (reached by a jump in the original) */
#define CS4InvalidMapException_BaseDestructor(self) BBSupportExceptionDestruct((self))

void CS4InvalidMapException::DtorBody()
{
    *reinterpret_cast<const void **>(this) = VTBL_CS4InvalidMapException;
    CS4InvalidMapException_BaseDestructor(this);
}

/* 0x404200 (thiscall, no arguments; ret 0): the base-part store (mov eax, ecx; mov [eax], 0x5C1B88; ret) */
void *CS4InvalidMapException::SetVtableOnlyReturnThis()
{
    StoreVtable(this, VTBL_CS4InvalidMapException);
    return this;
}

void *CS4InvalidMapException::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_CS4InvalidMapException_SetVtableOnlyReturnThis(CS4InvalidMapException *self)
{
    void *r = self->SetVtableOnlyReturnThis();
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_THISCALL S4R_CS4InvalidMapException_DeletingDestructor(CS4InvalidMapException *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
