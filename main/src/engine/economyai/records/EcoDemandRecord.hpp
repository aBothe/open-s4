/*
 * EcoDemandRecord.hpp - a record of EconomyAI.dll with vtable 0x19816220 (constructor 0x19807E60, deleting destructor
 * 0x19807ED0, body of the destructor 0x19807EF0 not ported). The class name and the field names are guesses from what
 * the code does with them. Its base part is the one of vtable 0x198160D0 (base constructor 0x19802C90 sets the vtable,
 * +4 and +8). No C++ virtual functions: the table is the original's, and the hooks replace its entries.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECODEMANDRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECODEMANDRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoDemandRecord {
public:
    /* 0x19807E60 (thiscall, six arguments; ret 0x18; returns this) */
    EcoDemandRecord *Construct(int32_t firstValue, int32_t secondValue, int32_t thirdValue, int32_t fourthValue,
                               int32_t fifthValue, int32_t sixthValue);
    /* 0x19807ED0 (thiscall, one argument: flags; ret 4; returns this): slot 0, the deleting destructor */
    EcoDemandRecord *DeletingDestructor(uint32_t flags);
    /* 0x19807EF0 (thiscall, ret 0): destructor body. Deletes the pending object through its slot 0 with flag 1, resets
     * the block at +0x64 through 0x19811590 and frees it, then sets the base vtable 0x198160D0. */
    void DestructBody();
    /* 0x19807620 (thiscall, ret 0; no result kept): removes every node of the path list (pathList, an EcoNodeList) from index 0,
     * then clears sixthValue (+0x38) and mode (+0x40). The eax left by the last removal is not reproduced: no caller is known. */
    void ClearPathList();
    /* 0x19807830 (thiscall, ret 0; returns the new mode in eax): looks up every node of the path list by index (the results are
     * dropped), then increments mode (+0x40) and returns it. */
    int32_t AdvanceModeAfterPathScan();
    /* 0x19807650 (thiscall, three arguments; ret 0xC; the eax of the listing is not kept: no caller is known): when the path list
     * has nodes, each node gets the three values (the node is read as an EcoCounterRecord); otherwise a new EcoCounterRecord
     * of 0x18 bytes is built from them, and it is appended to the path list (a null node when the allocation fails). */
    void AddPathEntry(int32_t firstValue, int32_t secondValue, int32_t thirdValue);
    /* 0x19807770 (thiscall, two arguments: output, firstOutputIndex; ret 8; returns the node count in eax): for each node of the
     * path list (index i) the 0x2C-byte element at output + 0x2C * (firstOutputIndex + i) gets the node's third value at +0x1C,
     * first value at +0x20 and second value at +0x24. The element type of the output is not known; the bytes are the listing's. */
    int32_t CopyPathEntriesTo(uint8_t *output, int32_t firstOutputIndex);
    /* 0x19807F60 (thiscall, ret 0; returns al): slot 2 */
    bool VerifyOwnerIdentifier();
    /* 0x19807FC0 (thiscall, ret 0; returns al, always 0): slot 3. See EcoDemandRecord_Plan.cpp. */
    bool PlanDemand();
    /* the six code slots at +0x4C..+0x63 that PlanDemand and EcoSectorPlanner::FillRequiredCodes use. The same bytes are named
     * pathList and pathListSlotsRest for the path-list functions: the two readings conflict and are not resolved. */
    int32_t *RequiredCodes() { return reinterpret_cast<int32_t *>(&pathList); }
    /* 0x19808230 (thiscall, ret 0; returns al): slot 4 */
    bool AdvanceState();
    /* 0x198082A0 (thiscall, ret 0; returns al): slot 5 */
    bool IsOwnerAcceptingIdentifier();

    /* members; the offsets are checked below */
    void *vtableAddress;       /* +0x00: 0x19816220 */
    int32_t baseFirstWord;     /* +0x04: base part, zeroed by 0x19802C90 */
    int32_t baseSecondWord;    /* +0x08: base part, zeroed by 0x19802C90 */
    int32_t identifier;        /* +0x0C: set by the owner, compared with the owner's answers */
    int32_t limit;             /* +0x10: 10 after construction */
    int32_t state;             /* +0x14: 2 after construction, 3 once advanced */
    uint8_t unknownBeforeFirstValue[8]; /* +0x18..+0x1F: not written by the code of this class */
    int32_t firstValue;        /* +0x20: first argument of the constructor */
    int32_t failureFlag;       /* +0x24: set to 1 when a check fails */
    void *ownerObject;         /* +0x28: object whose first word is passed to 0x1980A7C0 and 0x1980A7D0 */
    int32_t thirdValue;        /* +0x2C: third argument */
    int32_t fourthValue;       /* +0x30: fourth argument */
    int32_t fifthValue;        /* +0x34: fifth argument */
    int32_t sixthValue;        /* +0x38: sixth argument */
    int32_t secondValue;       /* +0x3C: second argument */
    int32_t mode;              /* +0x40: 0 after construction; 1 or 2 selects the branch of AdvanceState */
    void *pendingObject;       /* +0x44: nonzero makes the checks fail */
    uint8_t flagByte;          /* +0x48: 0 after construction */
    uint8_t unknownAfterFlagByte[3]; /* +0x49..+0x4B: padding of the record */
    void *pathList;            /* +0x4C: list object (its first word is read by 0x19807620) */
    int32_t pathListSlotsRest[5]; /* +0x50..+0x63: zeroed by the constructor */
    void *auxiliaryBlock;      /* +0x64: freed by the destructor */
    uint8_t auxiliaryFlag;     /* +0x68 */
    uint8_t unknownAfterAuxiliaryFlag[3]; /* +0x69..+0x6B */
    int32_t fifthValueCopy;    /* +0x6C: fifth argument, stored a second time */
};

static_assert(offsetof(EcoDemandRecord, vtableAddress) == 0x00, "EcoDemandRecord::vtableAddress");
static_assert(offsetof(EcoDemandRecord, identifier) == 0x0C, "EcoDemandRecord::identifier");
static_assert(offsetof(EcoDemandRecord, limit) == 0x10, "EcoDemandRecord::limit");
static_assert(offsetof(EcoDemandRecord, state) == 0x14, "EcoDemandRecord::state");
static_assert(offsetof(EcoDemandRecord, firstValue) == 0x20, "EcoDemandRecord::firstValue");
static_assert(offsetof(EcoDemandRecord, failureFlag) == 0x24, "EcoDemandRecord::failureFlag");
static_assert(offsetof(EcoDemandRecord, ownerObject) == 0x28, "EcoDemandRecord::ownerObject");
static_assert(offsetof(EcoDemandRecord, thirdValue) == 0x2C, "EcoDemandRecord::thirdValue");
static_assert(offsetof(EcoDemandRecord, fourthValue) == 0x30, "EcoDemandRecord::fourthValue");
static_assert(offsetof(EcoDemandRecord, fifthValue) == 0x34, "EcoDemandRecord::fifthValue");
static_assert(offsetof(EcoDemandRecord, sixthValue) == 0x38, "EcoDemandRecord::sixthValue");
static_assert(offsetof(EcoDemandRecord, secondValue) == 0x3C, "EcoDemandRecord::secondValue");
static_assert(offsetof(EcoDemandRecord, mode) == 0x40, "EcoDemandRecord::mode");
static_assert(offsetof(EcoDemandRecord, pendingObject) == 0x44, "EcoDemandRecord::pendingObject");
static_assert(offsetof(EcoDemandRecord, flagByte) == 0x48, "EcoDemandRecord::flagByte");
static_assert(offsetof(EcoDemandRecord, pathList) == 0x4C, "EcoDemandRecord::pathList");
static_assert(offsetof(EcoDemandRecord, auxiliaryBlock) == 0x64, "EcoDemandRecord::auxiliaryBlock");
static_assert(offsetof(EcoDemandRecord, auxiliaryFlag) == 0x68, "EcoDemandRecord::auxiliaryFlag");
static_assert(offsetof(EcoDemandRecord, fifthValueCopy) == 0x6C, "EcoDemandRecord::fifthValueCopy");

/* hook thunks (defined in EcoDemandRecord.cpp, installed by the hook table) */
EcoDemandRecord *CC_THISCALL S4R_EcoDemandRecord_Construct(EcoDemandRecord *self, int32_t firstValue, int32_t secondValue,
                                                           int32_t thirdValue, int32_t fourthValue, int32_t fifthValue,
                                                           int32_t sixthValue);
EcoDemandRecord *CC_THISCALL S4R_EcoDemandRecord_DeletingDestructor(EcoDemandRecord *self, uint32_t flags);
void CC_THISCALL S4R_EcoDemandRecord_DestructBody(EcoDemandRecord *self);
bool CC_THISCALL S4R_EcoDemandRecord_VerifyOwnerIdentifier(EcoDemandRecord *self);
bool CC_THISCALL S4R_EcoDemandRecord_PlanDemand(EcoDemandRecord *self);
bool CC_THISCALL S4R_EcoDemandRecord_AdvanceState(EcoDemandRecord *self);
bool CC_THISCALL S4R_EcoDemandRecord_IsOwnerAcceptingIdentifier(EcoDemandRecord *self);
void CC_THISCALL S4R_EcoDemandRecord_ClearPathList(EcoDemandRecord *self);
int32_t CC_THISCALL S4R_EcoDemandRecord_AdvanceModeAfterPathScan(EcoDemandRecord *self);
void CC_THISCALL S4R_EcoDemandRecord_AddPathEntry(EcoDemandRecord *self, int32_t firstValue, int32_t secondValue,
                                                  int32_t thirdValue);
int32_t CC_THISCALL S4R_EcoDemandRecord_CopyPathEntriesTo(EcoDemandRecord *self, uint8_t *output, int32_t firstOutputIndex);

} /* namespace engine::economyai */

#endif
