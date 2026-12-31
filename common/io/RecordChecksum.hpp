/* io/RecordChecksum.hpp - the size bound and the checksum of a packed record (save chunks and library files) */
#pragma once

#include "msvc6.h"

/* 0x5891E0: the worst-case packed size of n bytes, plus 0x20 */
unsigned CC_CDECL S4R_PackedBound(unsigned n);
/* 0x404DA0: the CRC-32 (no inversion) of n bytes, low 16 bits, the two bytes swapped. The record stores this value. */
unsigned CC_STDCALL S4R_RecordChecksum(const uint8_t *p, unsigned n);
