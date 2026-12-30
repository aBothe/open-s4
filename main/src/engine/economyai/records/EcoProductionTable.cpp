/*
 * EcoProductionTable.cpp - AddRecord and the two searches of the production table (see the header). The thunks at the bottom
 * keep each original entry's calling convention and ret size.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoProductionTable.hpp"

namespace engine::economyai {

EcoProductionTable::Storage EcoProductionTable::s_storage;
int32_t EcoProductionTable::s_nextRecordIndex;

/* 0x19809AC0 (stdcall, 15 arguments, ret 0x3C):
 *   edx = kind; edi = productId; ecx = the next row number
 *   if kind == 5: for r in 0..4: index[productId + 83 * r] = counter
 *   else:         index[productId + 83 * kind] = counter
 *   row = counter; the 15 arguments go to fields 0..14 of row; counter = row + 1 */
void EcoProductionTable::AddRecord(int32_t kind, int32_t productId, int32_t unknown08, int32_t unknown0C, int32_t unknown10,
                                   int32_t unknown14, int32_t unknown18, int32_t unknown1C, int32_t matchKey, int32_t unknown24,
                                   int32_t searchKey, int32_t unknown2C, int32_t unknown30, int32_t unknown34, int32_t unknown38)
{
    int32_t *rowIndex = RowIndexTable();
    const int32_t row = NextRecordIndex();
    if (kind == kAllKindsMarker) {
        for (int32_t kindRow = 0; kindRow < kRowsForAllKinds; ++kindRow)
            rowIndex[productId + kindRow * kProductIdCount] = row;
    } else {
        rowIndex[productId + kind * kProductIdCount] = row;
    }

    EcoProductionRecord &record = Record(row);
    record.kind = kind;
    record.productId = productId;
    record.unknown08 = unknown08;
    record.unknown0C = unknown0C;
    record.unknown10 = unknown10;
    record.unknown14 = unknown14;
    record.unknown18 = unknown18;
    record.unknown1C = unknown1C;
    record.matchKey = matchKey;
    record.unknown24 = unknown24;
    record.searchKey = searchKey;
    record.unknown2C = unknown2C;
    record.unknown30 = unknown30;
    record.unknown34 = unknown34;
    record.unknown38 = unknown38;
    NextRecordIndex() = row + 1;
}

/* 0x19809BB0 (stdcall, 2 arguments, ret 8; returns eax):
 *   if searchKey == -1 return 0; if row 1 has productId 0 return 0;
 *   for row = 1; row has productId != 0; ++row: if searchKey(row) == argument return productId(row)
 *   return 0.
 * The original tests the next row's productId before it steps, which is the same loop. */
int32_t EcoProductionTable::FindProductIdBySearchKey(int32_t searchKey, int32_t unusedArgument)
{
    (void)unusedArgument;
    if (searchKey == -1)
        return 0;
    for (int32_t row = 1; Record(row).productId != 0; ++row) {
        if (Record(row).searchKey == searchKey)
            return Record(row).productId;
    }
    return 0;
}

/* 0x19809C30 (stdcall, 3 arguments, ret 0xC; returns eax):
 *   if matchKey == 0 return 0; if row 1 has productId 0 return 0;
 *   seen = 0; for row = 1; row has productId != 0; ++row:
 *     if matchKey(row) == argument: if seen == occurrence return productId(row); ++seen
 *   return 0. */
int32_t EcoProductionTable::FindNthProductIdByMatchKey(int32_t matchKey, int32_t occurrence, int32_t unusedArgument)
{
    (void)unusedArgument;
    if (matchKey == 0)
        return 0;
    int32_t seen = 0;
    for (int32_t row = 1; Record(row).productId != 0; ++row) {
        if (Record(row).matchKey == matchKey) {
            if (seen == occurrence)
                return Record(row).productId;
            ++seen;
        }
    }
    return 0;
}

/* 0x19809C00 (stdcall, 2 arguments: productId, kind; ret 8; returns eax):
 *   row = index[productId + 83 * kind]; return searchKey of row (+0x28 of the 0x3C-byte row) */
int32_t EcoProductionTable::SearchKeyOfProduct(int32_t productId, int32_t kind)
{
    const int32_t row = RowIndexTable()[productId + kind * kProductIdCount];
    return Record(row).searchKey;
}

/* 0x19809C00 thunk */
int32_t CC_STDCALL S4R_EcoProductionTable_SearchKeyOfProduct(int32_t productId, int32_t kind)
{
    const int32_t result = EcoProductionTable::SearchKeyOfProduct(productId, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19809AC0 thunk */
void CC_STDCALL S4R_EcoProductionTable_AddRecord(int32_t kind, int32_t productId, int32_t unknown08, int32_t unknown0C,
                                                 int32_t unknown10, int32_t unknown14, int32_t unknown18, int32_t unknown1C,
                                                 int32_t matchKey, int32_t unknown24, int32_t searchKey, int32_t unknown2C,
                                                 int32_t unknown30, int32_t unknown34, int32_t unknown38)
{
    EcoProductionTable::AddRecord(kind, productId, unknown08, unknown0C, unknown10, unknown14, unknown18, unknown1C, matchKey,
                                  unknown24, searchKey, unknown2C, unknown30, unknown34, unknown38);
    S4R_NO_TAIL_JUMP();
}

/* 0x19809BB0 thunk */
int32_t CC_STDCALL S4R_EcoProductionTable_FindProductIdBySearchKey(int32_t searchKey, int32_t unusedArgument)
{
    const int32_t result = EcoProductionTable::FindProductIdBySearchKey(searchKey, unusedArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19809C30 thunk */
int32_t CC_STDCALL S4R_EcoProductionTable_FindNthProductIdByMatchKey(int32_t matchKey, int32_t occurrence, int32_t unusedArgument)
{
    const int32_t result = EcoProductionTable::FindNthProductIdByMatchKey(matchKey, occurrence, unusedArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
