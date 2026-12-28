/*
 * EcoRateRecord.hpp - a three-value record of EconomyAI.dll with vtable 0x19816214 (constructor 0x19807860, deleting
 * destructor 0x19807890, body 0x198078B0, slot 2 0x198078C0). Class and field names are guesses. The base part is the one
 * of vtable 0x198160D0 (base constructor 0x19802C90). No C++ virtual functions: the table is the original's, and the hooks
 * replace its entries.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECORATERECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECORATERECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoRateRecord {
public:
    /* 0x19807860 (thiscall, three arguments; ret 0xC; returns this) */
    EcoRateRecord *Construct(int32_t firstValue, int32_t secondValue, int32_t thirdValue);
    /* 0x19807890 (thiscall, one argument: flags; ret 4; returns this): slot 0, the deleting destructor */
    EcoRateRecord *DeletingDestructor(uint32_t flags);
    /* 0x198078B0 (thiscall, ret 0): destructor body, resets the vtable to 0x198160D0 */
    void DestructBody();
    /* 0x198078C0 (thiscall, ret 0; returns st0): slot 2, the third value as an x87 extended number (fild) */
    long double ThirdValueAsExtended() const;

    void *vtableAddress;    /* +0x00: 0x19816214 */
    int32_t baseFirstWord;  /* +0x04: base part */
    int32_t baseSecondWord; /* +0x08: base part */
    int32_t firstValue;     /* +0x0C: first argument of the constructor */
    int32_t secondValue;    /* +0x10: second argument */
    int32_t thirdValue;     /* +0x14: third argument, read by slot 2 */
};

static_assert(offsetof(EcoRateRecord, vtableAddress) == 0x00, "EcoRateRecord::vtableAddress");
static_assert(offsetof(EcoRateRecord, firstValue) == 0x0C, "EcoRateRecord::firstValue");
static_assert(offsetof(EcoRateRecord, secondValue) == 0x10, "EcoRateRecord::secondValue");
static_assert(offsetof(EcoRateRecord, thirdValue) == 0x14, "EcoRateRecord::thirdValue");

/* hook thunks (defined in EcoRateRecord.cpp) */
EcoRateRecord *CC_THISCALL S4R_EcoRateRecord_Construct(EcoRateRecord *self, int32_t firstValue, int32_t secondValue,
                                                       int32_t thirdValue);
EcoRateRecord *CC_THISCALL S4R_EcoRateRecord_DeletingDestructor(EcoRateRecord *self, uint32_t flags);
void CC_THISCALL S4R_EcoRateRecord_DestructBody(EcoRateRecord *self);
long double CC_THISCALL S4R_EcoRateRecord_ThirdValueAsExtended(EcoRateRecord *self);

} /* namespace engine::economyai */

#endif
