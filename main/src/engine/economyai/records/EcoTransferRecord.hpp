/*
 * EcoTransferRecord.hpp - the record of kind 12 of EconomyAI.dll (vtable 0x19816250 of the original). Class and field names are
 * guesses. Slot 3 is in EcoTransferRecord_AdvanceAndNotify.cpp, the pending points in EcoTransferRecord_Targets.cpp.
 *
 * Not ported: 0x198086A0 (a constructor without arguments that reads the byte at [esp+7]: it is not an argument, and nothing
 * calls it).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOTRANSFERRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOTRANSFERRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoTransferRecord final : public EcoSectorRecord {
public:
    /* 0x198086F0 (thiscall, one argument; ret 4; returns this) */
    explicit EcoTransferRecord(uint32_t argumentValue);
    /* 0x19808770 (destructor body; slot 0 is 0x198086D0): calls slot 4 of the eco manager with value and frees the pending
     * points */
    ~EcoTransferRecord() override;

    /* 0x19808810 (slot 2) */
    bool Review() override;
    /* 0x19808DE0 (slot 3, al = 1): gives the storage's word at +0x20 the record's id when it is 0, then (in phase 2) passes
     * each pending pair to the manager's slot 2 and calls its slot 3; else retires the record with state 1 and clears the
     * storage's word again when it still holds the id */
    bool Execute() override;
    /* 0x19808E90 (slot 4): phase 1 calls slot 4 of the manager with value and retires the record */
    bool IsReadyToStart() override;
    /* 0x19808EC0 (slot 5, al = 0): when no id list holds value, calls slot 4 of the manager and retires the record */
    bool TryStart() override;

    /* 0x19808A00 (thiscall, one argument: the packed point; ret 4; al 1): clears completedByte and appends the point to the
     * pending points. */
    bool AppendPendingPoint(uint32_t packedPoint);
    /* 0x19808BC0 (thiscall, two arguments: code, packed point; ret 8; returns eax): sets completionFlag and appends the cells
     * around the targets of the code. Returns the number of nodes taken (codes 1, 4, 6, 14, 16, 17, 18), 0 for codes 5, 15,
     * 43 and 44, and for any other code 1 when the point is not 0, else 0. */
    int32_t QueueCellsAroundTargets(int32_t code, int32_t targetPoint);

    int32_t value;                   /* +0x2C: argument of the constructor */
    int32_t phase;                   /* +0x30: 2 after construction; 1 or 2 read by slot 2 */
    int32_t unknown34;               /* +0x34: zeroed by the constructor */
    uint8_t completedByte;           /* +0x38: 1 after construction */
    uint8_t unknownAfterCompletedByte[3]; /* +0x39..+0x3B */
    msvc6::Vector<uint32_t> pendingPoints; /* +0x3C: its allocator byte is the low byte of the constructor's argument */
    uint8_t completionFlag;          /* +0x4C: 0 after construction; slot 2 returns false while it is 0 */
};

static_assert(offsetof(EcoTransferRecord, value) == 0x2C, "EcoTransferRecord::value");
static_assert(offsetof(EcoTransferRecord, phase) == 0x30, "EcoTransferRecord::phase");
static_assert(offsetof(EcoTransferRecord, completedByte) == 0x38, "EcoTransferRecord::completedByte");
static_assert(offsetof(EcoTransferRecord, pendingPoints) == 0x3C, "EcoTransferRecord::pendingPoints");
static_assert(offsetof(EcoTransferRecord, completionFlag) == 0x4C, "EcoTransferRecord::completionFlag");
static_assert(sizeof(EcoTransferRecord) == 0x50, "EcoTransferRecord size");

} /* namespace engine::economyai */

#endif
