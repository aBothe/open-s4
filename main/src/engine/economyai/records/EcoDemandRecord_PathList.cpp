/*
 * EcoDemandRecord_PathList.cpp - the two functions of EcoDemandRecord (vtable 0x19816220) that work on its path list at +0x4C:
 * ClearPathList (0x19807620) and AdvanceModeAfterPathScan (0x19807830). The path list is an EcoNodeList (count at +0x04).
 * Names are guesses; the thunks keep the calling convention and ret 0 of each original entry.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/records/EcoCounterRecord.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* 0x19807620 (thiscall, ret 0):
 *   esi = this; edi = 0; while (pathList.count > 0) pathList.RemoveAt(0); +0x38 = 0; +0x40 = 0.
 *   The listing leaves the last RemoveAt result in eax; no caller of this entry is known, so it is not returned. */
void EcoDemandRecord::ClearPathList()
{
    while (reinterpret_cast<EcoNodeList *>(pathList)->count > 0)
        reinterpret_cast<EcoNodeList *>(pathList)->RemoveAt(0);
    sixthValue = 0;
    mode = 0;
}

/* 0x19807830 (thiscall, ret 0; returns eax = the new mode):
 *   for (index = 0; index < pathList.count; ++index) pathList.FindByIndex(index); +0x40 = +0x40 + 1; return +0x40. */
int32_t EcoDemandRecord::AdvanceModeAfterPathScan()
{
    for (int32_t index = 0; index < reinterpret_cast<EcoNodeList *>(pathList)->count; ++index)
        reinterpret_cast<EcoNodeList *>(pathList)->FindByIndex(index);
    mode = mode + 1;
    return mode;
}

/* 0x19807650 (thiscall, three arguments; ret 0xC):
 *   if pathList.count > 0: for each index: node = FindByIndex(index); node.+0xC = first; node.+0x10 = second; node.+0x14 = third.
 *   else: record = EconomyNew(0x18); if record != 0 then record.Construct(first, second, third) (0x198077D0) and node = record,
 *         otherwise node = 0; pathList.Append(node) (0x19802C30). */
void EcoDemandRecord::AddPathEntry(int32_t firstValue, int32_t secondValue, int32_t thirdValue)
{
    EcoNodeList *list = reinterpret_cast<EcoNodeList *>(pathList);
    if (list->count > 0) {
        for (int32_t index = 0; index < list->count; ++index) {
            EcoCounterRecord *node = reinterpret_cast<EcoCounterRecord *>(list->FindByIndex(index));
            node->firstValue = firstValue;
            node->secondValue = secondValue;
            node->thirdValue = thirdValue;
        }
        return;
    }

    EcoCounterRecord *node = nullptr;
    void *block = EconomyNew(0x18u);
    if (block != nullptr)
        node = reinterpret_cast<EcoCounterRecord *>(block)->Construct(firstValue, secondValue, thirdValue);
    reinterpret_cast<EcoNodeList *>(pathList)->Append(reinterpret_cast<EcoListNode *>(node));
}

void CC_THISCALL S4R_EcoDemandRecord_AddPathEntry(EcoDemandRecord *self, int32_t firstValue, int32_t secondValue,
                                                  int32_t thirdValue)
{
    self->AddPathEntry(firstValue, secondValue, thirdValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x19807770 (thiscall, two arguments: output, firstOutputIndex; ret 8; returns the count in eax):
 *   for (index = 0; index < pathList.count; ++index): node = FindByIndex(index);
 *     element = output + 0x2C * (firstOutputIndex + index); element[+0x1C] = node.third; element[+0x20] = node.first;
 *     element[+0x24] = node.second.
 *   returns pathList.count (0 when the list is empty). */
int32_t EcoDemandRecord::CopyPathEntriesTo(uint8_t *output, int32_t firstOutputIndex)
{
    constexpr uint32_t kOutputElementSize = 0x2Cu;
    constexpr uint32_t kThirdValueOffset = 0x1Cu;
    constexpr uint32_t kFirstValueOffset = 0x20u;
    constexpr uint32_t kSecondValueOffset = 0x24u;

    const int32_t count = reinterpret_cast<EcoNodeList *>(pathList)->count;
    for (int32_t index = 0; index < count; ++index) {
        const EcoCounterRecord *node = reinterpret_cast<EcoCounterRecord *>(
            reinterpret_cast<EcoNodeList *>(pathList)->FindByIndex(index));
        uint8_t *element = output + kOutputElementSize * static_cast<uint32_t>(firstOutputIndex + index);
        *reinterpret_cast<int32_t *>(element + kThirdValueOffset) = node->thirdValue;
        *reinterpret_cast<int32_t *>(element + kFirstValueOffset) = node->firstValue;
        *reinterpret_cast<int32_t *>(element + kSecondValueOffset) = node->secondValue;
    }
    return count > 0 ? count : 0;
}

int32_t CC_THISCALL S4R_EcoDemandRecord_CopyPathEntriesTo(EcoDemandRecord *self, uint8_t *output, int32_t firstOutputIndex)
{
    const int32_t result = self->CopyPathEntriesTo(output, firstOutputIndex);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoDemandRecord_ClearPathList(EcoDemandRecord *self)
{
    self->ClearPathList();
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_EcoDemandRecord_AdvanceModeAfterPathScan(EcoDemandRecord *self)
{
    const int32_t result = self->AdvanceModeAfterPathScan();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
