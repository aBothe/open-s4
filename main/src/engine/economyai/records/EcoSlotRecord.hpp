/*
 * EcoSlotRecord.hpp - a 16-byte record of EconomyAI.dll: a key dword, then three dwords that the constructor sets. The class
 * name is a guess; eleven records follow the header of EcoGoalSlots at +0x60. The meaning of the last three dwords is not known.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSLOTRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSLOTRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSlotRecord {
public:
    /* 0x19804010 (thiscall, one argument: the key; ret 4; returns this): stores the key, zeroes the two next dwords, sets the
     * fourth dword to 0x50 */
    EcoSlotRecord *Initialize(int32_t key);
    /* 0x19804000 (thiscall, ret 0; returns this): element constructor of the record array; does nothing */
    EcoSlotRecord *ConstructElement();
    /* 0x19804030 (thiscall, ret 0): element destructor of the record array; does nothing */
    void Destruct();

    int32_t key;          /* +0x0: the value that FindRecordIndex compares */
    int32_t zeroedWordA;  /* +0x4: zeroed by Initialize; meaning unknown */
    int32_t zeroedWordB;  /* +0x8: zeroed by Initialize; meaning unknown */
    int32_t constantWord; /* +0xC: 0x50 after Initialize; meaning unknown */
};

static_assert(offsetof(EcoSlotRecord, key) == 0x0, "EcoSlotRecord::key");
static_assert(offsetof(EcoSlotRecord, zeroedWordA) == 0x4, "EcoSlotRecord::zeroedWordA");
static_assert(offsetof(EcoSlotRecord, zeroedWordB) == 0x8, "EcoSlotRecord::zeroedWordB");
static_assert(offsetof(EcoSlotRecord, constantWord) == 0xC, "EcoSlotRecord::constantWord");
static_assert(sizeof(EcoSlotRecord) == 0x10, "EcoSlotRecord size");

/* hook thunks of EcoSlotRecord (original calling convention, ret N as the listing) */
EcoSlotRecord *CC_THISCALL S4R_EcoSlotRecord_Initialize(EcoSlotRecord *self, int32_t key);
void CC_THISCALL S4R_EcoSlotRecord_Destruct(EcoSlotRecord *self);
EcoSlotRecord *CC_THISCALL S4R_EcoSlotRecord_ConstructElement(EcoSlotRecord *self);

} /* namespace engine::economyai */

#endif
