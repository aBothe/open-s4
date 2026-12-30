/*
 * EcoTransferRecord.hpp - a record of EconomyAI.dll with vtable 0x19816250 (constructor 0x198086F0 and slot 2 0x19808810
 * ported; deleting destructor 0x198086D0 and its body 0x19808770 ported; constructor 0x198086A0 not ported, see
 * the .cpp; slot 3 0x19808DE0 ported; 0x19808A00 and 0x19808BC0 in EcoTransferRecord_Targets.cpp). Class and field names are guesses. The base part is the one of vtable
 * 0x198160D0 (base constructor 0x19802C90). No C++ virtual functions: the table is the original's.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOTRANSFERRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOTRANSFERRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"

namespace engine::economyai {

class EcoTransferRecord {
public:
    /* 0x198086F0 (thiscall, one argument; ret 4; returns this) */
    EcoTransferRecord *Construct(uint32_t argumentValue);
    /* 0x198086D0 (thiscall, one argument: flags; ret 4; returns this): slot 0, the deleting destructor */
    EcoTransferRecord *DeletingDestructor(uint32_t flags);
    /* 0x19808810 (thiscall, ret 0; returns al): slot 2 */
    bool ReviewTransferStatus();
    /* 0x19808DE0 (thiscall, ret 0; returns 1 in eax): slot 3. Gives the owner's word at +0x20 the identifier when it is 0, then
     * (in phase 2) passes each pending pair to the owner's interface slot 2 and calls its slot 3; else sets the state to 1 and
     * clears the owner's word again when it still holds the identifier. See EcoTransferRecord_AdvanceAndNotify.cpp. */
    int32_t AdvanceAndNotifyOwner();
    /* 0x19808770 (thiscall, ret 0; eax 0): the destructor body. Calls slot 4 of the eco manager with value, frees the pending
     * points and steps down to the base vtable. */
    void DestructBody();
    /* 0x19808A00 (thiscall, one argument: the packed point; ret 4; al 1): clears completedByte and appends the point to the
     * pending points. */
    bool AppendPendingPoint(uint32_t packedPoint);
    /* 0x19808BC0 (thiscall, two arguments: code, packed point; ret 8; returns eax): sets completionFlag and appends the cells
     * around the targets of the code. Returns the number of nodes taken (codes 1, 4, 6, 14, 16, 17, 18), 0 for codes 5, 15,
     * 43 and 44, and for any other code 1 when the point is not 0, else 0. */
    int32_t QueueCellsAroundTargets(int32_t code, int32_t targetPoint);

    /* the vector of pending points: its allocator byte is argumentLowByte, then begin, end and capacity end */
    msvc6::Vector<uint32_t> &PendingPoints() { return *reinterpret_cast<msvc6::Vector<uint32_t> *>(&argumentLowByte); }

    void *vtableAddress;             /* +0x00: 0x19816250 */
    int32_t baseFirstWord;           /* +0x04: base part */
    int32_t baseSecondWord;          /* +0x08: base part */
    int32_t identifier;              /* +0x0C: the transfer's id, given to the owner's word at +0x20 (guess) */
    int32_t limit;                   /* +0x10: 0xC after construction */
    int32_t state;                   /* +0x14: 2 after construction; 3 or 1 set by slot 2 */
    uint8_t unknownBeforeOwner[0x10]; /* +0x18..+0x27 */
    void *ownerObject;               /* +0x28: the owner (its +0x20 word, +0x24 pointer and the interface behind it are read by
                                      * AdvanceAndNotifyOwner; their layout is not known) */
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
static_assert(offsetof(EcoTransferRecord, identifier) == 0x0C, "EcoTransferRecord::identifier");
static_assert(offsetof(EcoTransferRecord, ownerObject) == 0x28, "EcoTransferRecord::ownerObject");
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
int32_t CC_THISCALL S4R_EcoTransferRecord_AdvanceAndNotifyOwner(EcoTransferRecord *self);
void CC_THISCALL S4R_EcoTransferRecord_DestructBody(EcoTransferRecord *self);
bool CC_THISCALL S4R_EcoTransferRecord_AppendPendingPoint(EcoTransferRecord *self, uint32_t packedPoint);
int32_t CC_THISCALL S4R_EcoTransferRecord_QueueCellsAroundTargets(EcoTransferRecord *self, int32_t code, int32_t targetPoint);

} /* namespace engine::economyai */

#endif
