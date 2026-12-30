/*
 * EcoGoalSlots.hpp - the record of kind 3 of the sector storage of EconomyAI.dll (vtable 0x19816110 of the original). The class
 * name is a guess: it keeps five and ten dword slots and eleven EcoSlotRecord entries. Names of the counters and of the request
 * fields are guesses from their use in Update and SelectRequest.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOGOALSLOTS_HPP
#define S4R_ENGINE_ECONOMYAI_ECOGOALSLOTS_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/records/EcoSlotRecord.hpp"

namespace engine::economyai {

class EcoTransportJob;

class EcoGoalSlots final : public EcoSectorRecord {
public:
    /* 0x19802F30 (thiscall, ret 0; returns this): the constructor */
    EcoGoalSlots();

    /* 0x198032A0 (slot 2): runs Update(1), picks a target building when there is none and passes each record's shortfall to it
     * (the key 0x12 also sends a message). True when the owner has no kind 2 record with key54 0x15 but has one with 0x14. */
    bool Review() override;
    /* 0x198034A0 (slot 3, returns al = 0): adds a demand record built with the record's id and the storage's centre point of
     * code 0x15, keeps the AddRecord result in storedValue and sets the sub kind to 1 */
    bool Execute() override;
    /* 0x19803530 (slot 4): true */
    bool IsReadyToStart() override;
    /* 0x19803540 (slot 5): calls Update(0), then returns gateValue != 0 */
    bool TryStart() override;

    /* 0x19803670 (thiscall, one argument read as a byte: mark the counted records; ret 4): recounts the slot records from the
     * owner's kind 9 and kind 2 records, asks for settlers and goods that are short, then advances the request. */
    void Update(uint8_t markCounted);
    /* 0x19803B20 (thiscall, ret 0; returns al): sets a new request when something is short; else releases a surplus object when
     * the requested count is large. True when a request was set. */
    bool SelectRequest();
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

static_assert(offsetof(EcoGoalSlots, requestBuildingId) == 0x3C, "EcoGoalSlots::requestBuildingId");
static_assert(offsetof(EcoGoalSlots, targetBuildingId) == 0x5C, "EcoGoalSlots::targetBuildingId");
static_assert(offsetof(EcoGoalSlots, gateValue) == 0x58, "EcoGoalSlots::gateValue");
static_assert(offsetof(EcoGoalSlots, records) == 0x60, "EcoGoalSlots::records");
static_assert(offsetof(EcoGoalSlots, fiveSlots) == 0x110, "EcoGoalSlots::fiveSlots");
static_assert(offsetof(EcoGoalSlots, tenSlots) == 0x124, "EcoGoalSlots::tenSlots");

static_assert(sizeof(EcoGoalSlots) == 0x14C, "EcoGoalSlots size");

} /* namespace engine::economyai */

#endif
