/*
 * EcoSectorAgent_RecomputeCellRecords.cpp - 0x19806E80 of EconomyAI.dll (EcoSectorAgent::RecomputeCellRecords, a name guess),
 * vtable slot 88 of 0x1981609C. A transliteration of the listing: the locals of the listing live in a byte frame, so every
 * [esp + n] of the listing is Dword(n) (or Byte(n)), with n the offset from the frame base S (the esp after the four register
 * pushes). The temporary that the listing builds at esp - 0x10 is at offsets -0x10 .. -0x04 of the frame (kind byte, begin,
 * end, capacity); its four words are passed to 0x1980CBF0 as the listing pushes them (EcoWeightedMatches::Sum frees begin).
 *
 * Notes on the transliteration:
 *  - The listing's EH state writes ([esp + 0x5C] and [esp + 0x60] bytes, fs:[0] handling) are not reproduced.
 *  - The listing reads one byte of its frame ([esp + 0x13], never written before) that is not an argument. The frame is zeroed
 *    here, so that byte is 0; the original reads whatever the stack held.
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

namespace engine::economyai {

namespace {

/* 0x19805180 (thiscall on a vector, two arguments: first, last; ret 8): erases the range (the same helper as in the storage) */
using VectorEraseRangeFn = void(CC_THISCALL *)(void *vector, int32_t *first, int32_t *last);

/* 0x198144B0 (thiscall on the timer, no arguments): starts a phase timer (the global 0x19818220) */
using PhaseTimerStartFn = void(CC_THISCALL *)(void *timer);

/* 0x1980F3B0 (thiscall on the storage, one argument; ret 4; returns eax): a value used as the second value of the demand records
 * (meaning not known) */
using StorageValueFn = int32_t(CC_THISCALL *)(void *storage, int32_t argument);

/* the evaluator's slots 44, 45 and 62 are stdcall: the evaluator object is the first stack argument (the listing pushes it last) */
using EvaluatorSlotFortyFourFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t key, int32_t x, int32_t y);
using EvaluatorSlotFortyFiveFn = EcoSectorAgent::Entry *(CC_STDCALL *)(void *evaluator, int32_t key, void *outList);
using EvaluatorSlotSixtyTwoFn = EcoSectorAgent::Entry *(CC_STDCALL *)(void *evaluator, int32_t value, void *outPointer);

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
constexpr uint32_t kFrameBytes = 0x200;
constexpr uint32_t kFrameBase = 0x100;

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
    alignas(8) uint8_t frame[kFrameBytes] = {};
    uint8_t *const S = frame + kFrameBase;
    auto Dword = [S](int32_t offset) -> uint32_t & { return *reinterpret_cast<uint32_t *>(S + offset); };
    auto Byte = [S](int32_t offset) -> uint8_t & { return S[offset]; };
    auto Address = [S](int32_t offset) -> void * { return S + offset; };

    /* listing 0x19806E95..0x19806ED8: the locals are cleared */
    Dword(0x20) = 0;
    Byte(0x44) = 0;
    Dword(0x48) = 0;
    Dword(0x4C) = 0;
    Dword(0x50) = 0;
    Byte(0x34) = 0;
    Dword(0x38) = 0;
    Dword(0x3C) = 0;
    Dword(0x40) = 0;
    Byte(0x24) = 0;
    Dword(0x28) = 0;
    Dword(0x2C) = 0;
    Dword(0x30) = 0;
    Dword(0x18) = 0;

    /* listing 0x19806EE4..0x19806EFA: the owned object of the previous run is deleted (deleting destructor with flags 1) */
    if (ownedObject54 != nullptr) {
        reinterpret_cast<void *(CC_THISCALL *)(void *, uint32_t)>(VFUNC(ownedObject54, 0))(ownedObject54, 1);
        ownedObject54 = nullptr;
    }

    EcoSectorStorage *const storage = this->storage;

    /* listing 0x19806EFD..0x19806F1D: the product id of key2C and the kind */
    valueAt50 = S4R_EcoProductionTable_FindProductIdBySearchKey(static_cast<int32_t>(key2C), storage->kind);

    /* listing 0x19806F1D..0x19806F3D: the cell list at +0x24 (kind byte, begin +0x28, end +0x2C, capacity +0x30) is cleared
     * with 0x19805180 and then filled by CollectCellsAroundKind2 with valueAt50 */
    reinterpret_cast<VectorEraseRangeFn>(kVectorEraseRangeAddress)(
        Address(0x24), reinterpret_cast<int32_t *>(static_cast<uintptr_t>(Dword(0x28))),
        reinterpret_cast<int32_t *>(static_cast<uintptr_t>(Dword(0x2C))));
    Dword(0x2C) = Dword(0x28);
    storage->CollectCellsAroundKind2(valueAt50, reinterpret_cast<EcoPackedCellVector *>(Address(0x24)));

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
        void *evaluator = storage->parent->evaluatorObject;
        this->vectorBegin34 = reinterpret_cast<Entry *>(
            reinterpret_cast<EvaluatorSlotFortyFiveFn>(VFUNC(evaluator, 45))(evaluator, key, Address(0x44)));

        /* listing 0x19807173..0x198071A2: the owned object of +0x54 */
        void *ownedBlock = EconomyNew(kOwnedRecordAllocationSize);
        Dword(0x20) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ownedBlock));
        ownedObject54 = ownedBlock != nullptr
                            ? static_cast<EcoAllocatedRecord *>(ownedBlock)->Construct(kOwnedRecordTypeValue)
                            : nullptr;

        /* listing 0x198071A2..0x19807326 and 0x198071A8..0x19807321: the loop over vector A (12-byte entries at +0x48, +0x4C) */
        Dword(0x14) = 0;
        uint32_t offsetInA = 0;
        for (;;) {
            if (Dword(0x48) == 0)
                break;
            const int32_t countA = static_cast<int32_t>(Dword(0x4C) - Dword(0x48)) / 12;
            if (Dword(0x14) >= static_cast<uint32_t>(countA))
                break;

            Entry *entry = reinterpret_cast<Entry *>(static_cast<uintptr_t>(Dword(0x48)) + offsetInA);
            const int32_t entryValue = entry->valueAt04;
            const int32_t entryX = entry->xAt06;
            const int32_t entryY = entry->yAt08;
            const uint32_t packedPoint = (static_cast<uint32_t>(entryY) << 16) + static_cast<uint32_t>(entryX);

            /* the temporary at -0x10: its kind byte (cl = the byte at +0x24), and the value at +0x1C (the listing's [esp + 0x2C]) */
            Byte(-0x10) = Byte(0x24);
            Dword(0x1C) = static_cast<uint32_t>(entryValue);

            /* the temporary's buffer is a copy of the cell list [+0x28, +0x2C) as dwords; its count is clamped at zero */
            const uint32_t cellBegin = Dword(0x28);
            int32_t cellDwordCount = 0;
            if (cellBegin != 0) {
                cellDwordCount = static_cast<int32_t>(Dword(0x2C) - cellBegin) >> 2;
                if (cellDwordCount < 0)
                    cellDwordCount = 0;
            }
            void *temporaryBuffer = EconomyNew(static_cast<uint32_t>(cellDwordCount) * 4u);
            Dword(-0xC) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(temporaryBuffer));

            /* the copy: from the cell begin to the cell end (read again here, as the listing does) */
            const uint32_t cellEnd = Dword(0x2C);
            const uint32_t cellBeginNow = Dword(0x28);
            Dword(0x20) = cellEnd;
            uint32_t writePointer = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(temporaryBuffer));
            for (uint32_t readPointer = cellBeginNow; readPointer != cellEnd; readPointer += 4) {
                if (writePointer != 0)
                    *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(writePointer)) =
                        *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(readPointer));
                writePointer += 4;
            }
            Dword(-0x8) = writePointer;
            Dword(-0x4) = writePointer;

            /* the weighted sum over the temporary (the callee frees its buffer; the listing passes the four words) */
            const uint32_t sumWeights = S4R_EcoWeightedMatches_Sum(
                static_cast<int32_t>(this->key2C), static_cast<int32_t>(packedPoint), Dword(-0x10),
                reinterpret_cast<int32_t *>(static_cast<uintptr_t>(Dword(-0xC))),
                reinterpret_cast<int32_t *>(static_cast<uintptr_t>(Dword(-0x8))), Dword(-0x4));

            /* listing 0x19807275..0x198072BB: for keys 0x70 and 0x60 the value is forwarded to the kind 6 record */
            uint32_t remaining = Dword(0x1C);
            const int32_t keyNow = static_cast<int32_t>(this->key2C);
            if (keyNow == 0x70 || keyNow == 0x60) {
                const int32_t entryXNow = entry->xAt06;
                const int32_t entryYNow = entry->yAt08;
                const uint8_t forwarded = static_cast<uint8_t>(storage->ForwardToKind6Record(entryXNow, entryYNow));
                if (forwarded != 0) {
                    void *evaluatorNow = storage->parent->evaluatorObject;
                    remaining = static_cast<uint32_t>(reinterpret_cast<EvaluatorSlotFortyFourFn>(VFUNC(evaluatorNow, 44))(
                        evaluatorNow, keyNow, entryXNow, entryYNow));
                }
            }

            /* listing 0x198072BF..0x1980730F: the remaining amount, and a rate record for a positive remainder */
            const int32_t remainingValue = static_cast<int32_t>(remaining) - static_cast<int32_t>(sumWeights);
            Dword(0x1C) = static_cast<uint32_t>(remainingValue);
            if (remainingValue > 0) {
                void *rateBlock = EconomyNew(kRateRecordAllocationSize);
                Dword(0x20) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(rateBlock));
                EcoRateRecord *rateRecord = nullptr;
                if (rateBlock != nullptr) {
                    rateRecord = static_cast<EcoRateRecord *>(rateBlock)->Construct(entryX, entryY, entryValue);
                }
                static_cast<EcoAllocatedRecord *>(ownedObject54)->InsertByScore(reinterpret_cast<EcoListNode *>(rateRecord));
                Dword(0x18) += static_cast<uint32_t>(remainingValue);
            }

            /* listing 0x19807313..0x19807321: the next entry */
            Dword(0x14) += 1;
            offsetInA += 0xC;
        }

        /* listing 0x19807326..0x1980734C: vector A is cleared (end = begin) */
        Dword(0x4C) = Dword(0x48);
    } else {
        /* listing 0x19807355..0x198074C0: the else branch */
        uint32_t valueForSlot = 1;
        if (key != -4)
            valueForSlot = Dword(0x20);
        if (key == -3)
            valueForSlot = 5;
        if (key == -2)
            valueForSlot = 6;
        if (key == -6)
            valueForSlot = 2;

        CallPhaseTimerStart();
        void *evaluator = storage->parent->evaluatorObject;
        this->vectorBegin34 = reinterpret_cast<Entry *>(reinterpret_cast<EvaluatorSlotSixtyTwoFn>(VFUNC(evaluator, 62))(
            evaluator, static_cast<int32_t>(valueForSlot), Address(0x34)));
        CallPhaseTimerSample();

        void *ownedBlock = EconomyNew(kOwnedRecordAllocationSize);
        Dword(0x20) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ownedBlock));
        ownedObject54 = ownedBlock != nullptr
                            ? static_cast<EcoAllocatedRecord *>(ownedBlock)->Construct(kOwnedRecordTypeValue)
                            : nullptr;
        CallPhaseTimerStart();

        /* listing 0x198073F4..0x1980747A: the loop over vector W (12-byte entries at +0x38, +0x3C); it is entered only when W has
         * entries, and nothing before it writes W */
        Dword(0x14) = 0;
        uint32_t offsetInW = 0;
        for (;;) {
            if (Dword(0x38) == 0)
                break;
            const int32_t countW = static_cast<int32_t>(Dword(0x3C) - Dword(0x38)) / 12;
            if (Dword(0x14) >= static_cast<uint32_t>(countW))
                break;

            Entry *entry = reinterpret_cast<Entry *>(static_cast<uintptr_t>(Dword(0x38)) + offsetInW);
            if (entry->valueAt04 > 0) {
                void *rateBlock = EconomyNew(kRateRecordAllocationSize);
                Dword(0x20) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(rateBlock));
                EcoRateRecord *rateRecord = nullptr;
                if (rateBlock != nullptr) {
                    rateRecord = static_cast<EcoRateRecord *>(rateBlock)->Construct(entry->xAt06, entry->yAt08, entry->valueAt04);
                }
                static_cast<EcoAllocatedRecord *>(ownedObject54)->InsertByScore(reinterpret_cast<EcoListNode *>(rateRecord));
            }
            Dword(0x14) += 1;
            offsetInW += 0xC;
        }

        /* listing 0x1980747F..0x198074B2: the copy loop of W is skipped (its end is its begin); the no-op stub 0x19807E50 is not
         * called; the end of W is written from its begin and the timer is sampled */
        Dword(0x3C) = Dword(0x38);
        CallPhaseTimerSample();
    }

    /* listing 0x198074C0..0x198074C8: the node list of the owned object is renumbered */
    EcoAllocatedRecord *ownedRecord = static_cast<EcoAllocatedRecord *>(ownedObject54);
    S4R_EcoNodeList_RenumberNodes(reinterpret_cast<EcoNodeList *>(ownedRecord->ownedBlock));

    /* listing 0x198074C2..0x198074E9: the cell list is cleared (end = begin) */
    Dword(0x2C) = Dword(0x28);

    /* listing 0x198074E9..0x19807510: the flag at +0x5C follows the count of the first set */
    if (valueAt20 == 0) {
        if (static_cast<int32_t>(Dword(0x18)) >= this->modeAt30) {
            flagAt5C = 0;
        } else if (flagAt5C == 0) {
            flagAt5C = 1;
        }
    }

    /* listing 0x19807510..0x1980754D: the cell list, the temporary of the else branch and vector A's buffer are freed */
    EconomyDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(Dword(0x28))));
    const uint32_t savedWBuffer = Dword(0x38); /* [esp + 0x3C] with one argument still pushed */
    Dword(0x2C) = 0;
    Dword(0x30) = 0;
    EconomyDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(savedWBuffer)));
    const uint32_t savedABuffer = Dword(0x48); /* [esp + 0x50] with two arguments still pushed */
    Dword(0x38) = 0;
    Dword(0x3C) = 0;
    Dword(0x40) = 0;
    EconomyDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(savedABuffer)));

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
