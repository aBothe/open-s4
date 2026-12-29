/**
 * @file CS4InvalidMapException.cpp
 * @brief CS4InvalidMapException (global namespace): construction, destruction and the throw.
 */
#include "s4.h"
#include "CS4InvalidMapException.hpp"
#include "BBSupportImports.h"
#include "engine/bbsupport/CBBException.hpp"

/* 0x4041D0 (thiscall, no arguments; ret 0): the base destructor in IAT 0x5C1068 (reached by a jump in the original) */
CS4InvalidMapException::~CS4InvalidMapException()
{
    BBSupportExceptionDestruct(this);
}

bool CS4InvalidMapException::GetErrorMessage(char *buffer, uint32_t size)
{
    return reinterpret_cast<engine::bbsupport::CBBException *>(this)->GetErrorMessage(buffer, size);
}

void CS4InvalidMapException::Throw()
{
    /* raw storage: the handler destroys the object, a local would be destroyed a second time while unwinding */
    alignas(4) uint8_t storage[sizeof(CS4InvalidMapException)];
    msvc6::CxxThrowException(::new (storage) CS4InvalidMapException, engine::bbsupport::CBBException::ThrowInfo());
}

/* 0x404200 (thiscall, no arguments; ret 0): constructs the object in place (mov eax, ecx; mov [eax], vptr; ret) */
void *CC_THISCALL S4R_CS4InvalidMapException_SetVtableOnlyReturnThis(CS4InvalidMapException *self)
{
    void *r = ::new (static_cast<void *>(self)) CS4InvalidMapException;
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4041E0 (thiscall, one argument: the flags; ret 4; returns this) */
void *CC_THISCALL S4R_CS4InvalidMapException_DeletingDestructor(CS4InvalidMapException *self, uint8_t flags)
{
    self->CS4InvalidMapException::~CS4InvalidMapException();
    if (flags & 1)
        msvc6::OperatorDelete(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}
