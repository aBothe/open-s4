/*
 * EcoKindSlot.hpp - one of the seven 0x204-byte slots of EcoSectorStorage::CollectKindSlotCells (0x1980CF90), which the listing
 * keeps in its frame at 0x54 + k * 0x204. The class name is a guess; +0x1F4 .. +0x200 are used by that function only.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDSLOT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDSLOT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/economyai/sector/EcoCellEntry.hpp"

namespace engine::economyai {

class EcoKindSlot {
public:
    /* 0x198078D0: the listing stores byte 3 of the pushed ECX (the high byte of this) as the vector's allocator byte, then
     * zeroes the three words of the vector */
    EcoKindSlot();

    /* 0x19807AA0: frees the vector block (called even when it is null), then zeroes the three words of the vector */
    ~EcoKindSlot();

    uint8_t unmappedBeforeVector[0x1E0];
    msvc6::Vector<EcoCellEntry> entries; /* +0x1E0 */
    uint8_t unmappedAfterVector[0x1F4 - 0x1F0];
    uint32_t key;                 /* +0x1F4: compared by EcoKindSlotTable::FindSlotIndex */
    uint32_t pairIndex;           /* +0x1F8: the index of the paired slot (7 when none) */
    uint32_t weightX;             /* +0x1FC: an accumulated weight */
    uint32_t weightY;             /* +0x200: a second one (only zeroed here) */
};

static_assert(offsetof(EcoKindSlot, entries) == 0x1E0, "EcoKindSlot::entries");
static_assert(offsetof(EcoKindSlot, key) == 0x1F4, "EcoKindSlot::key");
static_assert(offsetof(EcoKindSlot, weightY) == 0x200, "EcoKindSlot::weightY");
static_assert(sizeof(EcoKindSlot) == 0x204, "EcoKindSlot size");

} /* namespace engine::economyai */

#endif
