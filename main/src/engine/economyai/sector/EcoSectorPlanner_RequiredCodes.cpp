/*
 * EcoSectorPlanner_RequiredCodes.cpp - the two product rules of EcoSectorPlanner that the demand and stock records use:
 * 0x19813B00 and 0x19813BD0. Names are guesses. The tables are those of EcoRecordTable (index table 0x19819FF8, entries
 * 0x19819CB8), filled at run time.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/records/EcoStockRecord.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"

namespace engine::economyai {

namespace {

/* the record kinds (+0x10) whose two words 0x19813B00 reads */
constexpr int32_t kDemandRecordKind = 0xA;
constexpr int32_t kStockRecordKind = 0xB;
/* the number of code slots that are zeroed */
constexpr int32_t kRequiredCodeCount = 6;
/* the code stored for the product code 11 */
constexpr int32_t kCodeOfProductEleven = 0x2E;

} /* namespace */

/* 0x19813B00 (thiscall, two arguments: the record, the six code slots; ret 8; no caller reads eax) */
void EcoSectorPlanner::FillRequiredCodes(const void *record, int32_t *codes)
{
    for (int32_t slot = 0; slot < kRequiredCodeCount; ++slot)
        codes[slot] = 0;

    const EcoStockRecord *const stock = static_cast<const EcoStockRecord *>(record);
    const EcoDemandRecord *const demand = static_cast<const EcoDemandRecord *>(record);
    const int32_t recordKind = static_cast<const EcoSectorRecord *>(record)->kind;

    /* bug of the original kept: for a record of neither kind, both words are the address of the code slots (the second
     * argument is read where the record's words are expected) */
    int32_t code = static_cast<int32_t>(reinterpret_cast<uintptr_t>(codes));
    int32_t column = code;
    if (recordKind == kStockRecordKind) {
        code = stock->thirdArgument;
        column = stock->fourthArgument;
    }
    if (recordKind == kDemandRecordKind) {
        code = demand->secondValue;
        column = demand->thirdValue;
    }

    switch (code) {
    case 3:
        codes[0] = 0;
        break;
    case 4: {
        /* the dword at fourthValue + 4 * column of the entry rowIndex; the column is not checked */
        const uintptr_t values = reinterpret_cast<uintptr_t>(&EcoRecordTable::EntryAt(static_cast<uint32_t>(rowIndex))->fourthValue);
        codes[0] = *reinterpret_cast<const int32_t *>(values + 4u * static_cast<uint32_t>(column));
        break;
    }
    case 5:
    case 8:
    case 9:
        codes[0] = column;
        break;
    case 10:
        rowIndex = EcoRecordTable::IndexAt(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(childResult)),
                                           static_cast<uint32_t>(column));
        /* entry rowIndex itself, not rowIndex + 1 as in EcoRecordTable::FindEntryNumber */
        codes[0] = EcoRecordTable::EntryAt(static_cast<uint32_t>(rowIndex))->fourthValue;
        break;
    case 11:
        codes[0] = kCodeOfProductEleven;
        break;
    default:
        break;
    }
}

/* 0x19813BD0 (thiscall, five arguments; ret 0x14; returns eax). The second and fourth argument are not read. */
int32_t EcoSectorPlanner::TargetPointOfProduct(int32_t code, int32_t unusedSecond, int32_t thirdValue, int32_t unusedFourth,
                                               int32_t fifthValue)
{
    const EcoNumberedNodeRegistry *const index = reinterpret_cast<const EcoNumberedNodeRegistry *>(static_cast<uintptr_t>(valueTwo));
    switch (code) {
    case 4:
    case 5:
        index->FindNodeWords(fifthValue, &thirdValue, &fifthValue);
        return static_cast<int32_t>((static_cast<uint32_t>(fifthValue) << 16) + static_cast<uint32_t>(thirdValue));
    case 8:
        index->FindNodeWords(thirdValue, &thirdValue, &fifthValue);
        return static_cast<int32_t>((static_cast<uint32_t>(fifthValue / 16) << 16) + static_cast<uint32_t>(thirdValue / 16));
    case 9:
        return thirdValue;
    default:
        return 0;
    }
}

void CC_THISCALL S4R_EcoSectorPlanner_FillRequiredCodes(EcoSectorPlanner *self, const void *record, int32_t *codes)
{
    self->FillRequiredCodes(record, codes);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_EcoSectorPlanner_TargetPointOfProduct(EcoSectorPlanner *self, int32_t code, int32_t unusedSecond,
                                                              int32_t thirdValue, int32_t unusedFourth, int32_t fifthValue)
{
    const int32_t result = self->TargetPointOfProduct(code, unusedSecond, thirdValue, unusedFourth, fifthValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
