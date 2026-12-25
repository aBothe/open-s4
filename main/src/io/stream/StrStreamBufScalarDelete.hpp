/* io/stream/StrStreamBufScalarDelete.hpp - the scalar deleting destructor 0x455160 of a std::strstreambuf-derived object
   (its class is not known; only its vtable slot 0 refers to it). */
#ifndef S4R_IO_STREAM_STRSTREAMBUFSCALARDELETE_HPP
#define S4R_IO_STREAM_STRSTREAMBUFSCALARDELETE_HPP

#include "msvc6.h"

/* 0x455160 (thiscall, one stack argument: the flags; ret 4; returns this): the strstreambuf destructor (MSVCP60 through the IAT),
   then operator delete of the object when bit 0 of the flags is set */
void *CC_THISCALL S4R_StrStreamBufScalarDelete_455160(void *self, uint32_t flags);

#endif
