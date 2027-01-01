/**
 * @file EcoVector_InsertByte.cpp
 * @brief EcoVector::InsertByte: vector<byte>::insert(pos, value) for a single byte given by address.
 * @details
 *   Callers: the byte inserts of the eco sector constructor and load code (0x498BA3, 0x499A53 and others). They ignore the result, which
 *   is the iterator of the new byte on every path. The helpers are the byte copy and fill of util (0x49E800, 0x49E830).
 */
#include "util/ByteRanges.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ecosector/EcoVector.hpp"

namespace game::ecosector {

namespace {

/* 0x49FB70 (cdecl, two arguments dst, src; plain ret): the byte at src is stored at dst; nothing when dst is null. */
inline void CopyByte(uintptr_t dst, uintptr_t src)
{
    if (dst != 0)
        *reinterpret_cast<uint8_t *>(dst) = *reinterpret_cast<const uint8_t *>(src);
}

inline uint8_t &ByteAt(uint32_t address)
{
    return *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(address));
}

} /* namespace */

/* 0x49E2F0 (thiscall, two stack arguments: pos (an address in the vector), value (the address of the byte); ret 8; returns the address
 * of the new byte, begin + the index of pos, on every path). */
uint32_t EcoVector::InsertByte(uint32_t pos, const uint8_t *value)
{
    const uint32_t index = pos - begin;
    const uint32_t valueAddress = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(value));

    if (capacity - end >= 1) {
        if (end - pos >= 1) {
            /* the last byte goes to end, the bytes from end - 2 down to pos move up one, then pos gets the value */
            util::CopyBytes(end - 1, end, end);
            if (pos != end - 1) {
                uint32_t source = end - 1;
                uint32_t destination = end;
                do {
                    const uint8_t moved = ByteAt(source - 1);
                    --source;
                    --destination;
                    ByteAt(destination) = moved;
                } while (source != pos);
            }
            ByteAt(pos) = *value;
        } else {
            /* pos is the end: one byte is filled there (the copy of the empty range before it is left out) */
            util::FillBytes(end, pos - end + 1, valueAddress);
        }
        end += 1;
        return begin + index;
    }

    /* no room: a new block of size + max(size, 1) bytes; size is 0 when there is no block yet */
    const uint32_t size = begin != 0 ? end - begin : 0;
    const uint32_t grow = size > 1 ? size : 1;
    int32_t newCapacity = static_cast<int32_t>(size + grow);
    if (newCapacity < 0)
        newCapacity = 0;
    const uintptr_t block = reinterpret_cast<uintptr_t>(game_new(static_cast<uint32_t>(newCapacity)));

    const uintptr_t oldBegin = begin;
    const uintptr_t oldEnd = end;
    uintptr_t destination = block;
    /* the bytes before pos are copied to the start of the block */
    for (uintptr_t source = oldBegin; source != pos; ++source, ++destination)
        CopyByte(destination, source);
    /* the new byte, then the bytes from pos to the old end */
    CopyByte(destination, valueAddress);
    ++destination;
    for (uintptr_t source = pos; source != oldEnd; ++source, ++destination)
        CopyByte(destination, source);

    game_delete(reinterpret_cast<void *>(oldBegin));
    capacity = static_cast<uint32_t>(block) + static_cast<uint32_t>(newCapacity);
    begin = static_cast<uint32_t>(block);
    end = static_cast<uint32_t>(block) + size + 1;
    return begin + index;
}

} /* namespace game::ecosector */

/* 0x49E2F0 (thiscall, ret 8): the hook of EcoVector::InsertByte */
uint32_t CC_THISCALL S4R_EcoVector_InsertByte(game::ecosector::EcoVector *self, uint32_t pos, const uint8_t *value)
{
    const uint32_t r = self->InsertByte(pos, value);
    S4R_NO_TAIL_JUMP();
    return r;
}
