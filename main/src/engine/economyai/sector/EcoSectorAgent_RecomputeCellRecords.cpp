/*
 * EcoSectorAgent_RecomputeCellRecords.cpp - 0x19806E80 of EconomyAI.dll (EcoSectorAgent::RecomputeCellRecords, a name guess),
 * "slot 88 of 0x1981609C" (slot 2 of the table 0x198161F4, see EcoSectorAgent.hpp). The locals of the listing are typed
 * here: the cell list at [esp + 0x24], the entry vector at [esp + 0x34] (filled by the manager's slot 62) and the one at
 * [esp + 0x44] (filled by slot 45).
 *
 * Notes:
 *  - The listing's EH state writes ([esp + 0x5C] and [esp + 0x60] bytes, fs:[0] handling) are not reproduced.
 *  - 0x19807E50 (a no-op stub, ret 8) is called by the listing on an empty vector; it has no effect and is not called.
 *  - 0x198144B0 (start) and 0x198144C0 (sample) are timers on the global object 0x19818220 (EcoPhaseTimer).
 *  - The owned object at +0x54 is the EcoAllocatedRecord of the listing (its +0x04 block is an EcoNodeList).
 *  - The function always returns false (the listing's only return sets al to 0).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/records/EcoRateRecord.hpp"
#include "engine/economyai/sector/EcoSectorAgent.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EcoWeightedMatches.hpp"
#include "engine/economyai/sector/EcoPackedCellVector.hpp"
#include "game/ecosector/CEcoTripleList.hpp"

namespace engine::economyai {

using game::ecosector::CEcoTripleList;
using game::ecosector::IAIEcoManager;

namespace {

/* 0x19805180 (thiscall on a vector, two arguments: first, last; ret 8): erases the range (the same helper as in the storage) */
using VectorEraseRangeFn = void(CC_THISCALL *)(void *vector, int32_t *first, int32_t *last);

/* 0x198144B0 (thiscall on the timer, no arguments): starts a phase timer (the global 0x19818220) */
using PhaseTimerStartFn = void(CC_THISCALL *)(void *timer);

/* 0x1980F3B0 (thiscall on the storage, one argument; ret 4; returns eax): a value used as the second value of the demand records
 * (meaning not known) */
using StorageValueFn = int32_t(CC_THISCALL *)(void *storage, int32_t argument);

/* the global phase timer object of the listing (ecx = 0x19818220) */
constexpr uintptr_t kPhaseTimerAddress = 0x19818220u;
constexpr uintptr_t kPhaseTimerStartAddress = 0x198144B0u;
constexpr uintptr_t kVectorEraseRangeAddress = 0x19805180u;
constexpr uintptr_t kStorageValueAddress = 0x1980F3B0u;

constexpr int32_t kOwnedRecordTypeValue = 8;
constexpr uint32_t kDemandSecondValue = 9;
constexpr uint32_t kDemandAllocationSize = 0x70;
constexpr uint32_t kRateRecordAllocationSize = 0x18;
constexpr uint32_t kOwnedRecordAllocationSize = 0x18;
constexpr uint32_t kStateReset = 200;

void CallPhaseTimerStart()
{
    reinterpret_cast<PhaseTimerStartFn>(kPhaseTimerStartAddress)(reinterpret_cast<void *>(kPhaseTimerAddress));
}

void CallPhaseTimerSample()
{
    /* 0x198144C0: the rebuilt EcoPhaseTimer::Sample (thiscall, no arguments) on the same global */
    reinterpret_cast<EcoPhaseTimer *>(kPhaseTimerAddress)->Sample();
}

} /* namespace */

/* 0x19806E80 (thiscall, no arguments; ret 0; bool in al, always false). See the file comment. */
bool EcoSectorAgent::RecomputeCellRecords()
{
    /* listing 0x19806E95..0x19806ED8: the locals are cleared */
    EcoPackedCellVector cells{};
    EntryVector groundEntries{}; /* [esp + 0x34] */
    EntryVector cellEntries{};   /* [esp + 0x44] */
    uint32_t insertedTotal = 0;  /* [esp + 0x18] */

    /* listing 0x19806EE4..0x19806EFA: the owned object of the previous run is deleted (deleting destructor with flags 1) */
    if (ownedObject54 != nullptr) {
        ownedObject54->DeletingDestructor(1u);
        ownedObject54 = nullptr;
    }

    EcoSectorStorage *const storage = this->storage;

    /* listing 0x19806EFD..0x19806F1D: the product id of key2C and the kind */
    valueAt50 = S4R_EcoProductionTable_FindProductIdBySearchKey(static_cast<int32_t>(key2C), storage->kind);

    /* listing 0x19806F1D..0x19806F3D: the cell list is cleared with 0x19805180 and then filled by CollectCellsAroundKind2
     * with valueAt50 */
    reinterpret_cast<VectorEraseRangeFn>(kVectorEraseRangeAddress)(&cells, cells.begin, cells.end);
    cells.end = cells.begin;
    storage->CollectCellsAroundKind2(valueAt50, &cells);

    /* demand records for the key2C codes (listing 0x19806F3D..0x19806FBC, 0x19806FBC..0x19807034, 0x19807034..0x19807141) */
    auto TryAddDemandRecord = [this, storage](int32_t code, int32_t countKey, int32_t factoryArgument, int32_t thirdValue) {
        if (storage->CountForCodeWithinLimit(code))
            return;
        this->mode60 -= 1;
        if (storage->CountKind2ByKey54WhenKey30IsThree(countKey) <= 0 || this->mode60 >= 0)
            return;
        const int32_t factoryValue = reinterpret_cast<StorageValueFn>(kStorageValueAddress)(storage, factoryArgument);
        void *block = EconomyNew(kDemandAllocationSize);
        EcoDemandRecord *demand = nullptr;
        if (block != nullptr) {
            demand = static_cast<EcoDemandRecord *>(block)->Construct(this->idAt0C, static_cast<int32_t>(kDemandSecondValue),
                                                                     thirdValue, factoryValue, 0, 0);
        }
        storage->AddRecord(reinterpret_cast<EcoSectorRecord *>(demand));
        this->mode60 = static_cast<int32_t>(kStateReset);
    };

    if (this->key2C == 0x70)
        TryAddDemandRecord(7, 0x16, 0x18, 7);
    if (this->key2C == 0x50)
        TryAddDemandRecord(0xE, 0x16, 0x18, 0xE);
    if (this->key2C == 0x10 && storage->kind == 1)
        TryAddDemandRecord(0x19, 0x2C, 0x16, 0x19);
    if (this->key2C == 0x10 && storage->kind == 4)
        TryAddDemandRecord(0x1C, 0x2C, 0x16, 0x1C);

    /* listing 0x19807141: the dispatch on key2C. -6, or -4..-2, take the else branch; -5 and below -6, and -1 and above,
     * take the main branch */
    const int32_t key = static_cast<int32_t>(this->key2C);
    bool elseBranch = false;
    if (key == -6)
        elseBranch = true;
    else if (key <= -5)
        elseBranch = false;
    else if (key <= -2)
        elseBranch = true;

    if (!elseBranch) {
        /* listing 0x1980715B..0x19807355: the main branch */
        /* the slot returns a count, which the listing keeps in the +0x34 dword */
        this->vectorBegin34 = reinterpret_cast<Entry *>(
            static_cast<uintptr_t>(storage->parent->evaluatorObject->Slot45(key, &cellEntries)));

        /* listing 0x19807173..0x198071A2: the owned object of +0x54 */
        void *ownedBlock = EconomyNew(kOwnedRecordAllocationSize);
        ownedObject54 = ownedBlock != nullptr
                            ? static_cast<EcoAllocatedRecord *>(ownedBlock)->Construct(kOwnedRecordTypeValue)
                            : nullptr;

        /* listing 0x198071A2..0x19807326 and 0x198071A8..0x19807321: the loop over the entries of slot 45 */
        for (uint32_t index = 0;; ++index) {
            if (cellEntries.begin == nullptr)
                break;
            const int32_t entryCount = static_cast<int32_t>(reinterpret_cast<uintptr_t>(cellEntries.end) -
                                                            reinterpret_cast<uintptr_t>(cellEntries.begin)) /
                                       static_cast<int32_t>(sizeof(Entry));
            if (index >= static_cast<uint32_t>(entryCount))
                break;

            Entry *entry = cellEntries.begin + index;
            const int32_t entryValue = entry->valueAt04;
            const int32_t entryX = entry->xAt06;
            const int32_t entryY = entry->yAt08;
            const uint32_t packedPoint = (static_cast<uint32_t>(entryY) << 16) + static_cast<uint32_t>(entryX);

            /* the listing's temporary at [esp - 0x10] is a copy of the cell list; its count is clamped at zero */
            int32_t cellCount = 0;
            if (cells.begin != nullptr) {
                cellCount = static_cast<int32_t>(reinterpret_cast<uintptr_t>(cells.end) -
                                                 reinterpret_cast<uintptr_t>(cells.begin)) >>
                            2;
                if (cellCount < 0)
                    cellCount = 0;
            }
            int32_t *const copy = static_cast<int32_t *>(EconomyNew(static_cast<uint32_t>(cellCount) * 4u));
            int32_t *copyEnd = copy;
            for (const int32_t *read = cells.begin; read != cells.end; ++read, ++copyEnd) {
                if (copyEnd != nullptr)
                    *copyEnd = *read;
            }

            /* the weighted sum over the temporary (the callee frees the copy; the listing passes the four words of the
             * vector, of which the first and the last are not read) */
            const uint32_t sumWeights = S4R_EcoWeightedMatches_Sum(
                static_cast<int32_t>(this->key2C), static_cast<int32_t>(packedPoint), cells.unknown00[0], copy, copyEnd,
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(copyEnd)));

            /* listing 0x19807275..0x198072BB: for keys 0x70 and 0x60 the value is forwarded to the kind 6 record */
            uint32_t remaining = static_cast<uint32_t>(entryValue);
            const int32_t keyNow = static_cast<int32_t>(this->key2C);
            if (keyNow == 0x70 || keyNow == 0x60) {
                const int32_t entryXNow = entry->xAt06;
                const int32_t entryYNow = entry->yAt08;
                const uint8_t forwarded = static_cast<uint8_t>(storage->ForwardToKind6Record(entryXNow, entryYNow));
                if (forwarded != 0)
                    remaining = storage->parent->evaluatorObject->Slot44(keyNow, entryXNow, entryYNow);
            }

            /* listing 0x198072BF..0x1980730F: the remaining amount, and a rate record for a positive remainder */
            const int32_t remainingValue = static_cast<int32_t>(remaining) - static_cast<int32_t>(sumWeights);
            if (remainingValue > 0) {
                void *rateBlock = EconomyNew(kRateRecordAllocationSize);
                EcoRateRecord *rateRecord = nullptr;
                if (rateBlock != nullptr) {
                    rateRecord = static_cast<EcoRateRecord *>(rateBlock)->Construct(entryX, entryY, entryValue);
                }
                ownedObject54->InsertByScore(reinterpret_cast<EcoListNode *>(rateRecord));
                insertedTotal += static_cast<uint32_t>(remainingValue);
            }
        }

        /* listing 0x19807326..0x1980734C: the vector is cleared (end = begin) */
        cellEntries.end = cellEntries.begin;
    } else {
        /* listing 0x19807355..0x198074C0: the else branch (key is -6, -4, -3 or -2) */
        uint32_t valueForSlot = 1;
        if (key == -3)
            valueForSlot = 5;
        if (key == -2)
            valueForSlot = 6;
        if (key == -6)
            valueForSlot = 2;

        CallPhaseTimerStart();
        /* as above, the slot returns a count, which the listing keeps in the +0x34 dword */
        this->vectorBegin34 = reinterpret_cast<Entry *>(static_cast<uintptr_t>(storage->parent->evaluatorObject->Slot62(
            valueForSlot, reinterpret_cast<CEcoTripleList *>(&groundEntries))));
        CallPhaseTimerSample();

        void *ownedBlock = EconomyNew(kOwnedRecordAllocationSize);
        ownedObject54 = ownedBlock != nullptr
                            ? static_cast<EcoAllocatedRecord *>(ownedBlock)->Construct(kOwnedRecordTypeValue)
                            : nullptr;
        CallPhaseTimerStart();

        /* listing 0x198073F4..0x1980747A: the loop over the entries of slot 62 */
        for (uint32_t index = 0;; ++index) {
            if (groundEntries.begin == nullptr)
                break;
            const int32_t entryCount = static_cast<int32_t>(reinterpret_cast<uintptr_t>(groundEntries.end) -
                                                            reinterpret_cast<uintptr_t>(groundEntries.begin)) /
                                       static_cast<int32_t>(sizeof(Entry));
            if (index >= static_cast<uint32_t>(entryCount))
                break;

            Entry *entry = groundEntries.begin + index;
            if (entry->valueAt04 > 0) {
                void *rateBlock = EconomyNew(kRateRecordAllocationSize);
                EcoRateRecord *rateRecord = nullptr;
                if (rateBlock != nullptr) {
                    rateRecord = static_cast<EcoRateRecord *>(rateBlock)->Construct(entry->xAt06, entry->yAt08, entry->valueAt04);
                }
                ownedObject54->InsertByScore(reinterpret_cast<EcoListNode *>(rateRecord));
            }
        }

        /* listing 0x1980747F..0x198074B2: the copy loop of the vector is skipped (its end is its begin); the no-op stub
         * 0x19807E50 is not called; the end is written from the begin and the timer is sampled */
        groundEntries.end = groundEntries.begin;
        CallPhaseTimerSample();
    }

    /* listing 0x198074C0..0x198074C8: the node list of the owned object is renumbered */
    S4R_EcoNodeList_RenumberNodes(reinterpret_cast<EcoNodeList *>(ownedObject54->ownedBlock));

    /* listing 0x198074C2..0x198074E9: the cell list is cleared (end = begin) */
    cells.end = cells.begin;

    /* listing 0x198074E9..0x19807510: the flag at +0x5C follows the count of the first set */
    if (valueAt20 == 0) {
        if (static_cast<int32_t>(insertedTotal) >= this->modeAt30) {
            flagAt5C = 0;
        } else if (flagAt5C == 0) {
            flagAt5C = 1;
        }
    }

    /* listing 0x19807510..0x1980754D: the three vector buffers are freed */
    EconomyDelete(cells.begin);
    EconomyDelete(groundEntries.begin);
    EconomyDelete(cellEntries.begin);

    return false;
}

/* hook thunk for 0x19806E80: thiscall, no arguments, ret 0, bool in al */
bool CC_THISCALL S4R_EcoSectorAgent_RecomputeCellRecords(EcoSectorAgent *self)
{
    const bool result = self->RecomputeCellRecords();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
