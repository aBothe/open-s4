/**
 * @file DwordVector.cpp
 * @brief DwordVector (= `msvc6::Vector<uint32_t>`, `src/msvc6_vector.h`: first +4, last +8, end +0xC)
 * @details
 *   the insert 0x410860 (the generic `msvc6::Vector<T>::InsertN`: count copies at a position; reallocation makes the size plus the larger of size and count) and the copy 0x417E80 (`CopyDwords`, cdecl). 0x417E00 (a no-op, three bytes) stays original: too short for a hook. Checked: 958 inserts in a Romans 1 run (with and without the hooks, identical traces).
 */

/*
 * DwordVector.cpp - DwordVector (DwordVector.hpp): the insert 0x410860 and the copy 0x417E80.
 * DwordVector is msvc6::Vector<uint32_t>; its InsertN (the VC6 fill insert, msvc6_vector.h) is the insert of the
 * original. This file keeps the hook entry of 0x410860 and the copy.
 */
#include "msvc6.h"
#include "util/DwordVector.hpp"

namespace util {

/* 0x417E80 (cdecl) */
uint32_t *CopyDwords(const uint32_t *first, const uint32_t *last, uint32_t *dest)
{
    if (first == last)
        return dest;
    do {
        *dest++ = *first++;
    } while (first != last);
    return dest;
}

/* 0x40DF00 (cdecl): the count is the byte size shifted right (signed), the loop runs while the index is below it */
uint32_t MaxDword(const DwordVector *vec)
{
    uint32_t max = 0;
    const uint32_t *begin = vec->first;
    if (begin) {
        const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<const uint8_t *>(vec->last) - reinterpret_cast<const uint8_t *>(begin)) >> 2);
        for (uint32_t i = 0; i < count; ++i) {
            if (begin[i] > max)
                max = begin[i];
        }
    }
    return max;
}

}

/* the hook entries */
/* 0x42F6E0 (thiscall, pos, count and value as stack arguments, ret 0xC): the fill insert of 0x410860 for dword vectors of
 * another caller; the same generic algorithm, so the same code path */
void CC_THISCALL S4R_DwordVector_InsertN_42F6E0(util::DwordVector *self, uint32_t *pos, uint32_t count, const uint32_t *value)
{
    self->InsertN(pos, count, value);
}

void CC_THISCALL S4R_DwordVector_InsertN(util::DwordVector *self, uint32_t *pos, uint32_t count, const uint32_t *value)
{
    self->InsertN(pos, count, value);
}

util::DwordVector *CC_THISCALL S4R_DwordVector_Construct_5015F0(util::DwordVector *self, const uint8_t *allocByte)
{
    return self->Construct(allocByte);
}

uint32_t *CC_CDECL S4R_CopyDwords(const uint32_t *first, const uint32_t *last, uint32_t *dest)
{
    return util::CopyDwords(first, last, dest);
}

uint32_t CC_CDECL S4R_DwordVector_MaxDword(const util::DwordVector *vec)
{
    return util::MaxDword(vec);
}
