/* util/ZeroedDwordTable.hpp - a block of 137 zeroed DWORDs (0x224 bytes) whose pointer is kept in a slot of its owner. The owner
 * is not known: the packed-file decoder (io/PackedDecoder.cpp) is not rebuilt, so the name is a guess.
 */
#ifndef S4R_UTIL_ZEROEDDWORDTABLE_HPP
#define S4R_UTIL_ZEROEDDWORDTABLE_HPP

#include "msvc6.h"

namespace util {

/* 0x59FFD0 (thiscall, no argument; plain ret): allocates 0x224 bytes (operator new, 0x5B0242), stores the block at *slot and
 * zeroes its 137 DWORDs. Returns the slot (eax). */
void **AllocZeroedDwordTable(void **slot);

}

void **CC_THISCALL S4R_AllocZeroedDwordTable(void **slot); /* 0x59FFD0 */

#endif
