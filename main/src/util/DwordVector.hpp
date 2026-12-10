/* util/DwordVector.hpp - a vector of dwords as the game's MSVC 6 code uses it (no game class: a helper, see s4.h) */
#ifndef S4R_DWORDVECTOR_HPP
#define S4R_DWORDVECTOR_HPP

#include "msvc6.h"

/* DwordVector.cpp */

namespace util {

/* begin at +4, end at +8, capacity end at +0xC (the layout of the vectors of the animal manager; the first dword is
   not used here). */
struct DwordVector {
    uint32_t  pad00;
    uint32_t *begin;   /* +0x04 */
    uint32_t *end;     /* +0x08 */
    uint32_t *cap;     /* +0x0C */

    /* 0x410860 (thiscall, three arguments): insert count copies of *value at pos; reallocates when the capacity
       is too small (the new capacity is the size plus the larger of the size and count) */
    void InsertN(uint32_t *pos, uint32_t count, const uint32_t *value);
};

static_assert(offsetof(util::DwordVector, begin) == 0x04, "begin");
static_assert(offsetof(util::DwordVector, end) == 0x08, "end");
static_assert(offsetof(util::DwordVector, cap) == 0x0C, "cap");
static_assert(sizeof(util::DwordVector) == 0x10, "util::DwordVector size");

/* 0x417E80 (cdecl, three arguments): copies the dwords of [first, last) to dest and returns the end of the copy */
uint32_t *CopyDwords(const uint32_t *first, const uint32_t *last, uint32_t *dest);

}

/* the hook entries */
void CC_THISCALL S4R_DwordVector_InsertN(util::DwordVector *self, uint32_t *pos, uint32_t count, const uint32_t *value);
uint32_t *CC_CDECL S4R_CopyDwords(const uint32_t *first, const uint32_t *last, uint32_t *dest);

#endif
