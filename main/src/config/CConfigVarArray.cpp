/* config/CConfigVarArray.cpp - CConfigVarArray, see CConfigVarArray.hpp (a guess at the class; vtable 0x604F34) */
#include "config/CConfigVarArray.hpp"

namespace config {

/* The VTBL_ of the class (0x604F34): stored by the destructor before the buffer is freed. */
#define VTBL_ConfigVarArray ((const void *)0x00604F34)

/* 0x599300: stores this class's vtable, deletes the buffer at +8, then runs the base destructor body (which stores
 * the CConfigVar vtable). The original order is kept. */
void CConfigVarArray::DestructBody()
{
    m_vptr = VTBL_ConfigVarArray;
    ((void (CC_CDECL *)(void *))0x005AFEF6)(m_buffer);
    CConfigVar::DtorBody();
}

/* 0x5992E0: the body, then the object is deleted when flags bit 0 is set (the same pattern as CConfigVar's 0x431350) */
CConfigVarArray *CConfigVarArray::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if (flags & 1)
        operator delete(this);
    return this;
}

/* 0x599BA0 and 0x599B90 (mov eax, [ecx+8]; ret): the buffer */
void *CConfigVarArray::Buffer() const
{
    return m_buffer;
}

}

/* thiscall thunks of the members above */
void CC_THISCALL S4R_CConfigVarArray_DestructBody(config::CConfigVarArray *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

config::CConfigVarArray *CC_THISCALL S4R_CConfigVarArray_DeletingDestructor(config::CConfigVarArray *self, uint32_t flags)
{
    config::CConfigVarArray *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_CConfigVarArray_Buffer(config::CConfigVarArray *self)
{
    const void *result = self->Buffer();
    S4R_NO_TAIL_JUMP();
    return const_cast<void *>(result);
}
