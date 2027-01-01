/**
 * @file EcoVector_ResizeQueues.cpp
 * @brief EcoVector::ResizeQueues: vector<deque>::resize(count, value) for the 0x30-byte EcoSectorQueue records.
 * @details
 *   Its one caller is the constructor of CEcoSector (0x4998C8): 43 records, value = a record built in the caller's frame. The caller reads
 *   the record count from its own frame after the call, not eax, so the eax of the original is not reproduced.
 */
#include "util/ByteRanges.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ecosector/EcoVector.hpp"
#include "msvc6_deque.h"

namespace game::ecosector {

namespace {

constexpr uint32_t kQueueRecordBytes = 0x30;

/* the address of a value record as the helpers of this class take it (an uint32 address) */
inline uint32_t AddressOf(const msvc6::DequeRecord<uint16_t> *value)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(value));
}

} /* namespace */

/* 0x49DE90 (thiscall, two stack arguments: newCount in records, the address of the value record; ret 8; no result in eax).
 * The original's copy loop of the shrink path (0x4783A0 from the old end to the old end) is never entered: its counter starts at the
 * end, so it is left out. The shrink drains the records from the new end to the old end (DequeRecord::Drain, the loop of
 * DrainQueueRange); the grow path with room fills count records after the end, and without room it moves the records to a new block
 * of size + max(size, count) records and frees the old one. The copy of an empty range and the empty tail copy of the original are
 * left out: they do nothing. */
void EcoVector::ResizeQueues(uint32_t newCount, const msvc6::DequeRecord<uint16_t> *value)
{
    const uint32_t size = static_cast<uint32_t>(Count48());

    if (size > newCount) {
        const uint32_t newEnd = begin + newCount * kQueueRecordBytes;
        DrainQueueRange(newEnd, end);
        end = newEnd;
        return;
    }
    if (size == newCount)
        return;

    const uint32_t extra = newCount - size;
    const uint32_t roomRecords = static_cast<uint32_t>(static_cast<int32_t>(capacity - end) / 48);
    if (roomRecords >= extra) {
        /* the records go behind the end; there are no records behind the end to move */
        FillQueueRange(end, extra, AddressOf(value));
        end += extra * kQueueRecordBytes;
        return;
    }

    /* no room: a new block of size + max(size, extra) records (size is 0 when there is no block yet) */
    const uint32_t grow = extra < size ? size : extra;
    int32_t newCapacity = static_cast<int32_t>(size + grow);
    if (newCapacity < 0)
        newCapacity = 0;
    const uint32_t block = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
        game_new(static_cast<uint32_t>(newCapacity) * kQueueRecordBytes)));

    const uint32_t oldBegin = begin;
    const uint32_t oldEnd = end;
    const uint32_t cursor = CopyQueueRange(oldBegin, oldEnd, block);
    FillQueueRange(cursor, extra, AddressOf(value));
    DrainQueueRange(oldBegin, oldEnd);
    game_delete(reinterpret_cast<void *>(static_cast<uintptr_t>(oldBegin)));

    capacity = block + static_cast<uint32_t>(newCapacity) * kQueueRecordBytes;
    begin = block;
    end = block + newCount * kQueueRecordBytes;
}

} /* namespace game::ecosector */

/* 0x49DE90 (thiscall, ret 8): the hook of EcoVector::ResizeQueues */
void CC_THISCALL S4R_EcoVector_ResizeQueues(game::ecosector::EcoVector *self, uint32_t newCount,
                                            const msvc6::DequeRecord<uint16_t> *value)
{
    self->ResizeQueues(newCount, value);
    S4R_NO_TAIL_JUMP();
}
