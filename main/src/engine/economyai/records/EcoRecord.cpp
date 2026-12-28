/*
 * EcoRecord.cpp - EcoRecord of EconomyAI.dll: copy constructor (0x19810D10), operator= (0x19810E00) and the scalar deleting
 * destructor (0x19810FF0). Calls out of this range: operator new / delete (EconomyMemory.hpp) and the destructor body
 * 0x1980EA00. The STL vector copy helpers (0x198111B0, 0x198111F0) are inlined here: same steps, same null checks.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoRecord.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

namespace {

/* 0x1980EA00 (thiscall, no arguments; ret 0): the record's destructor body. Deletes the vector block and clears the pointers. */
using EcoRecordDestructorBodyFn = void(CC_THISCALL *)(void *self);

/* Element count of a vector range as the original computes it: 0 for a null begin, else (end - begin) >> 3 (signed). */
int32_t EntryCount(const EcoIndexPair *begin, const EcoIndexPair *end)
{
    if (begin == nullptr) {
        return 0;
    }
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin)) >> 3;
}

/* The element n places after entry (8 bytes each), computed on the address so that a null entry stays arithmetic. */
EcoIndexPair *AdvanceEntries(EcoIndexPair *entry, int32_t count)
{
    return reinterpret_cast<EcoIndexPair *>(reinterpret_cast<uintptr_t>(entry) + static_cast<uintptr_t>(count) * 8u);
}

/* One element copy with the destination written only when it exists (the STL _Construct step). */
void ConstructEntryIfDestination(EcoIndexPair *destination, const EcoIndexPair *source)
{
    if (destination != nullptr) {
        destination->first = source->first;
        destination->second = source->second;
    }
}

/* One element copy with no null check (the destination is known to be a block of the vector). */
void CopyEntry(EcoIndexPair *destination, const EcoIndexPair *source)
{
    destination->first = source->first;
    destination->second = source->second;
}

/* Copies the elements of [first, last) to destination, writing only when the destination exists, and returns the end of the
 * copy (the uninitialized copy step of the original). */
EcoIndexPair *CopyRangeToIfDestination(const EcoIndexPair *first, const EcoIndexPair *last, EcoIndexPair *destination)
{
    EcoIndexPair *out = destination;
    for (const EcoIndexPair *in = first; in != last; in = AdvanceEntries(const_cast<EcoIndexPair *>(in), 1), out = AdvanceEntries(out, 1)) {
        ConstructEntryIfDestination(out, in);
    }
    return out;
}

} /* namespace */

/* 0x19810D10 (cdecl, two arguments: destination, source; ret 0). Every field of the source is copied; the vector is copied
 * into a new block of the source's element count (zero when the source has none, or a negative count). */
void EcoRecord::CopyConstructInto(EcoRecord *destination, const EcoRecord *source)
{
    if (destination == nullptr) {
        return;
    }
    for (int32_t index = 0; index < 4; ++index) {
        destination->head[index] = source->head[index];
    }
    for (int32_t index = 0; index < 7; ++index) {
        destination->middle[index] = source->middle[index];
    }
    __builtin_memcpy(destination->tail, source->tail, sizeof(destination->tail));
    destination->vectorAllocator = source->vectorAllocator;

    int32_t count = EntryCount(source->entriesBegin, source->entriesEnd);
    if (count < 0) {
        count = 0;
    }
    EcoIndexPair *block = static_cast<EcoIndexPair *>(EconomyNew(static_cast<uint32_t>(count) * 8u));
    destination->entriesBegin = block;

    EcoIndexPair *out = block;
    for (const EcoIndexPair *in = source->entriesBegin; in != source->entriesEnd; in = AdvanceEntries(const_cast<EcoIndexPair *>(in), 1)) {
        ConstructEntryIfDestination(out, in);
        out = AdvanceEntries(out, 1);
    }
    destination->entriesEnd = out;
    destination->entriesCapacityEnd = out;
}

/* 0x19810E00 (thiscall, one argument: source; ret 4; returns this). */
EcoRecord *EcoRecord::AssignFrom(const EcoRecord *source)
{
    for (int32_t index = 0; index < 4; ++index) {
        head[index] = source->head[index];
    }
    for (int32_t index = 0; index < 7; ++index) {
        middle[index] = source->middle[index];
    }
    __builtin_memcpy(tail, source->tail, sizeof(tail));
    /* the allocator byte (+0x3C) is not copied: MSVC6 vector assignment does not copy the allocator either. */

    if (this == source) {
        return this;
    }

    const EcoIndexPair *sourceBegin = source->entriesBegin;
    const EcoIndexPair *sourceEnd = source->entriesEnd;
    const int32_t sourceCount = EntryCount(sourceBegin, sourceEnd);
    const int32_t destinationSize = EntryCount(entriesBegin, entriesEnd);
    const uint32_t sourceCountUnsigned = static_cast<uint32_t>(sourceCount);

    if (sourceCountUnsigned <= static_cast<uint32_t>(destinationSize)) {
        /* fits the current size: overwrite the first elements, end = begin + source count */
        EcoIndexPair *out = entriesBegin;
        for (const EcoIndexPair *in = sourceBegin; in != sourceEnd; in = AdvanceEntries(const_cast<EcoIndexPair *>(in), 1)) {
            CopyEntry(out, in);
            out = AdvanceEntries(out, 1);
        }
        entriesEnd = AdvanceEntries(entriesBegin, sourceBegin == nullptr ? 0 : sourceCount);
        return this;
    }

    const int32_t destinationCapacity = EntryCount(entriesBegin, entriesCapacityEnd);
    if (sourceCountUnsigned <= static_cast<uint32_t>(destinationCapacity)) {
        /* fits the capacity: overwrite the current size, construct the rest after the old end */
        EcoIndexPair *out = entriesBegin;
        EcoIndexPair *splitPoint = AdvanceEntries(const_cast<EcoIndexPair *>(sourceBegin), destinationSize);
        for (const EcoIndexPair *in = sourceBegin; in != splitPoint; in = AdvanceEntries(const_cast<EcoIndexPair *>(in), 1)) {
            CopyEntry(out, in);
            out = AdvanceEntries(out, 1);
        }
        EcoIndexPair *construct = entriesEnd;
        for (const EcoIndexPair *in = splitPoint; in != sourceEnd; in = AdvanceEntries(const_cast<EcoIndexPair *>(in), 1)) {
            ConstructEntryIfDestination(construct, in);
            construct = AdvanceEntries(construct, 1);
        }
        entriesEnd = AdvanceEntries(entriesBegin, sourceBegin == nullptr ? 0 : sourceCount);
        return this;
    }

    /* does not fit the capacity: release the block, allocate one for the source count (never negative), copy into it */
    EconomyDelete(entriesBegin);
    int32_t newCount = (sourceBegin == nullptr) ? 0 : sourceCount;
    if (newCount < 0) {
        newCount = 0;
    }
    EcoIndexPair *block = static_cast<EcoIndexPair *>(EconomyNew(static_cast<uint32_t>(newCount) * 8u));
    entriesBegin = block;
    EcoIndexPair *end = CopyRangeToIfDestination(sourceBegin, sourceEnd, block);
    entriesEnd = end;
    entriesCapacityEnd = end;
    return this;
}

/* 0x19810FF0 (thiscall, one argument: flags; ret 4; returns this). */
EcoRecord *EcoRecord::ScalarDeletingDestructor(uint8_t flags)
{
    reinterpret_cast<EcoRecordDestructorBodyFn>(0x1980EA00u)(this);
    if ((flags & 1) != 0) {
        EconomyDelete(this);
    }
    return this;
}

/* Hook entry points: the original calling conventions, the members above do the work. */
void CC_CDECL S4R_EcoRecord_CopyConstruct(EcoRecord *destination, const EcoRecord *source)
{
    EcoRecord::CopyConstructInto(destination, source);
    S4R_NO_TAIL_JUMP();
}

EcoRecord *CC_THISCALL S4R_EcoRecord_AssignFrom(EcoRecord *self, const EcoRecord *source)
{
    EcoRecord *result = self->AssignFrom(source);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoRecord *CC_THISCALL S4R_EcoRecord_ScalarDeletingDestructor(EcoRecord *self, uint8_t flags)
{
    EcoRecord *result = self->ScalarDeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
