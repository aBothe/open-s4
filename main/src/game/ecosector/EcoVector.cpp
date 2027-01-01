/**
 * @file EcoVector.cpp
 * @brief EcoVector: the byte insert of an eco sector's vector headers
 * @details
 *   `EcoVector::InsertBytes` (0x423B60, thiscall, ret 0xC) is the insert of one or more bytes into a vector of one-byte elements,
 *   the MSVC6 `_Insert_n` with the value given by address. Its callers are the constructor of CEcoSector (CEcoSector_Ctor.cpp) and
 *   the production building role (CProductionBuildingRole.cpp, which passes its own header at +0x1A0 and keeps its cast).
 *   The EH frame of the original is not in play (the function has none).
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ecosector/EcoVector.hpp"
#include "msvc6_deque.h"
#include "game/ecosector/QueueInsertIterator.hpp"

namespace game::ecosector {

namespace {

/* the record at an address of the vector of deques (0x30 bytes each) */
inline msvc6::DequeRecord<uint16_t> *RecordAt(uint32_t address)
{
    return reinterpret_cast<msvc6::DequeRecord<uint16_t> *>(static_cast<uintptr_t>(address));
}

/* the deque copy constructor (0x478290) between two record addresses */
inline void CopyConstructQueue(uint32_t dst, uint32_t src)
{
    S4R_DequeRecord_CopyConstruct(RecordAt(dst), RecordAt(src));
}

/* the deque assignment operator between a record address and a record */
inline void AssignQueue(uint32_t dst, const msvc6::DequeRecord<uint16_t> *src)
{
    RecordAt(dst)->Assign(*src);
}

inline uint8_t &ByteAt(uintptr_t address)
{
    return *reinterpret_cast<uint8_t *>(address);
}

inline uint32_t &DwordAt(uintptr_t address)
{
    return *reinterpret_cast<uint32_t *>(address);
}

using Queue = msvc6::DequeRecord<uint16_t>;
using QueueIterator = msvc6::DequeIterator<uint16_t>;

inline Queue *QueueAt(uintptr_t address)
{
    return reinterpret_cast<Queue *>(address);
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
            dst->BuyBack();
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
                dst->BuyBack();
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

/* 0x423950 (thiscall, two stack arguments pos and value; ret 8; returns the iterator of the new dword in eax). The listing's helpers:
 * CopyDwords 0x423AF0, FillDwords 0x423B20, CopyDword 0x423D50, the element count 0x420470 (the size before the insert), game_new and
 * game_delete. */
uint32_t EcoVector::InsertDword(uint32_t pos, const void *value)
{
    const uint32_t index = static_cast<uint32_t>(static_cast<int32_t>(pos - begin) >> 2);

    /* room for one more dword: the signed free count, compared as unsigned (a negative count is a large value and counts as room) */
    if (static_cast<uint32_t>(static_cast<int32_t>(capacity - end) >> 2) >= 1) {
        if (static_cast<uint32_t>(static_cast<int32_t>(end - pos) >> 2) >= 1) {
            /* the last dword goes to [end, end + 4); then the dwords from pos to end - 4 move up by one dword, from the top down */
            CopyDwords(end - 4, end, end);
            if (pos != end - 4) {
                uint32_t source = end - 4;
                uint32_t destination = end;
                do {
                    const uint32_t word = DwordAt(source - 4);
                    source -= 4;
                    destination -= 4;
                    DwordAt(destination) = word;
                } while (source != pos);
            }
            /* the value is read after the move, as the original does (the pointer may point into the moved range) */
            DwordAt(pos) = *static_cast<const uint32_t *>(value);
        } else {
            /* pos is the end: the value is stored at the end */
            FillDwords(end, 1, value);
        }
        end += 4;
        return begin + index * 4;
    }

    /* no room: a new block of size + max(size, 1) dwords; size is 0 when there is no block yet */
    const uint32_t oldBegin = begin;
    const uint32_t oldEnd = end;
    const int32_t size = begin != 0 ? static_cast<int32_t>(end - begin) >> 2 : 0;
    int32_t newCount = size + (static_cast<uint32_t>(size) > 1 ? size : 1);
    /* a negative count is passed on as 0 */
    if (newCount < 0)
        newCount = 0;
    const uintptr_t block = reinterpret_cast<uintptr_t>(game_new(static_cast<uint32_t>(newCount) * 4u));

    /* the dwords before pos are copied to the start of the block */
    uintptr_t destination = block;
    for (uint32_t source = oldBegin; source != pos; source += 4, destination += 4)
        CopyDword(static_cast<uint32_t>(destination), reinterpret_cast<const void *>(static_cast<uintptr_t>(source)));

    /* the value follows them, then the dwords from pos to the old end */
    CopyDword(static_cast<uint32_t>(destination), value);
    destination += 4;
    CopyDwords(pos, oldEnd, static_cast<uint32_t>(destination));

    game_delete(reinterpret_cast<void *>(oldBegin));

    capacity = static_cast<uint32_t>(block + static_cast<uint32_t>(newCount) * 4u);
    begin = static_cast<uint32_t>(block);
    end = static_cast<uint32_t>(block + (static_cast<uint32_t>(size) + 1u) * 4u);
    return static_cast<uint32_t>(block + index * 4u);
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
        RecordAt(p)->Drain();
    }
    msvc6::DequeFree(reinterpret_cast<void *>(static_cast<uintptr_t>(begin)));
    begin = 0;
    end = 0;
    capacity = 0;
}

/* 0x476FD0: vector<deque>::insert(pos, count, value). Three cases: too little capacity (a new block of size + max(size, count)
   records, everything is copy-constructed into it and the old records are destroyed); fewer records behind pos than count (the
   tail is copy-constructed count records up, value is copy-constructed into the gap and assigned over the old tail); otherwise
   (the last count records are copy-constructed past the end, the rest of the tail is assigned upwards, value is assigned into
   the gap). The capacity tests are unsigned, as in the original. */
void EcoVector::InsertQueues(uint32_t pos, uint32_t count, const msvc6::DequeRecord<uint16_t> *value)
{
    constexpr uint32_t kRecord = 0x30;
    const auto records = [](uint32_t bytes) { return static_cast<uint32_t>(static_cast<int32_t>(bytes) / 48); };

    if (records(capacity - end) < count) {
        const uint32_t size = static_cast<uint32_t>(Count48());
        const uint32_t grow = (begin != 0 && count < size) ? size : count;
        int32_t newCapacity = static_cast<int32_t>(size + grow);
        if (newCapacity < 0)
            newCapacity = 0;
        const uint32_t block = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game_new(static_cast<uint32_t>(newCapacity) * kRecord)));

        uint32_t out = block;
        for (uint32_t p = begin; p != pos; p += kRecord, out += kRecord)
            CopyConstructQueue(out, p);
        for (uint32_t i = 0; i < count; ++i)
            S4R_DequeRecord_CopyConstruct(RecordAt(out + i * kRecord), value);
        uint32_t tail = out + count * kRecord;
        for (uint32_t p = pos; p != end; p += kRecord, tail += kRecord)
            CopyConstructQueue(tail, p);

        for (uint32_t p = begin; p != end; p += kRecord)
            RecordAt(p)->Drain();
        msvc6::DequeFree(reinterpret_cast<void *>(static_cast<uintptr_t>(begin)));

        capacity = block + static_cast<uint32_t>(newCapacity) * kRecord;
        const uint32_t newSize = count + static_cast<uint32_t>(Count48());   /* from the old begin and end */
        begin = block;
        end = block + newSize * kRecord;
        return;
    }

    const uint32_t oldEnd = end;
    if (records(oldEnd - pos) < count) {
        uint32_t out = pos + count * kRecord;
        for (uint32_t p = pos; p != oldEnd; p += kRecord, out += kRecord)
            CopyConstructQueue(out, p);
        const uint32_t gap = count - records(oldEnd - pos);
        for (uint32_t i = 0; i < gap; ++i)
            S4R_DequeRecord_CopyConstruct(RecordAt(oldEnd + i * kRecord), value);
        for (uint32_t p = pos; p != oldEnd; p += kRecord)
            AssignQueue(p, value);
        end += count * kRecord;
    } else if (count != 0) {
        uint32_t out = oldEnd;
        for (uint32_t p = oldEnd - count * kRecord; p != oldEnd; p += kRecord, out += kRecord)
            CopyConstructQueue(out, p);
        uint32_t src = oldEnd - count * kRecord;
        uint32_t dst = oldEnd;
        while (src != pos) {
            src -= kRecord;
            dst -= kRecord;
            AssignQueue(dst, RecordAt(src));
        }
        for (uint32_t p = pos; p != pos + count * kRecord; p += kRecord)
            AssignQueue(p, value);
        end += count * kRecord;
    }
}

/* 0x4775A0: vector<deque>::erase(first, last). The original has the deque assignment inlined; it is called here. */
uint32_t EcoVector::EraseQueues(uint32_t first, uint32_t last)
{
    uint32_t out = first;
    for (uint32_t p = last; p != end; p += 0x30, out += 0x30)
        AssignQueue(out, RecordAt(p));
    for (uint32_t p = out; p != end; p += 0x30)
        RecordAt(p)->Drain();
    end = out;
    return first;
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
        msvc6::OperatorNew(static_cast<uint32_t>(count) * 2u)));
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

/* 0x49E490 (stdcall, ret 8; no this): Drain() of each record of [first, last), 48 bytes apart. The inlined loop of the original
 * (count test, the iterator step, the pop-front, and the empty case that clears both iterators and frees the map without clearing
 * the map pointer) is DequeRecord::Drain. */
void EcoVector::DrainQueueRange(uint32_t first, uint32_t last)
{
    for (uint32_t p = first; p != last; p += 0x30)
        RecordAt(p)->Drain();
}

/* 0x49E7D0 (stdcall, ret 0xC; no this): the deque copy constructor (0x478290) of value to each of count records from dst, 48 bytes apart. */
void EcoVector::FillQueueRange(uint32_t dst, uint32_t count, uint32_t value)
{
    uint32_t d = dst;
    for (uint32_t k = count; k != 0; --k, d += 0x30)
        CopyConstructQueueRecord(QueueAt(d), QueueAt(value));
}

/* 0x49E8A0 (stdcall, ret 0xC; no this): the copy-assign (0x49FB90) of value to each of count EcoVector records from dst, 16 bytes apart. */
void EcoVector::FillRange(uint32_t dst, uint32_t count, uint32_t value)
{
    uint32_t d = dst;
    for (uint32_t k = count; k != 0; --k, d += 0x10)
        CopyAssign(reinterpret_cast<EcoVector *>(static_cast<uintptr_t>(d)), reinterpret_cast<const EcoVector *>(static_cast<uintptr_t>(value)));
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

void EcoVector::InsertVector(uint32_t pos, const EcoVector &value)
{
    EcoVector *const first = reinterpret_cast<EcoVector *>(begin);
    EcoVector *const last = reinterpret_cast<EcoVector *>(end);
    const int32_t size = Count16();
    const int32_t index = static_cast<int32_t>(pos - begin) >> 4;
    if (capacity != end) {
        for (EcoVector *record = last; record != first + index; --record)
            *record = record[-1];
        CopyAssign(first + index, &value);
        end += sizeof(EcoVector);
        return;
    }

    const int32_t newCapacity = size + (size > 1 ? size : 1);
    EcoVector *const block = static_cast<EcoVector *>(msvc6::OperatorNew(static_cast<uint32_t>(newCapacity) * sizeof(EcoVector)));
    for (int32_t i = 0; i < index; ++i)
        block[i] = first[i];
    CopyAssign(block + index, &value);
    for (int32_t i = index; i < size; ++i)
        block[i + 1] = first[i];
    msvc6::OperatorDelete(first);
    begin = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(block));
    end = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(block + size + 1));
    capacity = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(block + newCapacity));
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

/* 0x423950 (thiscall, ret 8): the hook of EcoVector::InsertDword */
uint32_t CC_THISCALL S4R_EcoVector_InsertDword(game::ecosector::EcoVector *self, uint32_t pos, const void *value)
{
    const uint32_t r = self->InsertDword(pos, value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x476D10 (thiscall, ret 0): the hook of EcoVector::DestroyQueueRecords */
void CC_THISCALL S4R_EcoVector_InsertQueues(game::ecosector::EcoVector *self, uint32_t pos, uint32_t count,
                                            const msvc6::DequeRecord<uint16_t> *value)
{
    self->InsertQueues(pos, count, value);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_EcoVector_EraseQueues(game::ecosector::EcoVector *self, uint32_t first, uint32_t last)
{
    const uint32_t r = self->EraseQueues(first, last);
    S4R_NO_TAIL_JUMP();
    return r;
}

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

/* 0x49E490 (stdcall, ret 8): the hook of EcoVector::DrainQueueRange */
void CC_STDCALL S4R_EcoVector_DrainQueueRange(uint32_t first, uint32_t last)
{
    game::ecosector::EcoVector::DrainQueueRange(first, last);
    S4R_NO_TAIL_JUMP();
}

/* 0x49E7D0 (stdcall, ret 0xC): the hook of EcoVector::FillQueueRange */
void CC_STDCALL S4R_EcoVector_FillQueueRange(uint32_t dst, uint32_t count, uint32_t value)
{
    game::ecosector::EcoVector::FillQueueRange(dst, count, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x49E8A0 (stdcall, ret 0xC): the hook of EcoVector::FillRange */
void CC_STDCALL S4R_EcoVector_FillRange(uint32_t dst, uint32_t count, uint32_t value)
{
    game::ecosector::EcoVector::FillRange(dst, count, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x49E790 (stdcall, ret 0xC): the hook of EcoVector::CopyQueueRange */
uint32_t CC_STDCALL S4R_EcoVector_CopyQueueRange(uint32_t first, uint32_t last, uint32_t dst)
{
    const uint32_t r = game::ecosector::EcoVector::CopyQueueRange(first, last, dst);
    S4R_NO_TAIL_JUMP();
    return r;
}
