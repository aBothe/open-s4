/*
 * EcoGoalSlots.hpp - an object of EconomyAI.dll with the vtable 0x19816110 (base table 0x198160D0). Its constructor (0x19802F30)
 * is not rebuilt here. The class name is a guess: it keeps five and ten dword slots and eleven EcoSlotRecord entries.
 * Not mapped: the words before +0x58 (other than the vtable), and +0x14, +0x20, +0x28 which the unported functions use.
 * gateValue (+0x58) is named after the one test that reads it (RefreshAndCheckGate); its meaning is not known.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOGOALSLOTS_HPP
#define S4R_ENGINE_ECONOMYAI_ECOGOALSLOTS_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoSlotRecord.hpp"

namespace engine::economyai {

class EcoGoalSlots {
public:
    /* 0x19803220 (thiscall, one argument: flags, bit 0 frees the block; ret 4; returns this): deleting destructor */
    void *DeletingDestructor(uint32_t flags);
    /* 0x19803240 (thiscall, ret 0): destructor body. Sets the base vtable. The record array is destroyed by the original with
     * a loop of calls to EcoSlotRecord::Destruct (0x19804030), which does nothing, so nothing else is done here. */
    void DestructorBody();
    /* 0x19803530 (thiscall, ret 0; returns true): vtable slot 4; the name is a guess (constant result) */
    bool IsEnabled();
    /* 0x19803540 (thiscall, ret 0; returns bool): vtable slot 5. Calls the update 0x19803670 with 0 (not rebuilt yet), then
     * returns gateValue != 0. */
    bool RefreshAndCheckGate();
    /* 0x19803560 (thiscall, one argument, ret 4): stores value in the first zero entry of fiveSlots. Returns that index, or 5
     * when all five are set; the caller reads eax, so the index is returned. */
    int32_t StoreInFirstFreeFiveSlot(int32_t value);
    /* 0x19803590 (thiscall, two arguments: value, clearSlot as a byte; ret 8; returns bool): when value is in fiveSlots it is
     * removed (set to 0) if clearSlot is not 0. True when found. */
    bool RemoveFromFiveSlots(int32_t value, uint8_t clearSlot);
    /* 0x198035D0 (thiscall, one argument, ret 4; returns bool): stores value in the first zero entry of tenSlots; false when full */
    bool StoreInFirstFreeTenSlot(int32_t value);
    /* 0x19803600 (thiscall, one argument, ret 4; returns bool): true when value is in tenSlots */
    bool ContainsInTenSlots(int32_t value);
    /* 0x19803630 (thiscall, one argument, ret 4; returns bool): removes value from tenSlots (sets the entry to 0); true when found */
    bool RemoveFromTenSlots(int32_t value);
    /* 0x19803C80 (thiscall, ret 0; returns false): no reads; the name is a guess (constant result) */
    bool ReturnsFalse();
    /* 0x19803C90 (thiscall, one argument, ret 4; returns the index 0..10 of the first record whose key equals the argument, else 11) */
    int32_t FindRecordIndex(int32_t key);

    void *vtable;                                    /* +0x00: 0x19816110 */
    uint8_t unmappedBeforeGate[0x58 - sizeof(void *)];
    int32_t gateValue;                               /* +0x58 */
    int32_t unmappedWordAt5C;                        /* +0x5C: zeroed by the constructor, meaning unknown */
    EcoSlotRecord records[11];                       /* +0x60, sixteen bytes each */
    int32_t fiveSlots[5];                            /* +0x110 */
    int32_t tenSlots[10];                            /* +0x124 */
};

static_assert(offsetof(EcoGoalSlots, vtable) == 0x00, "EcoGoalSlots::vtable");
static_assert(offsetof(EcoGoalSlots, gateValue) == 0x58, "EcoGoalSlots::gateValue");
static_assert(offsetof(EcoGoalSlots, records) == 0x60, "EcoGoalSlots::records");
static_assert(offsetof(EcoGoalSlots, fiveSlots) == 0x110, "EcoGoalSlots::fiveSlots");
static_assert(offsetof(EcoGoalSlots, tenSlots) == 0x124, "EcoGoalSlots::tenSlots");

/* hook thunks of EcoGoalSlots (original calling convention, ret N as the listing) */
void *CC_THISCALL S4R_EcoGoalSlots_DeletingDestructor(EcoGoalSlots *self, uint32_t flags);
void CC_THISCALL S4R_EcoGoalSlots_DestructorBody(EcoGoalSlots *self);
bool CC_THISCALL S4R_EcoGoalSlots_IsEnabled(EcoGoalSlots *self);
bool CC_THISCALL S4R_EcoGoalSlots_RefreshAndCheckGate(EcoGoalSlots *self);
int32_t CC_THISCALL S4R_EcoGoalSlots_StoreInFirstFreeFiveSlot(EcoGoalSlots *self, int32_t value);
bool CC_THISCALL S4R_EcoGoalSlots_RemoveFromFiveSlots(EcoGoalSlots *self, int32_t value, uint8_t clearSlot);
bool CC_THISCALL S4R_EcoGoalSlots_StoreInFirstFreeTenSlot(EcoGoalSlots *self, int32_t value);
bool CC_THISCALL S4R_EcoGoalSlots_ContainsInTenSlots(EcoGoalSlots *self, int32_t value);
bool CC_THISCALL S4R_EcoGoalSlots_RemoveFromTenSlots(EcoGoalSlots *self, int32_t value);
bool CC_THISCALL S4R_EcoGoalSlots_ReturnsFalse(EcoGoalSlots *self);
int32_t CC_THISCALL S4R_EcoGoalSlots_FindRecordIndex(EcoGoalSlots *self, int32_t key);

} /* namespace engine::economyai */

#endif
