/* util/Adler32.hpp - the Adler-32 checksum of the game's runtime (the zlib algorithm; BaseLib) */
#ifndef S4R_ADLER32_HPP
#define S4R_ADLER32_HPP

#include "msvc6.h"

namespace util {

/* 0x58A740 (stdcall, three stack arguments: the bytes, their count and the checksum so far; ret 0xC): the Adler-32 of the
   bytes continued from adler (1 for a new one). A null pointer returns adler as it is. The sums are reduced modulo 65521
   after every 0x15B0 bytes, as zlib does. */
uint32_t Adler32(const void *bytes, uint32_t length, uint32_t adler);

}

uint32_t CC_STDCALL S4R_Adler32(const void *bytes, uint32_t length, uint32_t adler);

#endif
