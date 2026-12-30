/*
 * EcoDemandRecord.hpp - the record of kind 10 of EconomyAI.dll (vtable 0x19816220 of the original). The class name and the
 * field names are guesses from what the code does with them. Slot 3 is in EcoDemandRecord_Plan.cpp.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECODEMANDRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECODEMANDRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoKeyedListNode;
class EcoSectorPlanner;

class EcoDemandRecord final : public EcoSectorRecord {
public:
    /* 0x19807E60 (thiscall, six arguments; ret 0x18; returns this). The first argument is kept in storedValue. */
    EcoDemandRecord(int32_t firstValue, int32_t secondValue, int32_t thirdValue, int32_t fourthValue, int32_t fifthValue,
                    int32_t sixthValue);
    /* 0x19807EF0 (destructor body; slot 0 is 0x19807ED0): deletes the pending object, resets the planner (0x19811590) and
     * frees it */
    ~EcoDemandRecord() override;

    /* 0x19807F60 (slot 2) */
    bool Review() override;
    /* 0x19807FC0 (slot 3, al always 0) */
    bool Execute() override;
    /* 0x19808230 (slot 4): mode 1 and mode 2 advance the owner and retire the record; other modes give true */
    bool IsReadyToStart() override;
    /* 0x198082A0 (slot 5): the owner accepts the record's id */
    bool TryStart() override;

    int32_t thirdValue;        /* +0x2C: third argument */
    int32_t fourthValue;       /* +0x30: fourth argument */
    int32_t fifthValue;        /* +0x34: fifth argument */
    int32_t sixthValue;        /* +0x38: sixth argument */
    int32_t secondValue;       /* +0x3C: second argument */
    int32_t mode;              /* +0x40: 0 after construction; 1 or 2 selects the branch of slot 4 */
    EcoKeyedListNode *pendingObject; /* +0x44: nonzero makes the checks fail */
    uint8_t flagByte;          /* +0x48: 0 after construction; 1 once the planner exists */
    uint8_t unknownAfterFlagByte[3]; /* +0x49..+0x4B: padding of the record */
    int32_t requiredCodes[6];  /* +0x4C: the codes of what has to be there first (EcoSectorPlanner::FillRequiredCodes fills only
                                * the first) */
    EcoSectorPlanner *auxiliaryBlock; /* +0x64: freed by the destructor */
    uint8_t auxiliaryFlag;     /* +0x68 */
    uint8_t unknownAfterAuxiliaryFlag[3]; /* +0x69..+0x6B */
    int32_t fifthValueCopy;    /* +0x6C: fifth argument, stored a second time */
};

static_assert(offsetof(EcoDemandRecord, thirdValue) == 0x2C, "EcoDemandRecord::thirdValue");
static_assert(offsetof(EcoDemandRecord, fourthValue) == 0x30, "EcoDemandRecord::fourthValue");
static_assert(offsetof(EcoDemandRecord, fifthValue) == 0x34, "EcoDemandRecord::fifthValue");
static_assert(offsetof(EcoDemandRecord, sixthValue) == 0x38, "EcoDemandRecord::sixthValue");
static_assert(offsetof(EcoDemandRecord, secondValue) == 0x3C, "EcoDemandRecord::secondValue");
static_assert(offsetof(EcoDemandRecord, mode) == 0x40, "EcoDemandRecord::mode");
static_assert(offsetof(EcoDemandRecord, pendingObject) == 0x44, "EcoDemandRecord::pendingObject");
static_assert(offsetof(EcoDemandRecord, flagByte) == 0x48, "EcoDemandRecord::flagByte");
static_assert(offsetof(EcoDemandRecord, requiredCodes) == 0x4C, "EcoDemandRecord::requiredCodes");
static_assert(offsetof(EcoDemandRecord, auxiliaryBlock) == 0x64, "EcoDemandRecord::auxiliaryBlock");
static_assert(offsetof(EcoDemandRecord, auxiliaryFlag) == 0x68, "EcoDemandRecord::auxiliaryFlag");
static_assert(offsetof(EcoDemandRecord, fifthValueCopy) == 0x6C, "EcoDemandRecord::fifthValueCopy");
static_assert(sizeof(EcoDemandRecord) == 0x70, "EcoDemandRecord size");

} /* namespace engine::economyai */

#endif
