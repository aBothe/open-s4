/*
 * EcoTransferRecord.hpp - a record of EconomyAI.dll with vtable 0x19816250 (constructor 0x198086F0 and slot 2 0x19808810
 * ported; deleting destructor 0x198086D0 ported, its body 0x19808770 stays original; constructor 0x198086A0 not ported, see
 * the .cpp; slot 3 0x19808DE0 not ported). Class and field names are guesses. The base part is the one of vtable
 * 0x198160D0 (base constructor 0x19802C90). No C++ virtual functions: the table is the original's.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOTRANSFERRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOTRANSFERRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoTransferRecord {
public:
    /* 0x198086F0 (thiscall, one argument; ret 4; returns this) */
    EcoTransferRecord *Construct(uint32_t argumentValue);
    /* 0x198086D0 (thiscall, one argument: flags; ret 4; returns this): slot 0, the deleting destructor */
    EcoTransferRecord *DeletingDestructor(uint32_t flags);
    /* 0x19808810 (thiscall, ret 0; returns al): slot 2 */
    bool ReviewTransferStatus();

    void *vtableAddress;             /* +0x00: 0x19816250 */
    int32_t baseFirstWord;           /* +0x04: base part */
    int32_t baseSecondWord;          /* +0x08: base part */
    uint8_t unknownBeforeLimit[4];   /* +0x0C..+0x0F */
    int32_t limit;                   /* +0x10: 0xC after construction */
    int32_t state;                   /* +0x14: 2 after construction; 3 or 1 set by slot 2 */
    uint8_t unknownBeforeValue[0x14]; /* +0x18..+0x2B, the value is at +0x2C */
    int32_t value;                   /* +0x2C: argument of the constructor */
    int32_t phase;                   /* +0x30: 2 after construction; 1 or 2 read by slot 2 */
    int32_t unknown34;               /* +0x34: zeroed by the constructor */
    uint8_t completedByte;           /* +0x38: 1 after construction */
    uint8_t unknownAfterCompletedByte[3]; /* +0x39..+0x3B */
    uint8_t argumentLowByte;         /* +0x3C: low byte of the argument (only this byte is written) */
    void *pendingBlockA;             /* +0x40: zeroed by the constructor */
    void *pendingBlockB;             /* +0x44: zeroed by the constructor */
    int32_t unknown48;               /* +0x48: zeroed by the constructor */
    uint8_t completionFlag;          /* +0x4C: 0 after construction; slot 2 returns false while it is 0 */
};

static_assert(offsetof(EcoTransferRecord, vtableAddress) == 0x00, "EcoTransferRecord::vtableAddress");
static_assert(offsetof(EcoTransferRecord, limit) == 0x10, "EcoTransferRecord::limit");
static_assert(offsetof(EcoTransferRecord, state) == 0x14, "EcoTransferRecord::state");
static_assert(offsetof(EcoTransferRecord, value) == 0x2C, "EcoTransferRecord::value");
static_assert(offsetof(EcoTransferRecord, phase) == 0x30, "EcoTransferRecord::phase");
static_assert(offsetof(EcoTransferRecord, completedByte) == 0x38, "EcoTransferRecord::completedByte");
static_assert(offsetof(EcoTransferRecord, argumentLowByte) == 0x3C, "EcoTransferRecord::argumentLowByte");
static_assert(offsetof(EcoTransferRecord, pendingBlockA) == 0x40, "EcoTransferRecord::pendingBlockA");
static_assert(offsetof(EcoTransferRecord, pendingBlockB) == 0x44, "EcoTransferRecord::pendingBlockB");
static_assert(offsetof(EcoTransferRecord, completionFlag) == 0x4C, "EcoTransferRecord::completionFlag");

/* hook thunks (defined in EcoTransferRecord.cpp) */
EcoTransferRecord *CC_THISCALL S4R_EcoTransferRecord_Construct(EcoTransferRecord *self, uint32_t argumentValue);
EcoTransferRecord *CC_THISCALL S4R_EcoTransferRecord_DeletingDestructor(EcoTransferRecord *self, uint32_t flags);
bool CC_THISCALL S4R_EcoTransferRecord_ReviewTransferStatus(EcoTransferRecord *self);

} /* namespace engine::economyai */

#endif
