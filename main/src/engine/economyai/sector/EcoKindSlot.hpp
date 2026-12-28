/*
 * EcoKindSlot.hpp - one of the seven 0x204-byte slots of EcoSectorStorage::CollectKindSlotCells (0x1980CF90), which the listing
 * keeps in its frame at 0x54 + k * 0x204. The class name is a guess; the offsets after +0x1F4 are not mapped. The constructor
 * (0x198078D0) and the destructor body (0x19807AA0) are passed as pointers to the runtime helpers 0x19814934 and 0x19814840
 * (see EcoSectorStorage_CollectKindSlotCells.cpp).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDSLOT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDSLOT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoKindSlot {
public:
    /* 0x198078D0 (thiscall, no arguments; ret 0; returns this in eax): constructor. The listing stores byte 3 of the pushed ECX
     * (the high byte of this) at +0x1E0, then zeroes the three words of the vector at +0x1E4. */
    EcoKindSlot *Construct();

    /* 0x19807AA0 (thiscall, no arguments; ret 0): destructor body. Frees the vector block at +0x1E4 (called even when it is null),
     * then zeroes the three words of the vector. */
    void Destruct();

    uint8_t unmappedBeforeFlagByte[0x1E0];
    uint8_t highAddressByte;      /* +0x1E0: the high byte of the slot's address, stored by Construct */
    void *vectorBegin;            /* +0x1E4: begin of the 16-byte entries */
    void *vectorEnd;              /* +0x1E8 */
    void *vectorCapacityEnd;      /* +0x1EC */
    uint8_t unmappedAfterCapacity[0x204 - 0x1F0];
};

static_assert(offsetof(EcoKindSlot, highAddressByte) == 0x1E0, "EcoKindSlot::highAddressByte");
static_assert(offsetof(EcoKindSlot, vectorBegin) == 0x1E4, "EcoKindSlot::vectorBegin");
static_assert(offsetof(EcoKindSlot, vectorEnd) == 0x1E8, "EcoKindSlot::vectorEnd");
static_assert(offsetof(EcoKindSlot, vectorCapacityEnd) == 0x1EC, "EcoKindSlot::vectorCapacityEnd");
static_assert(sizeof(EcoKindSlot) == 0x204, "EcoKindSlot size");

/* hook thunks of EcoKindSlot (original calling convention; ret 0; Construct returns this in eax) */
EcoKindSlot *CC_THISCALL S4R_EcoKindSlot_Construct(EcoKindSlot *self);
void CC_THISCALL S4R_EcoKindSlot_Destruct(EcoKindSlot *self);

} /* namespace engine::economyai */

#endif
