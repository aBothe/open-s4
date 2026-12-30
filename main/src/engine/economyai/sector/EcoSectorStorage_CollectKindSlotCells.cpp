/*
 * EcoSectorStorage_CollectKindSlotCells.cpp - 0x1980CF90 of EconomyAI.dll (EcoSectorStorage::CollectKindSlotCells, a name
 * guess). It follows the listing: the seven 0x204-byte slots are EcoKindSlot objects, the output list and the appended
 * entries are EcoCellEntry. The
 * exception frame of the listing is not reproduced; the slot array is a C++ array (constructed forward, destroyed in
 * reverse, as the runtime helpers 0x19814934 and 0x19814840 do).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoCellEntry.hpp"
#include "engine/economyai/sector/EcoKindSlot.hpp"
#include "engine/economyai/records/EcoKindSlotTable.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStorageScoring.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"

namespace engine::economyai {

namespace {

constexpr uint32_t kSlotCount = 7;
constexpr uint32_t kNoPairIndex = 7;

/* The weighted sums of a list of 16-byte entries: the packed points (low 16 bits x, high 16 bits y) of the entries. */
struct PointSums {
    int32_t sumX;
    int32_t sumY;
    int32_t count;
};

} /* namespace */

/* 0x1980CF90 (thiscall, four arguments: key, cells (the output vector of 16-byte entries), arg3, arg4 (a pointer that is set to
 * 0); ret 0x10; bool in al). The first argument is the key of the first slot; arg3 and arg4 are passed to EcoStorageScoring::ChooseSlot (0x1980D700). */
bool EcoSectorStorage::CollectKindSlotCells(int32_t key, msvc6::Vector<EcoCellEntry> *cells, uint32_t arg3, uint32_t *arg4)
{
    /* the locals of the listing: the slot array at [esp + 0x54] and the output list at [esp + 0x24] */
    EcoKindSlot slots[kSlotCount];
    msvc6::Vector<EcoCellEntry> output;
    output.alloc = 0; /* the listing takes this byte from the stack; nothing reads it */

    *arg4 = 0;
    output.first = nullptr;
    output.last = nullptr;
    output.end = nullptr;
    ClearKind2Flags();

    /* slot 0: its key is the argument; its weights are zero and its pair index is 7 */
    slots[0].key = static_cast<uint32_t>(key);
    slots[0].weightX = 0;
    slots[0].weightY = 0;
    slots[0].pairIndex = kNoPairIndex;

    /* cells: its end becomes its begin (listing 0x1980D01A..0x1980D052) */
    cells->last = cells->first;

    /* slots 1 to 6 (listing 0x1980D063..0x1980D137) */
    for (uint32_t slotIndex = 1; slotIndex < kSlotCount; ++slotIndex) {
        EcoKindSlot &slot = slots[slotIndex];
        const uint32_t earlierSlot = (slotIndex - 1) / 2;
        const uint32_t parity = (slotIndex - 1) & 1;
        const uint32_t kind = static_cast<uint32_t>(this->kind);
        const uint32_t earlierKey = slots[earlierSlot].key;
        const uint32_t tableIndex = earlierKey + 83u * kind;
        const EcoProductionRecord &production = EcoProductionTable::Record(EcoProductionTable::RowIndexTable()[tableIndex]);
        const int32_t tableValue = (parity == 0) ? production.unknown18 : production.unknown1C;

        int32_t classified = EcoProductionTable::FindNthProductIdByMatchKey(tableValue, 0, static_cast<int32_t>(kind));
        if (classified == 5)
            classified = 0;
        slot.key = static_cast<uint32_t>(classified);

        const uint32_t foundIndex = EcoKindSlotTable::FindSlotIndex(slots, static_cast<uint32_t>(classified));
        slot.pairIndex = kNoPairIndex;
        if (slotIndex != foundIndex) {
            slot.pairIndex = foundIndex;
            slots[foundIndex].pairIndex = slotIndex;
        }
        slot.weightY = 0;
        slot.weightX = 0;

        /* the slot's vector is cleared the same way as cells */
        slot.entries.last = slot.entries.first;
    }

    /* listing 0x1980D353..0x1980D621: an empty output ends the call with al = 0 (false), whatever the argument vector holds */
    bool emptyOutput = false;
    /* the scan of the records; restart repeats it from the start (listing 0x1980D13D) */
    for (;;) {
        bool restart = false;
        bool changed = false;

        do {
            /* listing 0x1980D142: the records of the list from its head */
            changed = false;
            for (EcoListNode *node = records->First(); node != nullptr; node = node->next) {
                EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(node);
                if (record->subKind == EcoSectorRecord::kExcludedSubKind)
                    continue;
                if (record->kind != 2)
                    continue;
                EcoModeTask *const task = static_cast<EcoModeTask *>(record);
                if (task->isCollected != 0)
                    continue;

                const uint32_t recordSlot = EcoKindSlotTable::FindSlotIndex(slots,
                                                                            static_cast<uint32_t>(task->mode));
                if (recordSlot == kNoPairIndex)
                    continue;

                /* the nearest entry of the output vector within the limit (listing 0x1980D190..0x1980D26E): addRecord when one
                 * is within the limit, or when the output is empty; otherwise the record is skipped */
                bool addRecord = false;
                {
                    const EcoCellEntry *outBegin = output.first;
                    uint32_t entryIndex = 0;
                    bool exhausted = true;
                    for (;;) {
                        if (outBegin == nullptr) {
                            exhausted = false;
                            addRecord = true;
                            break;
                        }
                        const uint32_t entryCount = static_cast<uint32_t>(output.last - outBegin);
                        if (entryIndex >= entryCount)
                            break;

                        const uint32_t kind = static_cast<uint32_t>(this->kind);
                        const uint32_t tableIndex = slots[0].key + 83u * kind;
                        const int32_t limit =
                            EcoProductionTable::Record(EcoProductionTable::RowIndexTable()[tableIndex]).unknown08;

                        const uint32_t entryPacked = outBegin[entryIndex].packedPoint;
                        const int32_t entryX = static_cast<int32_t>(entryPacked & 0xFFFFu);
                        const int32_t entryY = static_cast<int32_t>(entryPacked) >> 16;
                        const uint32_t recordPacked = static_cast<uint32_t>(task->fourthArgument);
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
                    }
                    if (exhausted) {
                        /* the scan ran out: a non-empty output sets the restart flag and skips the record */
                        if (outBegin == nullptr) {
                            addRecord = true;
                        } else if (output.last - outBegin < 1) {
                            addRecord = true;
                        } else {
                            restart = true;
                            addRecord = false;
                        }
                    }
                }
                if (!addRecord)
                    continue;

                /* listing 0x1980D272..0x1980D337: the record joins the output and the two slots of its key pair */
                EcoCellEntry recordEntry;
                recordEntry.key2C = static_cast<uint32_t>(task->firstArgument);
                recordEntry.key30 = static_cast<uint32_t>(task->secondArgument);
                recordEntry.slotKey = static_cast<uint32_t>(task->mode);
                recordEntry.packedPoint = static_cast<uint32_t>(task->fourthArgument);
                output.PushBack(recordEntry);

                task->isCollected = 1;
                EcoKindSlot &slotA = slots[recordSlot];
                const uint32_t weightA = static_cast<uint32_t>(task->StateProductionValue());
                slotA.weightX += weightA;
                const uint32_t pairM = slotA.pairIndex;
                if (pairM != kNoPairIndex) {
                    EcoKindSlot &slotM = slots[pairM];
                    const uint32_t weightM = static_cast<uint32_t>(task->StateProductionValue());
                    slotM.weightX += weightM;
                    slotM.entries.PushBack(recordEntry);
                }
                slotA.entries.PushBack(recordEntry);
                changed = true;
            }
        } while (changed);

        /* listing 0x1980D353: nothing to do when the output is empty or holds less than one entry */
        const EcoCellEntry *outBegin = output.first;
        if (outBegin == nullptr || output.last - outBegin == 0) {
            emptyOutput = true;
            break;
        }

        /* listing 0x1980D373..0x1980D5A1: the slot count of the output, then the average over slot pairs or the output */
        const int32_t slotCount = EcoStorageScoring::ChooseSlot(*this, slots, 0, static_cast<int32_t>(arg3),
                                                                reinterpret_cast<int32_t *>(arg4));

        PointSums sums{0, 0, 0};
        const auto accumulate = [&](const EcoKindSlot &slot) {
            const EcoCellEntry *begin = slot.entries.first;
            if (begin == nullptr)
                return;
            const int32_t entryCount = slot.entries.last - begin;
            for (int32_t entry = 0; entry < entryCount; ++entry) {
                const uint32_t packed = begin[entry].packedPoint;
                sums.sumX += static_cast<int32_t>(packed & 0xFFFFu);
                sums.sumY += static_cast<int32_t>(packed) >> 16;
                sums.count += 1;
            }
        };
        if (slotCount == 0) {
            accumulate(slots[1]);
            accumulate(slots[2]);
        } else {
            const uint32_t pairSlot = static_cast<uint32_t>((slotCount - 1) / 2);
            accumulate(slots[pairSlot]);
        }

        EcoCellEntry average;
        bool haveAverage = false;
        uint32_t averagePacked = 0;
        if (sums.count > 0) {
            const int32_t averageY = sums.sumY / sums.count;
            const int32_t averageX = sums.sumX / sums.count;
            averagePacked = (static_cast<uint32_t>(averageY) << 16) + static_cast<uint32_t>(averageX);
            average.key2C = 0;
            average.key30 = 3;
            haveAverage = true;
        }

        if (!haveAverage) {
            /* listing 0x1980D4FA: the average of the output entries */
            outBegin = output.first;
            if (outBegin != nullptr) {
                const EcoCellEntry *entries = outBegin;
                const int32_t outputCount = output.last - outBegin;
                if (outputCount != 0) {
                    PointSums outputSums{0, 0, 0};
                    for (int32_t entry = 0; entry < outputCount; ++entry) {
                        const uint32_t packed = entries[entry].packedPoint;
                        outputSums.sumX += static_cast<int32_t>(packed & 0xFFFFu);
                        outputSums.sumY += static_cast<int32_t>(packed) >> 16;
                        outputSums.count += 1;
                    }
                    const int32_t averageY = outputSums.sumY / outputSums.count;
                    const int32_t averageX = outputSums.sumX / outputSums.count;
                    averagePacked = (static_cast<uint32_t>(averageY) << 16) + static_cast<uint32_t>(averageX);
                    average.key2C = entries[0].key2C;
                    average.key30 = entries[0].key30;
                    haveAverage = true;
                }
            }
        }

        if (haveAverage) {
            /* listing 0x1980D575..0x1980D5A1: the average entry joins the argument vector, with the key of slot slotCount */
            average.slotKey = slots[slotCount].key;
            average.packedPoint = averagePacked;
            cells->PushBack(average);
        }

        /* listing 0x1980D5A6..0x1980D5E8: every slot's vector is cleared and its weights are zeroed */
        for (uint32_t slotIndex = 0; slotIndex < kSlotCount; ++slotIndex) {
            slots[slotIndex].entries.last = slots[slotIndex].entries.first;
            slots[slotIndex].weightX = 0;
            slots[slotIndex].weightY = 0;
        }

        /* listing 0x1980D608..0x1980D61C: the output is cleared; a set restart flag repeats the whole scan */
        output.last = output.first;
        if (!restart)
            break;
    }

    /* listing 0x1980D65B: the output buffer is freed, the slot array is destroyed (in reverse order, as this return does),
     * and the result is whether the argument vector holds entries */
    if (output.first != nullptr)
        operator delete(output.first);

    const int32_t argumentCount = (cells->first == nullptr) ? 0 : cells->last - cells->first;
    return !emptyOutput && argumentCount > 0;
}

} /* namespace engine::economyai */
