/**
 * @file CTrace.cpp
 * @brief CTrace
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "util/CTrace.hpp"

/* 0x4F6950 (thiscall, no arguments; ret): stores the CTrace vtable at the object's first dword. */
void CTrace::BaseDestructor()
{
    vtable = static_cast<uintptr_t>(EXE_ADDRESS(0x005F4FE0u));
}

/* 0x4F68E0 (thiscall, one argument: the flags; ret 4; slot 0): the base body runs first; the object is freed when bit 0 of the flags
   is set. */
CTrace *CTrace::DeletingDestructor(uint32_t flags)
{
    BaseDestructor();
    if ((flags & 1u) != 0u) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

CTrace *CC_THISCALL S4R_CTrace_DeletingDestructor(CTrace *self, uint32_t flags)
{
    CTrace *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x4F6910 (thiscall, one argument: the value; ret 4): the serial is the last serial plus one, the count goes up, the value is
   stored and the object becomes the head of the list (the old head goes to +0xC). */
void CTrace::Register(uint32_t value)
{
    serial = ++LastSerial();
    ++RegisteredCount();
    this->value = value;
    next = ListHead();
    ListHead() = this;
}

/* 0x4F6930 (thiscall, one argument that is not read; ret 4): the list link of Register. */
void CTrace::LinkAtHead(uint32_t unused)
{
    (void)unused;
    next = ListHead();
    ListHead() = this;
}

void CC_THISCALL S4R_CTrace_LinkAtHead(CTrace *self, uint32_t unused)
{
    self->LinkAtHead(unused);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTrace_Register(CTrace *self, uint32_t value)
{
    self->Register(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x4F6960 (thiscall, one argument: the source trace; ret 4): the source's value goes into this object; this is returned. */
CTrace *CTrace::CopyValueFrom(const CTrace *source)
{
    value = source->value;
    return this;
}

CTrace *CC_THISCALL S4R_CTrace_CopyValueFrom(CTrace *self, const CTrace *source)
{
    auto result = self->CopyValueFrom(source);
    S4R_NO_TAIL_JUMP();
    return result;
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
