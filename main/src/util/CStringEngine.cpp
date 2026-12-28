/**
 * @file CStringEngine.cpp
 * @brief CStringEngine (scalar deleting destructor 0x4F4FF0)
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "util/CStringEngine.hpp"

/* 0x4F4FF0 (thiscall, one argument: the flags; ret 4): stores the CStringEngine vtable (0x5F4DAC), then frees the object when bit 0 of
   the flags is set. Returns this. */
CStringEngine *CStringEngine::DeletingDestructor(uint32_t flags)
{
    vtable = static_cast<uintptr_t>(EXE_ADDRESS(0x005F4DACu));
    if ((flags & 1u) != 0u) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

CStringEngine *CC_THISCALL S4R_CStringEngine_DeletingDestructor(CStringEngine *self, uint32_t flags)
{
    CStringEngine *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x4F4FE0 (thiscall, no arguments; ret 0): the constructor body, which stores the CStringEngine vtable only */
void CStringEngine::SetVtableOnly()
{
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005F4DACu)));
}

void CC_THISCALL S4R_CStringEngine_SetVtableOnly(CStringEngine *self)
{
    self->SetVtableOnly();
    /* not a tail call: keeps the ret 0 of the thunk visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
