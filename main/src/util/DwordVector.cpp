/*
 * DwordVector.cpp - DwordVector (DwordVector.hpp): the insert 0x410860 and the copy 0x417E80.
 * The insert is the usual MSVC 6 fill insert: room at the end moves the tail, otherwise the vector is reallocated.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "util/DwordVector.hpp"

using util::DwordVector;

namespace util {

/* 0x410860 (thiscall, three arguments) */
void DwordVector::InsertN(uint32_t *pos, uint32_t count, const uint32_t *value)
{
    uint32_t *oldEnd = end;
    if (count <= (uint32_t)(cap - end)) {
        uint32_t after = (uint32_t)(oldEnd - pos);
        if (after < count) {
            /* fewer elements after pos than count: copy them forward by count, fill the new tail and the gap */
            if (pos != oldEnd) {
                uint32_t *dst = pos + count;
                for (uint32_t *src = pos; src != oldEnd; src++, dst++)
                    *dst = *src;
            }
            uint32_t *tail = oldEnd;
            for (uint32_t i = count - after; i != 0; i--)
                *tail++ = *value;
            for (uint32_t *p = pos; p != oldEnd; p++)
                *p = *value;
        } else {
            /* the last count elements go to the new tail; the rest moves backward; then the gap is filled */
            if (count != 0) {
                uint32_t *dst = end;
                for (uint32_t *src = end - count; src != end; src++, dst++)
                    *dst = *src;
            }
            uint32_t *dst = end;
            for (uint32_t *src = end - count; src != pos; ) {
                src--;
                dst--;
                *dst = *src;
            }
            for (uint32_t *p = pos; p != pos + count; p++)
                *p = *value;
        }
        end = oldEnd + count;
        return;
    }

    /* reallocation: the new capacity is size + max(size, count) */
    uint32_t size = (begin != 0) ? (uint32_t)(end - begin) : 0;
    uint32_t grow = (size > count) ? size : count;
    uint32_t newCap = size + grow;
    uint32_t *block = util::NewArray<uint32_t>(newCap);
    uint32_t *out = block;
    for (uint32_t *src = begin; src != pos; src++)
        *out++ = *src;
    for (uint32_t i = count; i != 0; i--)
        *out++ = *value;
    for (uint32_t *src = pos; src != end; src++)
        *out++ = *src;
    if (begin != 0)
        game_delete(begin);
    cap = block + newCap;
    begin = block;
    end = block + size + count;
}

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

}

/* the hook entries */
void CC_THISCALL S4R_DwordVector_InsertN(util::DwordVector *self, uint32_t *pos, uint32_t count, const uint32_t *value)
{
    self->InsertN(pos, count, value);
}

uint32_t *CC_CDECL S4R_CopyDwords(const uint32_t *first, const uint32_t *last, uint32_t *dest)
{
    return util::CopyDwords(first, last, dest);
}
