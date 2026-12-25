/* io/stream/CIStrStreamScalarDelete.hpp - the scalar deleting destructor 0x455180 of a CIStrStream object (io::stream::CIStrStream,
   the istrstream whose ios_base virtual base is at +0x58). The entry is reached through the ios sub-object, as the original's is. */
#ifndef S4R_IO_STREAM_CISTRSTREAMSCALARDELETE_HPP
#define S4R_IO_STREAM_CISTRSTREAMSCALARDELETE_HPP

#include "msvc6.h"

/* 0x455180 (thiscall, one stack argument: the flags; ret 4; returns the object start): the ecx is the ios_base sub-object at +0x58.
   The istrstream destructor and the basic_ios destructor (MSVCP60) run on it, then operator delete of the object (ios - 0x58)
   when bit 0 of the flags is set. */
void *CC_THISCALL S4R_CIStrStreamScalarDelete_455180(void *iosBase, uint32_t flags);

#endif
