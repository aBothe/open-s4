/* io/stream/StrStreamBufScalarDelete.cpp - 0x455160: scalar deleting destructor of a std::strstreambuf-derived object.
   The original calls the strstreambuf destructor with ecx = this (MSVCP60, ??1strstreambuf@std@@UAE@XZ), then deletes the block
   through operator delete (0x5AFEF6) when bit 0 of the flag argument is set, and returns this. */
#include "s4.h"
#include "msvc6_msvcp.h"
#include "io/stream/StrStreamBufScalarDelete.hpp"

void *CC_THISCALL S4R_StrStreamBufScalarDelete_455160(void *self, uint32_t flags)
{
    msvcp_strstreambuf_dtor(self);
    if (flags & 1)
        msvc6::OperatorDelete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}
