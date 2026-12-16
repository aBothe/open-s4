/**
 * @file CTrace.cpp
 * @brief CTrace
 */

#include "s4.h"
#include "util/CTrace.hpp"

/* 0x4F6950 (thiscall, no arguments; ret): stores the CTrace vtable at the object's first dword. */
void CTrace::BaseDestructor()
{
    *reinterpret_cast<uintptr_t *>(this) = static_cast<uintptr_t>(0x005F4FE0u);
}

/* 0x4F6900 (thiscall, one argument that is not read; ret 4): the vtable is stored and the object is returned. */
CTrace *CTrace::Init(uint32_t unused)
{
    (void)unused;
    BaseDestructor();
    return this;
}

void CC_THISCALL S4R_CTrace_BaseDestructor(CTrace *self)
{
    self->BaseDestructor();
    S4R_NO_TAIL_JUMP();
}

CTrace *CC_THISCALL S4R_CTrace_Init(CTrace *self, uint32_t unused)
{
    auto result = self->Init(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
