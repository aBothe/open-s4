/**
 * @file EcoVector.cpp
 * @brief EcoVector: the byte insert of an eco sector's vector headers
 * @details
 *   `EcoVector::InsertBytes` (0x423B60, thiscall, ret 0xC) is the insert of one or more bytes into a vector of one-byte elements,
 *   the MSVC6 `_Insert_n` with the value given by address. Its callers are the constructor of CEcoSector (CEcoSector_Ctor.cpp) and
 *   the production building role (CProductionBuildingRole.cpp, which passes its own header at +0x1A0 and keeps its cast).
 *   The EH frame of the original is not in play (the function has none).
 */
#include "s4.h"
#include "game/ecosector/EcoVector.hpp"

namespace game::ecosector {

namespace {

inline uint8_t &ByteAt(uintptr_t address)
{
    return *reinterpret_cast<uint8_t *>(address);
}

} /* namespace */

/* 0x423B60 (thiscall, pos, count and the value's address as stack arguments; ret 0xC) */
void EcoVector::InsertBytes(uint32_t pos, uint32_t count, const void *value)
{
    const uint8_t *const src = static_cast<const uint8_t *>(value);

    if (capacity - end >= count) {
        /* the storage has room: the bytes from pos to the end move up by count */
        if (end - pos >= count) {
            if (count == 0)
                return;
            /* the last count bytes go to [end, end + count) (forward: the two ranges do not overlap) */
            for (uintptr_t s = end - count, d = end; s != end; ++s, ++d) {
                if (d)
                    ByteAt(d) = ByteAt(s);
            }
            /* [pos, end - count) moves up by count, from the top down */
            if (pos != end - count) {
                uintptr_t s = end - count;
                uintptr_t d = end;
                do {
                    const uint8_t b = ByteAt(s - 1);
                    --s;
                    --d;
                    ByteAt(d) = b;
                } while (s != pos);
            }
            /* the gap [pos, pos + count) gets the value */
            for (uintptr_t f = pos; f != uintptr_t(pos) + count; ++f)
                ByteAt(f) = *src;
            end += count;
            return;
        }

        /* fewer than count bytes after pos: they move to [pos + count, end + count) */
        if (pos != end) {
            uintptr_t d = uintptr_t(pos) + count;
            for (uintptr_t s = pos; s != end; ++s, ++d) {
                if (d)
                    ByteAt(d) = ByteAt(s);
            }
        }
        /* [end, pos + count) gets the value */
        uintptr_t c = end;
        for (uint32_t k = pos - end + count; k != 0; --k, ++c) {
            if (c)
                ByteAt(c) = *src;
        }
        /* [pos, end) gets the value (the old bytes there were moved above) */
        for (uintptr_t f = pos; f != end; ++f)
            ByteAt(f) = *src;
        end += count;
        return;
    }

    /* no room: a new block of size + max(size, count) bytes; size is 0 when there is no block yet */
    const uint32_t oldBegin = begin;
    const uint32_t size = begin != 0 ? end - begin : 0;
    const uint32_t grow = count < size ? size : count;
    const uint32_t newLen = size + grow;
    /* a negative length (signed) is passed to operator new as 0 */
    const uint32_t allocLen = static_cast<int32_t>(newLen) < 0 ? 0 : newLen;
    const uintptr_t block = reinterpret_cast<uintptr_t>(game_new(allocLen));

    /* the bytes before pos are copied to the start of the block */
    {
        uintptr_t s = oldBegin;
        uintptr_t d = block;
        while (s != pos) {
            if (d)
                ByteAt(d) = ByteAt(s);
            ++s;
            ++d;
        }
    }

    /* the count copies of the value follow them (the cursor stops at the end of the copied prefix) */
    const uintptr_t afterPrefix = block + (uintptr_t(pos) - oldBegin);
    {
        uintptr_t f = afterPrefix;
        for (uint32_t k = 0; k < count; ++k, ++f) {
            if (f)
                ByteAt(f) = *src;
        }
    }

    /* the bytes from pos to the old end follow the copies */
    {
        uintptr_t d = afterPrefix + count;
        if (pos != end) {
            for (uintptr_t s = pos; s != end; ++s, ++d) {
                if (d)
                    ByteAt(d) = ByteAt(s);
            }
        }
    }

    game_delete(reinterpret_cast<void *>(uintptr_t(oldBegin)));

    capacity = static_cast<uint32_t>(block + newLen);
    begin = static_cast<uint32_t>(block);
    end = static_cast<uint32_t>(block + size + count);
}

} /* namespace game::ecosector */

/* 0x423B60 (thiscall, ret 0xC): the hook of EcoVector::InsertBytes */
void CC_THISCALL S4R_EcoVector_InsertBytes(game::ecosector::EcoVector *self, uint32_t pos, uint32_t count, const void *value)
{
    self->InsertBytes(pos, count, value);
    S4R_NO_TAIL_JUMP();
}
