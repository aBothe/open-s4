/*
 * EcoStockRecord.hpp - the record of kind 11 of EconomyAI.dll (vtable 0x19816238 of the original). Class and field names are
 * guesses. Slot 3 is in EcoStockRecord_Plan.cpp.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSTOCKRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSTOCKRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoSectorPlanner;

class EcoStockRecord final : public EcoSectorRecord {
public:
    /* 0x198082C0 (thiscall, eight arguments; ret 0x20; returns this). The second argument is kept in storedValue. */
    EcoStockRecord(EcoSectorPlanner *subobjectArgument, int32_t valueArgument, int32_t thirdArgument, int32_t fourthArgument,
                   int32_t fifthArgument, int32_t sixthArgument, int32_t seventhArgument, void *auxiliaryArgument);
    /* 0x19808390 (destructor body; slot 0 is 0x19808370): frees the auxiliary block; the pending object is not deleted */
    ~EcoStockRecord() override;

    /* 0x198083F0 (slot 2) */
    bool Review() override;
    /* 0x19808450 (slot 3, al is 1 only when a node was inserted) */
    bool Execute() override;
    /* 0x19808640 (slot 4): a lookup result of 0 retires the record */
    bool IsReadyToStart() override;
    /* 0x19808670 (slot 5): the owner accepts the record's id and no pending object exists */
    bool TryStart() override;

    int32_t fourthArgument;     /* +0x2C: fourth constructor argument */
    int32_t fifthArgument;      /* +0x30: fifth constructor argument */
    int32_t sixthArgument;      /* +0x34: sixth constructor argument */
    int32_t seventhArgument;    /* +0x38: seventh constructor argument */
    int32_t thirdArgument;      /* +0x3C: third constructor argument */
    int32_t unknownCounter;     /* +0x40: zeroed by the constructor */
    void *pendingObject;        /* +0x44: nonzero makes the checks fail */
    EcoSectorPlanner *subobject; /* +0x48: first constructor argument */
    int32_t zeroedSlots[6];     /* +0x4C..+0x63: zeroed by the constructor; filled by 0x19813B00 */
    void *auxiliaryBlock;       /* +0x64: eighth constructor argument, freed by the destructor */
    uint8_t flagByte;           /* +0x68: 0 after construction */
};

static_assert(offsetof(EcoStockRecord, fourthArgument) == 0x2C, "EcoStockRecord::fourthArgument");
static_assert(offsetof(EcoStockRecord, thirdArgument) == 0x3C, "EcoStockRecord::thirdArgument");
static_assert(offsetof(EcoStockRecord, pendingObject) == 0x44, "EcoStockRecord::pendingObject");
static_assert(offsetof(EcoStockRecord, subobject) == 0x48, "EcoStockRecord::subobject");
static_assert(offsetof(EcoStockRecord, zeroedSlots) == 0x4C, "EcoStockRecord::zeroedSlots");
static_assert(offsetof(EcoStockRecord, auxiliaryBlock) == 0x64, "EcoStockRecord::auxiliaryBlock");
static_assert(offsetof(EcoStockRecord, flagByte) == 0x68, "EcoStockRecord::flagByte");
static_assert(sizeof(EcoStockRecord) == 0x6C, "EcoStockRecord size");

} /* namespace engine::economyai */

#endif
