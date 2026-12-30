/*
 * EcoTaskRecord.hpp - the record of kind 5 of EconomyAI.dll (vtable 0x198161F4 of the original). It owns a node list (+0x4C)
 * and a list of rate records ordered by score (+0x54). Names are guesses from the bodies. Slot 2 is in
 * EcoTaskRecord_Recompute.cpp.
 */
#ifndef S4R_ECONOMYAI_ECOTASKRECORD_HPP
#define S4R_ECONOMYAI_ECOTASKRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoAllocatedRecord;
class EcoNodeList;

class EcoTaskRecord final : public EcoSectorRecord {
public:
    /* 0x19806DB0 (thiscall, one argument, ret 4; returns this): the argument goes to +0x2C and +0x30 is 0x28 when the argument
     * is 0x60, else 0 */
    explicit EcoTaskRecord(int32_t argument);
    /* 0x19806E10 (destructor body; slot 0 is 0x19806D90): frees the node list and the rate records */
    ~EcoTaskRecord() override;

    /* 0x19806E80 (slot 2, al = 0): rebuilds the rate records for argument: fills a cell list from the storage, sums the
     * weights with 0x1980CBF0, adds demand records, and inserts rate records into ownedObject54 */
    bool Review() override;
    /* 0x19807560 (slot 3, al = 1): adds an EcoGoalPlan to the storage unless the storage holds a kind 7 record */
    bool Execute() override;
    /* 0x198075E0 (slot 4): true */
    bool IsReadyToStart() override;
    /* 0x198075F0 (slot 5): looks up fieldKey in the registry of the storage (FindKindCNodeByField2C); when the node found has
     * field30 == 2, continueScanFlag = 1 and the result is false, else true */
    bool TryStart() override;

    /* 0x19807710 (thiscall, two arguments: firstValue, secondValue; ret 8; returns al): true when a rate record of
     * ownedObject54 covers the two values */
    bool IsCoveredByNodeList(int32_t firstValue, int32_t secondValue) const;

    int32_t argument;               /* +0x2C: the argument of the constructor */
    int32_t limit;                  /* +0x30: 0x28 when the argument is 0x60, else 0 */
    int32_t slotCount;              /* +0x34: the result of the eco manager's slot 45 or 62; not written by the constructor */
    int32_t wordAt38;               /* +0x38: cleared by the constructor */
    uint8_t unknownAt3C[0x48 - 0x3C];
    uint32_t wordAt48;              /* +0x48: cleared by the destructor */
    EcoNodeList *ownedBuffer;       /* +0x4C */
    int32_t fieldKey;               /* +0x50: the product id of the argument; TryStart looks it up */
    EcoAllocatedRecord *ownedObject54; /* +0x54: the rate records */
    uint8_t flagByte58;             /* +0x58: cleared by the constructor */
    uint8_t unknownAt59[3];
    int32_t flagAt5C;               /* +0x5C: 0 or 1, follows the sum of the rate records */
    int32_t counter;                /* +0x60: 0xC8 after the constructor; counted down before a demand record is added */
};

static_assert(offsetof(EcoTaskRecord, argument) == 0x2C, "EcoTaskRecord::argument");
static_assert(offsetof(EcoTaskRecord, limit) == 0x30, "EcoTaskRecord::limit");
static_assert(offsetof(EcoTaskRecord, slotCount) == 0x34, "EcoTaskRecord::slotCount");
static_assert(offsetof(EcoTaskRecord, wordAt48) == 0x48, "EcoTaskRecord::wordAt48");
static_assert(offsetof(EcoTaskRecord, ownedBuffer) == 0x4C, "EcoTaskRecord::ownedBuffer");
static_assert(offsetof(EcoTaskRecord, fieldKey) == 0x50, "EcoTaskRecord::fieldKey");
static_assert(offsetof(EcoTaskRecord, ownedObject54) == 0x54, "EcoTaskRecord::ownedObject54");
static_assert(offsetof(EcoTaskRecord, flagByte58) == 0x58, "EcoTaskRecord::flagByte58");
static_assert(offsetof(EcoTaskRecord, flagAt5C) == 0x5C, "EcoTaskRecord::flagAt5C");
static_assert(offsetof(EcoTaskRecord, counter) == 0x60, "EcoTaskRecord::counter");
static_assert(sizeof(EcoTaskRecord) == 0x64, "EcoTaskRecord size");

} /* namespace engine::economyai */

#endif
