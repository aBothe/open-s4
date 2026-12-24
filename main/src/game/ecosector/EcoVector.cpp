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
#include "msvc6_deque.h"
#include "game/ecosector/QueueInsertIterator.hpp"

namespace game::ecosector {

namespace {

inline uint8_t &ByteAt(uintptr_t address)
{
    return *reinterpret_cast<uint8_t *>(address);
}

using Queue = msvc6::DequeRecord<uint16_t>;
using QueueIterator = msvc6::DequeIterator<uint16_t>;

inline Queue *QueueAt(uintptr_t address)
{
    return reinterpret_cast<Queue *>(address);
}

/* the back block growth of a queue (0x477DA0, thiscall, no arguments; ret 0; not rebuilt): the next block at the back */
inline void NextBackBlock(Queue *queue)
{
    ((void(CC_THISCALL *)(void *))0x00477DA0)(queue);
}

/* 0x478290 (cdecl, two arguments destination, source; plain ret): the copy constructor of an EcoSectorQueue record. Nothing when the
 * destination is null. The tag byte is copied, the fields +4..+0x2C are cleared, and then every element of the source, from its begin
 * to its end and block by block, is pushed at the back of the destination: the back block grows (0x477DA0) when the deque is empty or
 * the end block is full, the count goes up by one per element. The EH frame of the original is left out. */
void CopyConstructQueueRecord(Queue *dst, const Queue *src)
{
    if (dst == nullptr)
        return;
    *reinterpret_cast<uint8_t *>(dst) = *reinterpret_cast<const uint8_t *>(src);
    dst->begin.Clear();
    dst->end.Clear();
    dst->map = nullptr;
    dst->mapSize = 0;
    dst->count = 0;

    uint16_t *cur = src->begin.cur;
    uint16_t **node = src->begin.node;
    uint16_t *blockEnd = src->begin.blockEnd;
    uint16_t *const sourceEnd = src->end.cur;
    if (cur == sourceEnd)
        return;
    do {
        if (dst->count == 0 || dst->end.cur == dst->end.blockEnd) {
            /* the slow path: the back block is grown first, then the end cursor takes the place */
            NextBackBlock(dst);
            uint16_t *const place = dst->end.cur;
            dst->end.cur = place + 1;
            if (place != nullptr)
                *place = *cur;
        } else {
            uint16_t *const place = dst->end.cur;
            uint16_t *const next = place + 1;
            dst->end.cur = next;
            if (next == dst->end.blockEnd) {
                if (place != nullptr)
                    *place = *cur;
                NextBackBlock(dst);
            } else if (place != nullptr) {
                *place = *cur;
            }
        }
        ++dst->count;
        /* the source iterator moves one element, across the block end into the next block */
        ++cur;
        if (cur == blockEnd) {
            ++node;
            cur = *node;
            blockEnd = cur + msvc6::DequeIterator<uint16_t>::BlockElems;
        }
    } while (cur != sourceEnd);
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

/* 0x476D10 (thiscall, no arguments; ret 0). The records are EcoSectorQueue (0x30 bytes): the deque of each record is drained
 * from its front, one element per step: begin.cur moves one uint16 on and the count drops; when the count is 0 or the iterator
 * reached the end of its block, PopFront frees the block (and the map when the deque is then empty). The records visited are
 * those from the begin to the end the vector had when the call began (the end is read once). Then the storage is freed and the
 * three words are zeroed. The original's SEH frame is not reproduced: nothing in the body catches. The eax left at the ret is
 * not reproduced: no caller reads it (0x5B5D69 is a jump from an unwind funclet, 0x49804C ignores eax). */
void EcoVector::DestroyQueueRecords()
{
    const uint32_t last = end;
    for (uint32_t p = begin; p != last; p += 0x30) {
        msvc6::DequeRecord<uint16_t> *rec = reinterpret_cast<msvc6::DequeRecord<uint16_t> *>(static_cast<uintptr_t>(p));
        while (rec->count != 0) {
            rec->begin.cur += 1;
            rec->count -= 1;
            if (rec->count == 0 || rec->begin.cur == rec->begin.blockEnd)
                rec->PopFront();
        }
    }
    msvc6::DequeFree(reinterpret_cast<void *>(static_cast<uintptr_t>(begin)));
    begin = 0;
    end = 0;
    capacity = 0;
}

/* 0x423910 (thiscall, no arguments; ret 0): operator delete of begin (unconditional, as the original), then the three words are zeroed. */
void EcoVector::ReleaseStorage()
{
    game_delete(reinterpret_cast<void *>(static_cast<uintptr_t>(begin)));
    begin = 0;
    end = 0;
    capacity = 0;
}

/* 0x49E100 (thiscall, one argument; ret 4): the kind byte is copied, begin, end and capacity are zeroed; returns this. */
EcoVector *EcoVector::InitFromTag(const uint8_t *tag)
{
    this->tag = *tag;
    begin = 0;
    end = 0;
    capacity = 0;
    return this;
}

/* 0x49E720 (stdcall, ret 8): ReleaseStorage of each element of [first, last) (the original deletes begin and zeroes the three words). */
void EcoVector::ReleaseRange(uint32_t first, uint32_t last)
{
    for (uintptr_t s = first; s != last; s += 0x10)
        reinterpret_cast<EcoVector *>(s)->ReleaseStorage();
}

/* 0x49FB90 (cdecl, two arguments dst, src; plain ret; no result in eax): see EcoVector::CopyAssign */
void EcoVector::CopyAssign(EcoVector *dst, const EcoVector *src)
{
    if (dst == nullptr)
        return;
    dst->tag = src->tag;
    /* the item count of the source: (end - begin) as a signed dword shifted right by 1, zero when begin is null or negative */
    int32_t count = 0;
    if (src->begin != 0)
        count = static_cast<int32_t>(src->end - src->begin) >> 1;
    if (count < 0)
        count = 0;
    /* operator new of two bytes per item (0x5B0242, cdecl; called even for zero bytes) */
    const uint32_t block = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
        ((void *(CC_CDECL *)(uint32_t))0x005B0242u)(static_cast<uint32_t>(count) * 2u)));
    dst->begin = block;
    /* the items are copied 2 bytes at a time up to the source end; a null cursor is skipped but still advances */
    uint32_t cursor = block;
    const uint32_t sourceEnd = src->end;
    for (uint32_t s = src->begin; s != sourceEnd; s += 2, cursor += 2) {
        if (cursor != 0)
            *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(cursor)) = *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(s));
    }
    dst->end = cursor;
    dst->capacity = cursor;
}

/* 0x49E860 (stdcall, ret 0xC): the copy-assign of each element of [first, last) to dst, 16 bytes apart. */
uint32_t EcoVector::CopyRange(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t d = dst;
    if (first == last)
        return d;
    for (uint32_t s = first; s != last; s += 0x10, d += 0x10)
        CopyAssign(reinterpret_cast<EcoVector *>(static_cast<uintptr_t>(d)), reinterpret_cast<const EcoVector *>(static_cast<uintptr_t>(s)));
    return d;
}

/* 0x49E790 (stdcall, ret 0xC): the deque copy constructor of each 0x30-byte record of [first, last), 48 bytes apart. */
uint32_t EcoVector::CopyQueueRange(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t d = dst;
    if (first == last)
        return d;
    for (uint32_t s = first; s != last; s += 0x30, d += 0x30)
        CopyConstructQueueRecord(QueueAt(d), QueueAt(s));
    return d;
}

/* 0x423AF0 (stdcall, ret 0xC; no this): the dword copy of [first, last) to out. A null out is not written, the cursor advances. */
uint32_t EcoVector::CopyDwords(uint32_t first, uint32_t last, uint32_t out)
{
    uintptr_t d = out;
    for (uintptr_t s = first; s != last; s += 4, d += 4) {
        if (d)
            *reinterpret_cast<uint32_t *>(d) = *reinterpret_cast<const uint32_t *>(s);
    }
    return static_cast<uint32_t>(d);
}

/* 0x423B20 (stdcall, ret 0xC; no this): count copies of the dword at value into dst. count 0 gives 0 (the original's eax is the count). */
uint32_t EcoVector::FillDwords(uint32_t dst, uint32_t count, const void *value)
{
    if (count == 0)
        return 0;
    uintptr_t d = dst;
    for (uint32_t k = count; k != 0; --k, d += 4) {
        if (d)
            *reinterpret_cast<uint32_t *>(d) = *static_cast<const uint32_t *>(value);
    }
    return static_cast<uint32_t>(d);
}

/* 0x423D50 (cdecl, ret 0; static): the dword at value is stored to out when out is not null; eax (the result) is out or 0. */
uint32_t EcoVector::CopyDword(uint32_t out, const void *value)
{
    if (out == 0)
        return 0;
    *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(out)) = *static_cast<const uint32_t *>(value);
    return out;
}

/* 0x4238F0 (thiscall, ret 0): the end word of the vector. */
uint32_t EcoVector::EndAddress() const
{
    return end;
}

/* 0x423D30 (cdecl, ret 0; no this): the byte copy of [first, last) to out, with no null check (as the original). */
uint32_t EcoVector::CopyBytes(uint32_t first, uint32_t last, uint32_t out)
{
    uintptr_t d = out;
    for (uintptr_t s = first; s != last; ++s, ++d)
        *reinterpret_cast<uint8_t *>(d) = *reinterpret_cast<const uint8_t *>(s);
    return static_cast<uint32_t>(d);
}

} /* namespace game::ecosector */

/* 0x423910 (thiscall, ret 0): the hook of EcoVector::ReleaseStorage */
void CC_THISCALL S4R_EcoVector_ReleaseStorage(game::ecosector::EcoVector *self)
{
    self->ReleaseStorage();
    S4R_NO_TAIL_JUMP();
}

/* 0x423AF0 (stdcall, ret 0xC): the hook of EcoVector::CopyDwords */
uint32_t CC_STDCALL S4R_EcoVector_CopyDwords(uint32_t first, uint32_t last, uint32_t out)
{
    const uint32_t r = game::ecosector::EcoVector::CopyDwords(first, last, out);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x423B20 (stdcall, ret 0xC): the hook of EcoVector::FillDwords */
uint32_t CC_STDCALL S4R_EcoVector_FillDwords(uint32_t dst, uint32_t count, const void *value)
{
    const uint32_t r = game::ecosector::EcoVector::FillDwords(dst, count, value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x423D50 (cdecl, ret 0): the hook of EcoVector::CopyDword */
uint32_t CC_CDECL S4R_EcoVector_CopyDword(uint32_t out, const void *value)
{
    const uint32_t r = game::ecosector::EcoVector::CopyDword(out, value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4238F0 (thiscall, ret 0): the hook of EcoVector::EndAddress */
uint32_t CC_THISCALL S4R_EcoVector_EndAddress(const game::ecosector::EcoVector *self)
{
    const uint32_t r = self->EndAddress();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x423D30 (cdecl, ret 0): the hook of EcoVector::CopyBytes */
uint32_t CC_CDECL S4R_EcoVector_CopyBytes(uint32_t first, uint32_t last, uint32_t out)
{
    const uint32_t r = game::ecosector::EcoVector::CopyBytes(first, last, out);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_CDECL S4R_EcoVector_CopyAssign(game::ecosector::EcoVector *dst, const game::ecosector::EcoVector *src)
{
    game::ecosector::EcoVector::CopyAssign(dst, src);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_DequeRecord_CopyConstruct(msvc6::DequeRecord<uint16_t> *dst, const msvc6::DequeRecord<uint16_t> *src)
{
    game::ecosector::CopyConstructQueueRecord(dst, src);
    S4R_NO_TAIL_JUMP();
}

/* 0x423B60 (thiscall, ret 0xC): the hook of EcoVector::InsertBytes */
void CC_THISCALL S4R_EcoVector_InsertBytes(game::ecosector::EcoVector *self, uint32_t pos, uint32_t count, const void *value)
{
    self->InsertBytes(pos, count, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x476D10 (thiscall, ret 0): the hook of EcoVector::DestroyQueueRecords */
void CC_THISCALL S4R_EcoVector_DestroyQueueRecords(game::ecosector::EcoVector *self)
{
    self->DestroyQueueRecords();
    S4R_NO_TAIL_JUMP();
}


/* 0x4FC190 (thiscall, no arguments; ret 0): see EcoVector.hpp */
int32_t CC_THISCALL S4R_EcoVector_Count8(const game::ecosector::EcoVector *self)
{
    int32_t r = self->Count8();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x49E700 (thiscall, ret 0): see EcoVector.hpp */
int32_t CC_THISCALL S4R_EcoVector_Count16(const game::ecosector::EcoVector *self)
{
    int32_t r = self->Count16();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x49E100 (thiscall, ret 4): the hook of EcoVector::InitFromTag */
game::ecosector::EcoVector *CC_THISCALL S4R_EcoVector_InitFromTag(game::ecosector::EcoVector *self, const uint8_t *tag)
{
    game::ecosector::EcoVector *r = self->InitFromTag(tag);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x49E720 (stdcall, ret 8): the hook of EcoVector::ReleaseRange */
void CC_STDCALL S4R_EcoVector_ReleaseRange(uint32_t first, uint32_t last)
{
    game::ecosector::EcoVector::ReleaseRange(first, last);
    S4R_NO_TAIL_JUMP();
}

/* 0x49E860 (stdcall, ret 0xC): the hook of EcoVector::CopyRange */
uint32_t CC_STDCALL S4R_EcoVector_CopyRange(uint32_t first, uint32_t last, uint32_t dst)
{
    const uint32_t r = game::ecosector::EcoVector::CopyRange(first, last, dst);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x49E790 (stdcall, ret 0xC): the hook of EcoVector::CopyQueueRange */
uint32_t CC_STDCALL S4R_EcoVector_CopyQueueRange(uint32_t first, uint32_t last, uint32_t dst)
{
    const uint32_t r = game::ecosector::EcoVector::CopyQueueRange(first, last, dst);
    S4R_NO_TAIL_JUMP();
    return r;
}
