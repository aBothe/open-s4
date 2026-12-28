/*
 * EcoCounterRecord.hpp - a three-value record of EconomyAI.dll with vtable 0x1981620C (constructor 0x198077D0, deleting
 * destructor 0x19807800, body 0x19807820). Class and field names are guesses. The base part is the one of vtable 0x198160D0
 * (base constructor 0x19802C90). No C++ virtual functions: the table is the original's, and the hooks replace its entries.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCOUNTERRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCOUNTERRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoCounterRecord {
public:
    /* 0x198077D0 (thiscall, three arguments; ret 0xC; returns this) */
    EcoCounterRecord *Construct(int32_t firstValue, int32_t secondValue, int32_t thirdValue);
    /* 0x19807800 (thiscall, one argument: flags; ret 4; returns this): slot 0, the deleting destructor */
    EcoCounterRecord *DeletingDestructor(uint32_t flags);
    /* 0x19807820 (thiscall, ret 0): destructor body, resets the vtable to 0x198160D0 */
    void DestructBody();

    void *vtableAddress;   /* +0x00: 0x1981620C */
    int32_t baseFirstWord; /* +0x04: base part */
    int32_t baseSecondWord; /* +0x08: base part */
    int32_t firstValue;    /* +0x0C: first argument of the constructor */
    int32_t secondValue;   /* +0x10: second argument */
    int32_t thirdValue;    /* +0x14: third argument */
};

static_assert(offsetof(EcoCounterRecord, vtableAddress) == 0x00, "EcoCounterRecord::vtableAddress");
static_assert(offsetof(EcoCounterRecord, firstValue) == 0x0C, "EcoCounterRecord::firstValue");
static_assert(offsetof(EcoCounterRecord, secondValue) == 0x10, "EcoCounterRecord::secondValue");
static_assert(offsetof(EcoCounterRecord, thirdValue) == 0x14, "EcoCounterRecord::thirdValue");

/* hook thunks (defined in EcoCounterRecord.cpp) */
EcoCounterRecord *CC_THISCALL S4R_EcoCounterRecord_Construct(EcoCounterRecord *self, int32_t firstValue, int32_t secondValue,
                                                             int32_t thirdValue);
EcoCounterRecord *CC_THISCALL S4R_EcoCounterRecord_DeletingDestructor(EcoCounterRecord *self, uint32_t flags);
void CC_THISCALL S4R_EcoCounterRecord_DestructBody(EcoCounterRecord *self);

} /* namespace engine::economyai */

#endif
