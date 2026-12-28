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
#include "engine/economyai/support/EcoIndexPair.hpp"

namespace engine {
namespace economyai {

class EcoRecord {
public:
    /* 0x19810D10 (cdecl, two arguments: destination, source; ret 0; no result used by the callers). Copies every field of
     * source into destination and gives destination its own copy of the vector. Does nothing when destination is null. */
    static void CopyConstructInto(EcoRecord *destination, const EcoRecord *source);

    /* 0x19810E00 (thiscall, one argument: source; ret 4; returns this). Vector assignment with the original's three
     * branches (fits the size, fits the capacity, reallocates). Assigning an object to itself keeps its vector. */
    EcoRecord *AssignFrom(const EcoRecord *source);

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

/* Hook entry points (the original calling conventions). */
void CC_CDECL S4R_EcoRecord_CopyConstruct(EcoRecord *destination, const EcoRecord *source);
EcoRecord *CC_THISCALL S4R_EcoRecord_AssignFrom(EcoRecord *self, const EcoRecord *source);
EcoRecord *CC_THISCALL S4R_EcoRecord_ScalarDeletingDestructor(EcoRecord *self, uint8_t flags);

} /* namespace economyai */
} /* namespace engine */

#endif
