/**
 * @file CTrace.cpp
 * @brief CTrace
 */

#include "msvc6.h"
#include "util/CTrace.hpp"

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
    self->CTrace::LinkAtHead(unused);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTrace_Register(CTrace *self, uint32_t value)
{
    self->CTrace::Register(value);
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
    auto result = self->CTrace::CopyValueFrom(source);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4F6900 (thiscall, one argument that is not read; ret 4): the object is constructed in place (only the vptr is stored) and
   returned. */
CTrace *CTrace::Init(uint32_t unused)
{
    (void)unused;
    new (this) CTrace();
    return this;
}

CTrace *CC_THISCALL S4R_CTrace_Init(CTrace *self, uint32_t unused)
{
    auto result = self->CTrace::Init(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
