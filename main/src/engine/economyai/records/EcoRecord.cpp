/*
 * EcoRecord.cpp - EcoRecord of EconomyAI.dll: copy constructor (0x19810D10) and the scalar deleting
 * destructor (0x19810FF0). Calls out of this range: operator new / delete and the destructor body
 * 0x1980EA00 (EcoSectorBuffer::ReleaseBlock). The STL vector copy helpers
 * (0x198111B0, 0x198111F0) are inlined here: same steps, same null checks.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorBuffer.hpp"
#include "engine/economyai/records/EcoRecord.hpp"

namespace engine {
namespace economyai {

namespace {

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
    EcoIndexPair *block = static_cast<EcoIndexPair *>(operator new(static_cast<uint32_t>(count) * 8u));
    destination->entriesBegin = block;

    EcoIndexPair *out = block;
    for (const EcoIndexPair *in = source->entriesBegin; in != source->entriesEnd; in = AdvanceEntries(const_cast<EcoIndexPair *>(in), 1)) {
        ConstructEntryIfDestination(out, in);
        out = AdvanceEntries(out, 1);
    }
    destination->entriesEnd = out;
    destination->entriesCapacityEnd = out;
}

/* 0x198130B0 (thiscall, ret 0): push ecx; mov eax,ecx; mov cl,[esp+3]; mov [eax+0x3C],cl; zero +0x40..+0x48 */
void EcoRecord::ConstructEmpty()
{
    vectorAllocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    entriesBegin = nullptr;
    entriesEnd = nullptr;
    entriesCapacityEnd = nullptr;
}

/* 0x198108F0 with one element at the end. Not msvc6::Vector::InsertN: that one does not destroy the old elements. */
void EcoRecord::Append(msvc6::Vector<EcoRecord> &records, const EcoRecord *source)
{
    if (records.end - records.last >= 1) {
        CopyConstructInto(records.last, source);
        ++records.last;
        return;
    }
    const uint32_t size = records.Size();
    const uint32_t capacity = size + (size > 1 ? size : 1);
    EcoRecord *const block = static_cast<EcoRecord *>(operator new(capacity * sizeof(EcoRecord)));
    EcoRecord *out = block;
    for (const EcoRecord *record = records.first; record != records.last; ++record)
        CopyConstructInto(out++, record);
    CopyConstructInto(out, source);
    for (EcoRecord *record = records.first; record != records.last; ++record)
        reinterpret_cast<EcoSectorBuffer *>(record)->ReleaseBlock();
    operator delete(records.first);
    records.first = block;
    records.last = block + size + 1;
    records.end = block + capacity;
}

/* 0x19810FF0 (thiscall, one argument: flags; ret 4; returns this). */
EcoRecord *EcoRecord::ScalarDeletingDestructor(uint8_t flags)
{
    /* the destructor body is EcoSectorBuffer::ReleaseBlock (0x1980EA00): the vector block at +0x40 and the two words after it */
    reinterpret_cast<EcoSectorBuffer *>(this)->ReleaseBlock();
    if ((flags & 1) != 0) {
        operator delete(this);
    }
    return this;
}

} /* namespace economyai */
} /* namespace engine */
