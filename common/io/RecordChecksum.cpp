/* io/RecordChecksum.cpp - see RecordChecksum.hpp */
#include "io/RecordChecksum.hpp"
#include "util/Crc32.hpp"

/* 0x5891E0: the worst-case packed size of n bytes, plus 0x20 */
unsigned CC_CDECL S4R_PackedBound(unsigned n)
{
    return (n >> 1) + 0x20 + n;
}

/* 0x404DA0: the CRC-32 (table at 0xA34120, no inversion) of n bytes, low 16 bits, the two bytes swapped.
 * The record stores this value. */
unsigned CC_STDCALL S4R_RecordChecksum(const uint8_t *p, unsigned n)
{
    return util::Crc32::Swapped16(util::Crc32::Update(0, p, n));
}
