/*
 * EcoTaskRecord_Recompute.cpp - 0x19806E80 of EconomyAI.dll, slot 2 of EcoTaskRecord. The locals of the listing are typed
 * here: the cell list at [esp + 0x24], the entry vector at [esp + 0x34] (filled by the manager's slot 62) and the one at
 * [esp + 0x44] (filled by slot 45).
 *
 * Notes:
 *  - The listing's EH state writes ([esp + 0x5C] and [esp + 0x60] bytes, fs:[0] handling) are not reproduced.
 *  - 0x19805180 and 0x19807E50 (no-op stubs, ret 8) are called by the listing on a vector; they have no effect.
 *  - 0x198144B0 (start) and 0x198144C0 (sample) are timers on the global object 0x19818220 (EcoPhaseTimer).
 *  - The function always returns false (the listing's only return sets al to 0).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/records/EcoRateRecord.hpp"
#include "engine/economyai/planning/EcoPointEntryVector.hpp"
#include "engine/economyai/planning/EcoTaskRecord.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EcoWeightedMatches.hpp"
#include "engine/economyai/sector/EcoPackedCellVector.hpp"
#include "game/ecosector/CEcoTripleList.hpp"

namespace engine::economyai {

using game::ecosector::CEcoTripleList;
using game::ecosector::IAIEcoManager;

namespace {

/* the global phase timer object of the listing (ecx = 0x19818220) */
constexpr uintptr_t kPhaseTimerAddress = 0x19818220u;
constexpr int32_t kOwnedRecordTypeValue = 8;
constexpr uint32_t kDemandSecondValue = 9;
constexpr uint32_t kStateReset = 200;

void CallPhaseTimerStart()
{
    /* 0x198144B0 on the global timer */
    reinterpret_cast<EcoPhaseTimer *>(kPhaseTimerAddress)->StampLastCounter();
}

void CallPhaseTimerSample()
{
    /* 0x198144C0: the rebuilt EcoPhaseTimer::Sample (thiscall, no arguments) on the same global */
    reinterpret_cast<EcoPhaseTimer *>(kPhaseTimerAddress)->Sample();
}

/* a rate record on the heap; null when the allocation fails */
EcoRateRecord *NewRateRecord(int32_t x, int32_t y, int32_t value)
{
    void *const block = operator new(sizeof(EcoRateRecord));
    return block != nullptr ? ::new (block) EcoRateRecord(x, y, value) : nullptr;
}

EcoAllocatedRecord *NewRateRecordList()
{
    void *const block = operator new(EcoAllocatedRecord::kAllocationSize);
    return block != nullptr ? ::new (block) EcoAllocatedRecord(kOwnedRecordTypeValue) : nullptr;
}

} /* namespace */

/* 0x19806E80 (thiscall, no arguments; ret 0; bool in al, always false). See the file comment. */
bool EcoTaskRecord::Review()
{
    /* listing 0x19806E95..0x19806ED8: the locals are cleared */
    EcoPackedCellVector cells{};
    EcoPointEntryVector groundEntries{}; /* [esp + 0x34] */
    EcoPointEntryVector cellEntries{};   /* [esp + 0x44] */
    uint32_t insertedTotal = 0;  /* [esp + 0x18] */

    /* listing 0x19806EE4..0x19806EFA: the owned object of the previous run is deleted (deleting destructor with flags 1) */
    if (ownedObject54 != nullptr) {
        delete ownedObject54;
        ownedObject54 = nullptr;
    }

    EcoSectorStorage *const storage = owner;

    /* listing 0x19806EFD..0x19806F1D: the product id of the argument and the kind */
    fieldKey = S4R_EcoProductionTable_FindProductIdBySearchKey(argument, storage->kind);

    /* listing 0x19806F1D..0x19806F3D: the cell list is cleared (0x19805180 is a no-op) and then filled by
     * CollectCellsAroundKind2 with the product id */
    cells.end = cells.begin;
    storage->CollectCellsAroundKind2(fieldKey, &cells);

    /* demand records for the key2C codes (listing 0x19806F3D..0x19806FBC, 0x19806FBC..0x19807034, 0x19807034..0x19807141) */
    auto TryAddDemandRecord = [this, storage](int32_t code, int32_t countKey, int32_t factoryArgument, int32_t thirdValue) {
        if (storage->CountForCodeWithinLimit(code))
            return;
        counter -= 1;
        if (storage->CountKind2ByKey54WhenKey30IsThree(countKey) <= 0 || counter >= 0)
            return;
        const int32_t factoryValue = storage->AveragePointForCode(factoryArgument);
        void *const block = operator new(sizeof(EcoDemandRecord));
        EcoDemandRecord *const demand =
            block != nullptr ? ::new (block) EcoDemandRecord(this->id, static_cast<int32_t>(kDemandSecondValue), thirdValue,
                                                             factoryValue, 0, 0)
                             : nullptr;
        storage->AddRecord(demand);
        counter = static_cast<int32_t>(kStateReset);
    };

    if (argument == 0x70)
        TryAddDemandRecord(7, 0x16, 0x18, 7);
    if (argument == 0x50)
        TryAddDemandRecord(0xE, 0x16, 0x18, 0xE);
    if (argument == 0x10 && storage->kind == 1)
        TryAddDemandRecord(0x19, 0x2C, 0x16, 0x19);
    if (argument == 0x10 && storage->kind == 4)
        TryAddDemandRecord(0x1C, 0x2C, 0x16, 0x1C);

    /* listing 0x19807141: the dispatch on the argument. -6, or -4..-2, take the else branch; -5 and below -6, and -1 and above,
     * take the main branch */
    const int32_t key = argument;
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
        slotCount = static_cast<int32_t>(storage->parent->evaluatorObject->Slot45(static_cast<uint32_t>(key), &cellEntries));

        /* listing 0x19807173..0x198071A2: the owned object of +0x54 */
        ownedObject54 = NewRateRecordList();

        /* listing 0x198071A2..0x19807326 and 0x198071A8..0x19807321: the loop over the entries of slot 45 */
        for (uint32_t index = 0;; ++index) {
            if (cellEntries.begin == nullptr)
                break;
            const int32_t entryCount = static_cast<int32_t>(reinterpret_cast<uintptr_t>(cellEntries.end) -
                                                            reinterpret_cast<uintptr_t>(cellEntries.begin)) /
                                       static_cast<int32_t>(sizeof(EcoPointEntry));
            if (index >= static_cast<uint32_t>(entryCount))
                break;

            const EcoPointEntry *entry = cellEntries.begin + index;
            const int32_t entryValue = entry->value;
            const int32_t entryX = entry->x;
            const int32_t entryY = entry->y;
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
                argument, static_cast<int32_t>(packedPoint), cells.unknown00[0], copy, copyEnd,
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(copyEnd)));

            /* listing 0x19807275..0x198072BB: for keys 0x70 and 0x60 the value is forwarded to the kind 6 record */
            uint32_t remaining = static_cast<uint32_t>(entryValue);
            const int32_t keyNow = argument;
            if (keyNow == 0x70 || keyNow == 0x60) {
                const int32_t entryXNow = entry->x;
                const int32_t entryYNow = entry->y;
                const uint8_t forwarded = static_cast<uint8_t>(storage->ForwardToKind6Record(entryXNow, entryYNow));
                if (forwarded != 0)
                    remaining = storage->parent->evaluatorObject->Slot44(keyNow, entryXNow, entryYNow);
            }

            /* listing 0x198072BF..0x1980730F: the remaining amount, and a rate record for a positive remainder */
            const int32_t remainingValue = static_cast<int32_t>(remaining) - static_cast<int32_t>(sumWeights);
            if (remainingValue > 0) {
                ownedObject54->InsertByScore(NewRateRecord(entryX, entryY, entryValue));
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
        slotCount = storage->parent->evaluatorObject->Slot62(valueForSlot, reinterpret_cast<CEcoTripleList *>(&groundEntries));
        CallPhaseTimerSample();

        ownedObject54 = NewRateRecordList();
        CallPhaseTimerStart();

        /* listing 0x198073F4..0x1980747A: the loop over the entries of slot 62 */
        for (uint32_t index = 0;; ++index) {
            if (groundEntries.begin == nullptr)
                break;
            const int32_t entryCount = static_cast<int32_t>(reinterpret_cast<uintptr_t>(groundEntries.end) -
                                                            reinterpret_cast<uintptr_t>(groundEntries.begin)) /
                                       static_cast<int32_t>(sizeof(EcoPointEntry));
            if (index >= static_cast<uint32_t>(entryCount))
                break;

            const EcoPointEntry *entry = groundEntries.begin + index;
            if (entry->value > 0) {
                ownedObject54->InsertByScore(NewRateRecord(entry->x, entry->y, entry->value));
            }
        }

        /* listing 0x1980747F..0x198074B2: the copy loop of the vector is skipped (its end is its begin); the no-op stub
         * 0x19807E50 is not called; the end is written from the begin and the timer is sampled */
        groundEntries.end = groundEntries.begin;
        CallPhaseTimerSample();
    }

    /* listing 0x198074C0..0x198074C8: the node list of the owned object is renumbered */
    ownedObject54->ownedBlock->RenumberNodes();

    /* listing 0x198074C2..0x198074E9: the cell list is cleared (end = begin) */
    cells.end = cells.begin;

    /* listing 0x198074E9..0x19807510: the flag at +0x5C follows the count of the first set */
    if (storedValue == 0) {
        if (static_cast<int32_t>(insertedTotal) >= limit) {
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

} /* namespace engine::economyai */
