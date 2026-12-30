/*
 * EcoStockRecord.hpp - a record of EconomyAI.dll with vtable 0x19816238 (constructor 0x198082C0, deleting destructor
 * 0x19808370, body 0x19808390, slots 2, 3, 4, 5 ported). Class and field names are guesses.
 * The base part is the one of vtable 0x198160D0 (base constructor 0x19802C90). No C++ virtual
 * functions: the table is the original's, and the hooks replace its entries.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSTOCKRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSTOCKRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoStockRecord {
public:
    /* 0x198082C0 (thiscall, eight arguments; ret 0x20; returns this): the original's exception frame is not reproduced */
    EcoStockRecord *Construct(void *subobjectArgument, int32_t valueArgument, int32_t thirdArgument, int32_t fourthArgument,
                              int32_t fifthArgument, int32_t sixthArgument, int32_t seventhArgument, void *auxiliaryArgument);
    /* 0x19808370 (thiscall, one argument: flags; ret 4; returns this): slot 0, the deleting destructor */
    EcoStockRecord *DeletingDestructor(uint32_t flags);
    /* 0x19808390 (thiscall, ret 0): destructor body (frees the auxiliary block, resets the vtable to 0x198160D0) */
    void DestructBody();
    /* 0x198083F0 (thiscall, ret 0; returns al): slot 2 */
    bool VerifyOwnerStock();
    /* 0x19808450 (thiscall, ret 0; returns al): slot 3. See EcoStockRecord_Plan.cpp. */
    bool PlanStock();
    /* 0x19808640 (thiscall, ret 0; returns al): slot 4 */
    bool AdvanceStock();
    /* 0x19808670 (thiscall, ret 0; returns al): slot 5 */
    bool IsOwnerAcceptingIdentifier();

    void *vtableAddress;        /* +0x00: 0x19816238 */
    int32_t baseFirstWord;      /* +0x04: base part */
    int32_t baseSecondWord;     /* +0x08: base part */
    int32_t identifier;         /* +0x0C: set by the owner */
    int32_t limit;              /* +0x10: 0xB after construction */
    int32_t state;              /* +0x14: 2 after construction, 3 once advanced */
    uint8_t unknownBeforeValue[8]; /* +0x18..+0x1F */
    int32_t value;              /* +0x20: first argument of the constructor */
    int32_t failureFlag;        /* +0x24: set to 1 when a check fails */
    void *ownerObject;          /* +0x28: object whose first word is used by 0x1980A7C0 */
    int32_t fourthArgument;     /* +0x2C: fourth constructor argument */
    int32_t fifthArgument;      /* +0x30: fifth constructor argument */
    int32_t sixthArgument;      /* +0x34: sixth constructor argument */
    int32_t seventhArgument;    /* +0x38: seventh constructor argument */
    int32_t thirdArgument;      /* +0x3C: third constructor argument */
    int32_t unknownCounter;     /* +0x40: zeroed by the constructor */
    void *pendingObject;        /* +0x44: nonzero makes the checks fail */
    void *subobject;            /* +0x48: first constructor argument; initialised by 0x19813B00 */
    int32_t zeroedSlots[6];     /* +0x4C..+0x63: zeroed by the constructor; passed to 0x19813B00 */
    void *auxiliaryBlock;       /* +0x64: eighth constructor argument, freed by the destructor body */
    uint8_t flagByte;           /* +0x68: 0 after construction */
};

static_assert(offsetof(EcoStockRecord, vtableAddress) == 0x00, "EcoStockRecord::vtableAddress");
static_assert(offsetof(EcoStockRecord, identifier) == 0x0C, "EcoStockRecord::identifier");
static_assert(offsetof(EcoStockRecord, state) == 0x14, "EcoStockRecord::state");
static_assert(offsetof(EcoStockRecord, value) == 0x20, "EcoStockRecord::value");
static_assert(offsetof(EcoStockRecord, failureFlag) == 0x24, "EcoStockRecord::failureFlag");
static_assert(offsetof(EcoStockRecord, ownerObject) == 0x28, "EcoStockRecord::ownerObject");
static_assert(offsetof(EcoStockRecord, pendingObject) == 0x44, "EcoStockRecord::pendingObject");
static_assert(offsetof(EcoStockRecord, thirdArgument) == 0x3C, "EcoStockRecord::thirdArgument");
static_assert(offsetof(EcoStockRecord, subobject) == 0x48, "EcoStockRecord::subobject");
static_assert(offsetof(EcoStockRecord, zeroedSlots) == 0x4C, "EcoStockRecord::zeroedSlots");
static_assert(offsetof(EcoStockRecord, auxiliaryBlock) == 0x64, "EcoStockRecord::auxiliaryBlock");
static_assert(offsetof(EcoStockRecord, flagByte) == 0x68, "EcoStockRecord::flagByte");

/* hook thunks (defined in EcoStockRecord.cpp) */
EcoStockRecord *CC_THISCALL S4R_EcoStockRecord_Construct(EcoStockRecord *self, void *subobjectArgument, int32_t valueArgument,
                                                         int32_t thirdArgument, int32_t fourthArgument, int32_t fifthArgument,
                                                         int32_t sixthArgument, int32_t seventhArgument,
                                                         void *auxiliaryArgument);
EcoStockRecord *CC_THISCALL S4R_EcoStockRecord_DeletingDestructor(EcoStockRecord *self, uint32_t flags);
void CC_THISCALL S4R_EcoStockRecord_DestructBody(EcoStockRecord *self);
bool CC_THISCALL S4R_EcoStockRecord_VerifyOwnerStock(EcoStockRecord *self);
bool CC_THISCALL S4R_EcoStockRecord_PlanStock(EcoStockRecord *self);
bool CC_THISCALL S4R_EcoStockRecord_AdvanceStock(EcoStockRecord *self);
bool CC_THISCALL S4R_EcoStockRecord_IsOwnerAcceptingIdentifier(EcoStockRecord *self);

} /* namespace engine::economyai */

#endif
