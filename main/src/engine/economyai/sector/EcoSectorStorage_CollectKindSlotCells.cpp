/*
 * EcoSectorStorage_CollectKindSlotCells.cpp - 0x1980CF90 of EconomyAI.dll (EcoSectorStorage::CollectKindSlotCells, a name
 * guess). A transliteration of the listing: the locals of the listing live in a byte frame, so every [esp + n] of the listing
 * is frame[n - kFrameBias], n being the offset from the frame base (esp after the four register pushes). Calls outside this
 * function are made to their original addresses through the aliases below. The exception frame of the listing is not
 * reproduced; the slot array is constructed and destroyed by the runtime helpers 0x19814934 and 0x19814840 as in the listing.
 *
 * Frame layout (listing offsets):
 *   0x54 + k * 0x204   slot k, k = 0..6 (constructed by 0x198078D0, destroyed by 0x19807AA0)
 *   slot + 0x1E0       a vector of 16-byte entries: begin (+0x1E4), end (+0x1E8), capacity end (+0x1EC)
 *   slot + 0x1F4       the slot's key (EcoKindSlotTable::FindSlotIndex compares it)
 *   slot + 0x1F8       the pair index of the slot (7 when none)
 *   slot + 0x1FC       an accumulated weight (x), slot + 0x200 a second one (y)
 *   0x24               the local output vector: begin (+0x28), end (+0x2C), capacity end (+0x30)
 *   0x34, 0x44         16-byte entries built for an append
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/sector/EcoCellEntryVector.hpp"
#include "engine/economyai/records/EcoKindSlotTable.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* 0x19814934 (stdcall, five arguments: the first slot, its size, the count, the constructor, the destructor; ret 0x14): the
 * exception-safe constructor of an array; each constructor is called with the element as its this */
using SlotArrayConstructFn = void(CC_STDCALL *)(void *first, uint32_t size, int32_t count, void(CC_THISCALL *constructor)(void *),
                                                void(CC_THISCALL *destructor)(void *));

/* 0x19814840 (stdcall, four arguments: the first slot, its size, the count, the destructor; ret 0x10): destroys the array in
 * reverse order */
using SlotArrayDestroyFn = void(CC_STDCALL *)(void *first, uint32_t size, int32_t count, void(CC_THISCALL *destructor)(void *));

/* 0x19806930 (thiscall, the record as this, no arguments; ret 0; returns eax): a weight of the record (meaning not known) */
using RecordWeightFn = uint32_t(CC_THISCALL *)(void *record);

/* 0x19809C30 (thiscall on the economy object, three arguments: first, second, third; ret 0xC; returns eax): a classification
 * (meaning not known) */
using EconomyClassifyFn = int32_t(CC_THISCALL *)(void *economyObject, int32_t first, int32_t second, int32_t third);

/* 0x1980D700 (thiscall on the storage object, four arguments: sector, zero, third, fourth; ret 0x10; returns a count) */
using SlotCountFn = int32_t(CC_THISCALL *)(void *self, uint8_t *sector, uint32_t zero, uint32_t third, uint32_t *fourth);

/* 0x19810CD0 (cdecl, three arguments: first, last, destination; returns the destination; copies 16-byte entries) */
using CopyEntriesFn = uint8_t *(CC_CDECL *)(uint8_t *first, uint8_t *last, uint8_t *destination);

/* 0x19810170 (thiscall on a vector, two arguments: first, last; ret 8): does nothing (a stub) */
using VectorNoOpFn = void(CC_THISCALL *)(void *vector, uint8_t *first, uint8_t *last);

/* 0x19810390 (thiscall on a vector of 16-byte entries, three arguments: position, count, value; ret 0xC): inserts count copies
 * of the value at the position */
using VectorInsertEntriesFn = void(CC_THISCALL *)(void *vector, uint8_t *position, uint32_t count, const void *value);

/* frame[listingOffset - kFrameBias] is the listing's [esp + listingOffset] */
constexpr uint32_t kFrameBias = 0x10;
constexpr uint32_t kFrameBytes = 0xE60;

constexpr uint32_t kSlotArray = 0x54;
constexpr uint32_t kSlotStride = 0x204;
constexpr uint32_t kSlotCount = 7;
constexpr uint32_t kSlotVector = 0x1E0;
constexpr uint32_t kSlotVectorBegin = 0x1E4;
constexpr uint32_t kSlotVectorEnd = 0x1E8;
constexpr uint32_t kSlotKey = 0x1F4;
constexpr uint32_t kSlotPairIndex = 0x1F8;
constexpr uint32_t kSlotX = 0x1FC;
constexpr uint32_t kSlotY = 0x200;
constexpr uint32_t kNoPairIndex = 7;
constexpr uint32_t kEntrySize = 0x10;

constexpr uint32_t kOutBegin = 0x28;
constexpr uint32_t kOutEnd = 0x2C;
constexpr uint32_t kOutVector = 0x24;
constexpr uint32_t kAverageEntry = 0x34;
constexpr uint32_t kRecordEntry = 0x44;
constexpr uint32_t kLastSlotCount = 0x18;
constexpr uint32_t kRestartFlag = 0x16;
constexpr uint32_t kChangedFlag = 0x17;

/* The tables of the DLL (their meaning is not known): the index of (key, kind), the limit of a row, the value of a row. */
constexpr uint32_t kTableOfRows = 0x1981963C;
constexpr uint32_t kTableLimits = 0x198182D0;
constexpr uint32_t kTableValuesEven = 0x198182E0;
constexpr uint32_t kTableValuesOdd = 0x198182E4;

constexpr uint32_t kSlotConstructorAddress = 0x198078D0;
constexpr uint32_t kSlotDestructorAddress = 0x19807AA0;

/* The weighted sums of a list of 16-byte entries: the packed points (low 16 bits x, high 16 bits y) of the entries. */
struct PointSums {
    int32_t sumX;
    int32_t sumY;
    int32_t count;
};

} /* namespace */

/* 0x1980CF90 (thiscall, four arguments: key, cells (the output vector of 16-byte entries), arg3, arg4 (a pointer that is set to
 * 0); ret 0x10; bool in al). The first argument is the key of the first slot; arg3 and arg4 are passed to 0x1980D700. */
bool EcoSectorStorage::CollectKindSlotCells(int32_t key, EcoCellEntryVector *cells, uint32_t arg3, uint32_t *arg4)
{
    alignas(8) uint8_t frame[kFrameBytes];
    auto Word = [&frame](uint32_t listingOffset) -> uint32_t & {
        return *reinterpret_cast<uint32_t *>(frame + (listingOffset - kFrameBias));
    };
    auto Byte = [&frame](uint32_t listingOffset) -> uint8_t & { return frame[listingOffset - kFrameBias]; };

    /* the slot array is constructed first (listing 0x1980CFA5..0x1980CFCB) */
    reinterpret_cast<SlotArrayConstructFn>(0x19814934u)(&Byte(kSlotArray), kSlotStride, static_cast<int32_t>(kSlotCount),
                                                        reinterpret_cast<void(CC_THISCALL *)(void *)>(kSlotConstructorAddress),
                                                        reinterpret_cast<void(CC_THISCALL *)(void *)>(kSlotDestructorAddress));

    *arg4 = 0;
    Word(kOutBegin) = 0;
    Word(kOutEnd) = 0;
    Word(kOutVector + 0x0C) = 0;
    ClearKind2Flags();

    /* slot 0: its key is the argument; its weights are zero and its pair index is 7 */
    Word(kSlotArray + kSlotKey) = static_cast<uint32_t>(key);
    Word(kSlotArray + kSlotX) = 0;
    Word(kSlotArray + kSlotY) = 0;
    Word(kSlotArray + kSlotPairIndex) = kNoPairIndex;

    /* cells: its end becomes its begin (listing 0x1980D01A..0x1980D052) */
    uint8_t *cellsBegin = cells->begin;
    uint8_t *cellsEnd = cells->end;
    uint8_t *copyDestination = reinterpret_cast<CopyEntriesFn>(0x19810CD0u)(cellsEnd, cellsEnd, cellsBegin);
    reinterpret_cast<VectorNoOpFn>(0x19810170u)(cells, copyDestination, cellsEnd);
    cells->end = copyDestination;

    /* slots 1 to 6 (listing 0x1980D063..0x1980D137) */
    for (uint32_t slotIndex = 1; slotIndex < kSlotCount; ++slotIndex) {
        const uint32_t slotOffset = kSlotArray + slotIndex * kSlotStride;
        const uint32_t earlierSlot = (slotIndex - 1) / 2;
        const uint32_t parity = (slotIndex - 1) & 1;
        const uint32_t kind = static_cast<uint32_t>(this->kind);
        const uint32_t earlierKey = Word(kSlotArray + earlierSlot * kSlotStride + kSlotKey);
        const uint32_t tableIndex = earlierKey + 83u * kind;
        const uint32_t tableRow = GAME_VAR(uint32_t, kTableOfRows + tableIndex * 4u) * 15u;
        const uint32_t valueTable = (parity == 0) ? kTableValuesEven : kTableValuesOdd;
        const int32_t tableValue = GAME_VAR(int32_t, valueTable + tableRow * 4u);

        int32_t classified = reinterpret_cast<EconomyClassifyFn>(0x19809C30u)(
            reinterpret_cast<void *>(static_cast<uintptr_t>(this->parentSecondDword)), tableValue, 0, static_cast<int32_t>(kind));
        if (classified == 5)
            classified = 0;
        Word(slotOffset + kSlotKey) = static_cast<uint32_t>(classified);

        const uint32_t foundIndex = EcoKindSlotTable::FindSlotIndex(&Byte(kSlotArray), static_cast<uint32_t>(classified));
        Word(slotOffset + kSlotPairIndex) = kNoPairIndex;
        if (slotIndex != foundIndex) {
            Word(slotOffset + kSlotPairIndex) = foundIndex;
            Word(kSlotArray + foundIndex * kSlotStride + kSlotPairIndex) = slotIndex;
        }
        Word(slotOffset + kSlotY) = 0;
        Word(slotOffset + kSlotX) = 0;

        /* the slot's vector is cleared the same way as cells */
        uint8_t *slotBegin = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(slotOffset + kSlotVectorBegin)));
        uint8_t *slotEnd = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(slotOffset + kSlotVectorEnd)));
        uint8_t *slotDestination = reinterpret_cast<CopyEntriesFn>(0x19810CD0u)(slotEnd, slotEnd, slotBegin);
        reinterpret_cast<VectorNoOpFn>(0x19810170u)(&Word(slotOffset + kSlotVector), slotDestination, slotEnd);
        Word(slotOffset + kSlotVectorEnd) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(slotDestination));
    }

    /* listing 0x1980D353..0x1980D621: an empty output ends the call with al = 0 (false), whatever the argument vector holds */
    bool emptyOutput = false;
    /* the scan of the records; kRestartFlag repeats it from the start (listing 0x1980D13D) */
    for (;;) {
        Byte(kRestartFlag) = 0;

        do {
            /* listing 0x1980D142: the records of the list from its head */
            Byte(kChangedFlag) = 0;
            for (EcoListNode *node = records->First(); node != nullptr; node = node->next) {
                EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(node);
                if (record->subKind == EcoSectorRecord::kExcludedSubKind)
                    continue;
                if (record->kind != 2)
                    continue;
                if (record->isCollected != 0)
                    continue;

                const uint32_t recordSlot = EcoKindSlotTable::FindSlotIndex(&Byte(kSlotArray),
                                                                            static_cast<uint32_t>(record->key54));
                if (recordSlot == kNoPairIndex)
                    continue;

                /* the nearest entry of the output vector within the limit (listing 0x1980D190..0x1980D26E): addRecord when one
                 * is within the limit, or when the output is empty; otherwise the record is skipped */
                bool addRecord = false;
                {
                    uint8_t *outBegin = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(kOutBegin)));
                    uint32_t entryIndex = 0;
                    uint32_t entryPointer = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(outBegin)) + 0xCu;
                    bool exhausted = true;
                    for (;;) {
                        if (outBegin == nullptr) {
                            exhausted = false;
                            addRecord = true;
                            break;
                        }
                        const uint32_t entryCount = static_cast<uint32_t>(
                            (static_cast<int32_t>(Word(kOutEnd) - static_cast<uint32_t>(reinterpret_cast<uintptr_t>(outBegin)))) >> 4);
                        if (entryIndex >= entryCount)
                            break;

                        const uint32_t kind = static_cast<uint32_t>(this->kind);
                        const uint32_t tableIndex = Word(kSlotArray + kSlotKey) + 83u * kind;
                        const uint32_t tableRow = GAME_VAR(uint32_t, kTableOfRows + tableIndex * 4u) * 15u;
                        const int32_t limit = GAME_VAR(int32_t, kTableLimits + tableRow * 4u);

                        const uint32_t entryPacked = GAME_VAR(uint32_t, entryPointer);
                        const int32_t entryX = static_cast<int32_t>(entryPacked & 0xFFFFu);
                        const int32_t entryY = static_cast<int32_t>(entryPacked) >> 16;
                        const uint32_t recordPacked = record->packedPoint44;
                        const int32_t recordX = static_cast<int32_t>(recordPacked & 0xFFFFu);
                        const int32_t recordY = static_cast<int32_t>(recordPacked) >> 16;
                        const int32_t deltaX = recordX - entryX;
                        const int32_t deltaY = recordY - entryY;
                        const int32_t absoluteX = deltaX < 0 ? -deltaX : deltaX;
                        const int32_t absoluteY = deltaY < 0 ? -deltaY : deltaY;
                        /* the Manhattan sum when the signs of the two differences differ, else the larger of the two */
                        const int32_t distance = ((deltaX ^ deltaY) < 0)  ? absoluteX + absoluteY
                                                 : (absoluteX < absoluteY) ? absoluteY
                                                                            : absoluteX;
                        if (distance < limit) {
                            exhausted = false;
                            addRecord = true;
                            break;
                        }
                        ++entryIndex;
                        entryPointer += 0x10u;
                    }
                    if (exhausted) {
                        /* the scan ran out: a non-empty output sets the restart flag and skips the record */
                        if (outBegin == nullptr) {
                            addRecord = true;
                        } else if (Word(kOutEnd) - static_cast<uint32_t>(reinterpret_cast<uintptr_t>(outBegin)) < kEntrySize) {
                            addRecord = true;
                        } else {
                            Byte(kRestartFlag) = 1;
                            addRecord = false;
                        }
                    }
                }
                if (!addRecord)
                    continue;

                /* listing 0x1980D272..0x1980D337: the record joins the output and the two slots of its key pair */
                Word(kRecordEntry + 0x0) = static_cast<uint32_t>(record->key2C);
                Word(kRecordEntry + 0x4) = static_cast<uint32_t>(record->key30);
                Word(kRecordEntry + 0x8) = static_cast<uint32_t>(record->key54);
                Word(kRecordEntry + 0xC) = record->packedPoint44;
                reinterpret_cast<VectorInsertEntriesFn>(0x19810390u)(&Word(kOutVector),
                                                                     reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(kOutEnd))),
                                                                     1u, &Byte(kRecordEntry));

                record->isCollected = 1;
                const uint32_t slotA = recordSlot * kSlotStride;
                const uint32_t weightA = reinterpret_cast<RecordWeightFn>(0x19806930u)(record);
                Word(kSlotArray + slotA + kSlotX) += weightA;
                const uint32_t pairM = Word(kSlotArray + slotA + kSlotPairIndex);
                if (pairM != kNoPairIndex) {
                    const uint32_t slotM = pairM * kSlotStride;
                    const uint32_t weightM = reinterpret_cast<RecordWeightFn>(0x19806930u)(record);
                    Word(kSlotArray + slotM + kSlotX) += weightM;
                    reinterpret_cast<VectorInsertEntriesFn>(0x19810390u)(
                        &Word(kSlotArray + slotM + kSlotVector),
                        reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(kSlotArray + slotM + kSlotVectorEnd))), 1u,
                        &Byte(kRecordEntry));
                }
                reinterpret_cast<VectorInsertEntriesFn>(0x19810390u)(
                    &Word(kSlotArray + slotA + kSlotVector),
                    reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(kSlotArray + slotA + kSlotVectorEnd))), 1u,
                    &Byte(kRecordEntry));
                Byte(kChangedFlag) = 1;
            }
        } while (Byte(kChangedFlag) != 0);

        /* listing 0x1980D353: nothing to do when the output is empty or holds less than one entry */
        uint8_t *outBegin = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(kOutBegin)));
        if (outBegin == nullptr ||
            ((static_cast<uint32_t>(Word(kOutEnd)) - static_cast<uint32_t>(reinterpret_cast<uintptr_t>(outBegin))) & 0xFFFFFFF0u) == 0) {
            emptyOutput = true;
            break;
        }

        /* listing 0x1980D373..0x1980D5A1: the slot count of the output, then the average over slot pairs or the output */
        const int32_t slotCount = reinterpret_cast<SlotCountFn>(0x1980D700u)(this, &Byte(kSlotArray), 0, arg3, arg4);
        Word(kLastSlotCount) = static_cast<uint32_t>(slotCount);

        PointSums sums{0, 0, 0};
        const auto accumulate = [&](uint32_t slotOffset) {
            uint8_t *begin = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(slotOffset + kSlotVectorBegin)));
            if (begin == nullptr)
                return;
            const int32_t entryCount = (static_cast<int32_t>(Word(slotOffset + kSlotVectorEnd) -
                                                             static_cast<uint32_t>(reinterpret_cast<uintptr_t>(begin)))) >>
                                       4;
            for (int32_t entry = 0; entry < entryCount; ++entry) {
                const uint32_t packed = GAME_VAR(uint32_t, reinterpret_cast<uintptr_t>(begin) + entry * 16u + 0xCu);
                sums.sumX += static_cast<int32_t>(packed & 0xFFFFu);
                sums.sumY += static_cast<int32_t>(packed) >> 16;
                sums.count += 1;
            }
        };
        if (slotCount == 0) {
            accumulate(kSlotArray + 1 * kSlotStride);
            accumulate(kSlotArray + 2 * kSlotStride);
        } else {
            const uint32_t pairSlot = static_cast<uint32_t>((slotCount - 1) / 2);
            accumulate(kSlotArray + pairSlot * kSlotStride);
        }

        bool haveAverage = false;
        uint32_t averagePacked = 0;
        if (sums.count > 0) {
            const int32_t averageY = sums.sumY / sums.count;
            const int32_t averageX = sums.sumX / sums.count;
            averagePacked = (static_cast<uint32_t>(averageY) << 16) + static_cast<uint32_t>(averageX);
            Word(kAverageEntry + 0x0) = 0;
            Word(kAverageEntry + 0x4) = 3;
            haveAverage = true;
        }

        if (!haveAverage) {
            /* listing 0x1980D4FA: the average of the output entries */
            outBegin = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(kOutBegin)));
            if (outBegin != nullptr) {
                const int32_t outputCount = (static_cast<int32_t>(Word(kOutEnd) - static_cast<uint32_t>(reinterpret_cast<uintptr_t>(outBegin)))) >> 4;
                if (outputCount != 0) {
                    PointSums outputSums{0, 0, 0};
                    for (int32_t entry = 0; entry < outputCount; ++entry) {
                        const uint32_t packed = GAME_VAR(uint32_t, reinterpret_cast<uintptr_t>(outBegin) + entry * 16u + 0xCu);
                        outputSums.sumX += static_cast<int32_t>(packed & 0xFFFFu);
                        outputSums.sumY += static_cast<int32_t>(packed) >> 16;
                        outputSums.count += 1;
                    }
                    const int32_t averageY = outputSums.sumY / outputSums.count;
                    const int32_t averageX = outputSums.sumX / outputSums.count;
                    averagePacked = (static_cast<uint32_t>(averageY) << 16) + static_cast<uint32_t>(averageX);
                    Word(kAverageEntry + 0x0) = GAME_VAR(uint32_t, reinterpret_cast<uintptr_t>(outBegin));
                    Word(kAverageEntry + 0x4) = GAME_VAR(uint32_t, reinterpret_cast<uintptr_t>(outBegin) + 4u);
                    haveAverage = true;
                }
            }
        }

        if (haveAverage) {
            /* listing 0x1980D575..0x1980D5A1: the average entry joins the argument vector, with the key of slot slotCount */
            Word(kAverageEntry + 0x8) = Word(kSlotArray + static_cast<uint32_t>(slotCount) * kSlotStride + kSlotKey);
            Word(kAverageEntry + 0xC) = averagePacked;
            reinterpret_cast<VectorInsertEntriesFn>(0x19810390u)(
                cells, cells->end, 1u, &Byte(kAverageEntry));
        }

        /* listing 0x1980D5A6..0x1980D5E8: every slot's vector is cleared and its weights are zeroed */
        for (uint32_t slotIndex = 0; slotIndex < kSlotCount; ++slotIndex) {
            const uint32_t slotOffset = kSlotArray + slotIndex * kSlotStride;
            Word(slotOffset + kSlotVectorEnd) = Word(slotOffset + kSlotVectorBegin);
            Word(slotOffset + kSlotX) = 0;
            Word(slotOffset + kSlotY) = 0;
        }

        /* listing 0x1980D608..0x1980D61C: the output is cleared; a set restart flag repeats the whole scan */
        Word(kOutEnd) = Word(kOutBegin);
        if (Byte(kRestartFlag) == 0)
            break;
    }

    /* listing 0x1980D65B: the output buffer is freed, the slot array is destroyed (0x19814840, destructor 0x19807AA0), and the
     * result is whether the argument vector holds entries */
    uint8_t *outputBuffer = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(Word(kOutBegin)));
    if (outputBuffer != nullptr)
        EconomyDelete(outputBuffer);
    reinterpret_cast<SlotArrayDestroyFn>(0x19814840u)(&Byte(kSlotArray), kSlotStride, static_cast<int32_t>(kSlotCount),
                                                      reinterpret_cast<void(CC_THISCALL *)(void *)>(kSlotDestructorAddress));

    uint8_t *argumentBegin = cells->begin;
    const int32_t argumentCount = (argumentBegin == nullptr) ? 0 : (static_cast<int32_t>(cells->end - argumentBegin) >> 4);
    return !emptyOutput && argumentCount > 0;
}

/* hook thunk for 0x1980CF90: thiscall, four arguments, ret 0x10, bool in al */
bool CC_THISCALL S4R_EcoSectorStorage_CollectKindSlotCells(EcoSectorStorage *self, int32_t key, EcoCellEntryVector *cells,
                                                           uint32_t arg3, uint32_t *arg4)
{
    const bool result = self->CollectKindSlotCells(key, cells, arg3, arg4);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
