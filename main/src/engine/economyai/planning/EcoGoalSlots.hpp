/*
 * EcoGoalSlots.hpp - an object of EconomyAI.dll with the vtable 0x19816110 (base table 0x198160D0), a record of kind 3 of the
 * sector storage. The class name is a guess: it keeps five and ten dword slots and eleven EcoSlotRecord entries. The first words
 * are those of EcoSectorRecord, which cannot be its base here (that view reaches past the slot records at +0x60).
 * Names of the counters and of the request fields are guesses from their use in Update and SelectRequest.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOGOALSLOTS_HPP
#define S4R_ENGINE_ECONOMYAI_ECOGOALSLOTS_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/records/EcoSlotRecord.hpp"

namespace engine::economyai {

class EcoSectorStorage;
class EcoTransportJob;

class EcoGoalSlots {
public:
    /* 0x19802F30 (thiscall, ret 0; returns this): the constructor */
    EcoGoalSlots *Construct();
    /* 0x198032A0 (thiscall, ret 0; returns bool): vtable slot 2. Runs Update(1), picks a target building when there is none and
     * passes each record's shortfall to it (the key 0x12 also sends a message). True when the owner has no kind 2 record with
     * key54 0x15 but has one with 0x14. */
    bool Step();
    /* 0x19803670 (thiscall, one argument read as a byte: mark the counted records; ret 4): recounts the slot records from the
     * owner's kind 9 and kind 2 records, asks for settlers and goods that are short, then advances the request. */
    void Update(uint8_t markCounted);
    /* 0x19803B20 (thiscall, ret 0; returns al): sets a new request when something is short; else releases a surplus object when
     * the requested count is large. True when a request was set. */
    bool SelectRequest();
    /* 0x19803220 (thiscall, one argument: flags, bit 0 frees the block; ret 4; returns this): deleting destructor */
    void *DeletingDestructor(uint32_t flags);
    /* 0x19803240 (thiscall, ret 0): destructor body. Sets the base vtable. The record array is destroyed by the original with
     * a loop of calls to EcoSlotRecord::Destruct (0x19804030), which does nothing, so nothing else is done here. */
    void DestructorBody();
    /* 0x19803530 (thiscall, ret 0; returns true): vtable slot 4; the name is a guess (constant result) */
    bool IsEnabled();
    /* 0x19803540 (thiscall, ret 0; returns bool): vtable slot 5. Calls Update(0), then returns gateValue != 0. */
    bool RefreshAndCheckGate();
    /* 0x19803560 (thiscall, one argument, ret 4): stores value in the first zero entry of fiveSlots. Returns that index, or 5
     * when all five are set; the caller reads eax, so the index is returned. */
    int32_t StoreInFirstFreeFiveSlot(int32_t value);
    /* 0x19803590 (thiscall, two arguments: value, clearSlot as a byte; ret 8; returns bool): when value is in fiveSlots it is
     * removed (set to 0) if clearSlot is not 0. True when found. */
    bool RemoveFromFiveSlots(int32_t value, uint8_t clearSlot);
    /* 0x198035D0 (thiscall, one argument, ret 4; returns bool): stores value in the first zero entry of tenSlots; false when full */
    bool StoreInFirstFreeTenSlot(int32_t value);
    /* 0x19803600 (thiscall, one argument, ret 4; returns bool): true when value is in tenSlots */
    bool ContainsInTenSlots(int32_t value);
    /* 0x19803630 (thiscall, one argument, ret 4; returns bool): removes value from tenSlots (sets the entry to 0); true when found */
    bool RemoveFromTenSlots(int32_t value);
    /* 0x19803C80 (thiscall, ret 0; returns false): no reads; the name is a guess (constant result) */
    bool ReturnsFalse();
    /* 0x19803C90 (thiscall, one argument, ret 4; returns the index 0..10 of the first record whose key equals the argument, else 11) */
    int32_t FindRecordIndex(int32_t key);
    /* 0x19803CB0 (thiscall, one argument: the job; ret 4; returns al): runs Update(0), then decides whether the job goes on,
     * and may ask the target building for what is short. The name is a guess. */
    bool AcceptTransportJob(EcoTransportJob &job);
    /* 0x19803EC0 (thiscall, one argument: the job; ret 4; returns al): true when the owner has the buildings that the job's
     * product needs (guess); true for a product without a case */
    bool HasRequiredBuildings(const EcoTransportJob &job);

    EcoListNode listNode;                            /* +0x00: vptr 0x19816110 */
    int32_t id;                                      /* +0x0C */
    int32_t kind;                                    /* +0x10: 3 */
    int32_t subKind;                                 /* +0x14 */
    uint8_t unmappedBeforeOwner[0x28 - 0x18];
    EcoSectorStorage *owner;                         /* +0x28 */
    int32_t unmappedWordAt2C;                        /* +0x2C */
    int32_t acceptedBuildingCount;                   /* +0x30 */
    int32_t requestState;                            /* +0x34: 0 new, 1 waiting, 2 none */
    int32_t requestColumn;                           /* +0x38: the column asked of the evaluator, 0 none */
    int32_t requestBuildingId;                       /* +0x3C */
    int32_t emptyBuildingCount40;                    /* +0x40 */
    int32_t emptyBuildingCount44;                    /* +0x44: counted with +0x40; the difference is unknown */
    int32_t stockedBuildingCount;                    /* +0x48 */
    int32_t settlerCount1;                           /* +0x4C: evaluator slot 38 of 1 */
    int32_t settlerCount3;                           /* +0x50: evaluator slot 38 of 3 */
    int32_t settlerCount2;                           /* +0x54: evaluator slot 38 of 2 */
    int32_t gateValue;                               /* +0x58 */
    int32_t targetBuildingId;                        /* +0x5C: receives the shortfalls (slot 67), 0 none */
    EcoSlotRecord records[11];                       /* +0x60, sixteen bytes each */
    int32_t fiveSlots[5];                            /* +0x110 */
    int32_t tenSlots[10];                            /* +0x124 */
};

static_assert(offsetof(EcoGoalSlots, listNode) == 0x00, "EcoGoalSlots::listNode");
static_assert(offsetof(EcoGoalSlots, owner) == 0x28, "EcoGoalSlots::owner");
static_assert(offsetof(EcoGoalSlots, requestBuildingId) == 0x3C, "EcoGoalSlots::requestBuildingId");
static_assert(offsetof(EcoGoalSlots, targetBuildingId) == 0x5C, "EcoGoalSlots::targetBuildingId");
static_assert(offsetof(EcoGoalSlots, gateValue) == 0x58, "EcoGoalSlots::gateValue");
static_assert(offsetof(EcoGoalSlots, records) == 0x60, "EcoGoalSlots::records");
static_assert(offsetof(EcoGoalSlots, fiveSlots) == 0x110, "EcoGoalSlots::fiveSlots");
static_assert(offsetof(EcoGoalSlots, tenSlots) == 0x124, "EcoGoalSlots::tenSlots");

/* hook thunks of EcoGoalSlots (original calling convention, ret N as the listing) */
EcoGoalSlots *CC_THISCALL S4R_EcoGoalSlots_Construct(EcoGoalSlots *self);
bool CC_THISCALL S4R_EcoGoalSlots_Step(EcoGoalSlots *self);
void CC_THISCALL S4R_EcoGoalSlots_Update(EcoGoalSlots *self, uint8_t markCounted);
bool CC_THISCALL S4R_EcoGoalSlots_SelectRequest(EcoGoalSlots *self);
void *CC_THISCALL S4R_EcoGoalSlots_DeletingDestructor(EcoGoalSlots *self, uint32_t flags);
void CC_THISCALL S4R_EcoGoalSlots_DestructorBody(EcoGoalSlots *self);
bool CC_THISCALL S4R_EcoGoalSlots_IsEnabled(EcoGoalSlots *self);
bool CC_THISCALL S4R_EcoGoalSlots_RefreshAndCheckGate(EcoGoalSlots *self);
int32_t CC_THISCALL S4R_EcoGoalSlots_StoreInFirstFreeFiveSlot(EcoGoalSlots *self, int32_t value);
bool CC_THISCALL S4R_EcoGoalSlots_RemoveFromFiveSlots(EcoGoalSlots *self, int32_t value, uint8_t clearSlot);
bool CC_THISCALL S4R_EcoGoalSlots_StoreInFirstFreeTenSlot(EcoGoalSlots *self, int32_t value);
bool CC_THISCALL S4R_EcoGoalSlots_ContainsInTenSlots(EcoGoalSlots *self, int32_t value);
bool CC_THISCALL S4R_EcoGoalSlots_RemoveFromTenSlots(EcoGoalSlots *self, int32_t value);
bool CC_THISCALL S4R_EcoGoalSlots_ReturnsFalse(EcoGoalSlots *self);
int32_t CC_THISCALL S4R_EcoGoalSlots_FindRecordIndex(EcoGoalSlots *self, int32_t key);
bool CC_THISCALL S4R_EcoGoalSlots_AcceptTransportJob(EcoGoalSlots *self, EcoTransportJob *job);
bool CC_THISCALL S4R_EcoGoalSlots_HasRequiredBuildings(EcoGoalSlots *self, EcoTransportJob *job);

} /* namespace engine::economyai */

#endif
