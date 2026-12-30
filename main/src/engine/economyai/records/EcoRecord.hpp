/*
 * EcoRecord.hpp - a 0x4C-byte record of EconomyAI.dll with a vector of EcoIndexPair at +0x40. The class name and the field
 * names are guesses; they rest on the layout of the copy constructor (0x19810D10), operator= (0x19810E00) and the scalar
 * deleting destructor (0x19810FF0), whose body 0x1980EA00 releases the vector block (outside this range).
 * The vector is an MSVC6 std::vector: its allocator byte is at +0x3C and its three pointers at +0x40 to +0x48.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECORECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECORECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/economyai/support/EcoIndexPair.hpp"

namespace engine {
namespace economyai {

class EcoRecord {
public:
    /* 0x19810D10 (cdecl, two arguments: destination, source; ret 0; no result used by the callers). Copies every field of
     * source into destination and gives destination its own copy of the vector. Does nothing when destination is null. */
    static void CopyConstructInto(EcoRecord *destination, const EcoRecord *source);

    /* 0x198130B0 (thiscall, no arguments; ret 0): the constructor of the planner's slot records: the vector gets the high
     * byte of this as its allocator byte and becomes empty. The other fields are left as they are.
     * bug of the original kept: the original pushes ecx and reads that stack slot back instead of storing a value. */
    void ConstructEmpty();

    /* 0x198108F0 (the insert of the VC6 std::vector<EcoRecord>), as both callers use it: one copy of source at the end.
     * A full vector gets a block of size + max(size, 1) records; the old records release their entry blocks. */
    static void Append(msvc6::Vector<EcoRecord> &records, const EcoRecord *source);


    /* 0x19810FF0 (thiscall, one argument: flags; ret 4; returns this). Releases the vector through the destructor body
     * 0x1980EA00, then deletes the object when bit 0 of flags is set (the scalar deleting destructor shape). */
    EcoRecord *ScalarDeletingDestructor(uint8_t flags);

    int32_t head[4];                  /* +0x00: four dwords (meaning unknown) */
    int32_t middle[7];                /* +0x10: seven dwords (meaning unknown) */
    uint8_t tail[16];                 /* +0x2C: sixteen bytes, copied as 4 dwords or 8 words (meaning unknown) */
    uint8_t vectorAllocator;          /* +0x3C: allocator byte of the vector; copied by the copy constructor only */
    uint8_t paddingBeforeEntries[3];  /* +0x3D: padding */
    EcoIndexPair *entriesBegin;       /* +0x40 */
    EcoIndexPair *entriesEnd;         /* +0x44 */
    EcoIndexPair *entriesCapacityEnd; /* +0x48 */
};

static_assert(offsetof(EcoRecord, head) == 0x00, "EcoRecord::head");
static_assert(offsetof(EcoRecord, middle) == 0x10, "EcoRecord::middle");
static_assert(offsetof(EcoRecord, tail) == 0x2C, "EcoRecord::tail");
static_assert(offsetof(EcoRecord, vectorAllocator) == 0x3C, "EcoRecord::vectorAllocator");
static_assert(offsetof(EcoRecord, entriesBegin) == 0x40, "EcoRecord::entriesBegin");
static_assert(offsetof(EcoRecord, entriesEnd) == 0x44, "EcoRecord::entriesEnd");
static_assert(offsetof(EcoRecord, entriesCapacityEnd) == 0x48, "EcoRecord::entriesCapacityEnd");
static_assert(sizeof(EcoRecord) == 0x4C, "EcoRecord size");

} /* namespace economyai */
} /* namespace engine */

#endif
