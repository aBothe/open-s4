/* util/ZeroedDwordTable.cpp - see ZeroedDwordTable.hpp. */
#include "msvc6.h"
#include "util/ZeroedDwordTable.hpp"

namespace util {

#define ZEROED_DWORD_TABLE_BYTES 0x224u /* 137 DWORDs; the original zeroes 0x89 DWORDs with rep stosd */

/* 0x59FFD0 (thiscall; plain ret): the pointer is stored first, then the block is zeroed, as in the original. */
void **AllocZeroedDwordTable(void **slot)
{
    void *const block = msvc6::OperatorNew(ZEROED_DWORD_TABLE_BYTES);
    *slot = block;
    __builtin_memset(block, 0, ZEROED_DWORD_TABLE_BYTES);
    return slot;
}

}

/* 0x59FFD0 */
void **CC_THISCALL S4R_AllocZeroedDwordTable(void **slot)
{
    void **const result = util::AllocZeroedDwordTable(slot);
    S4R_NO_TAIL_JUMP();
    return result;
}
