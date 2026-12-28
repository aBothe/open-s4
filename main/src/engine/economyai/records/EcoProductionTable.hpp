/*
 * EcoProductionTable.hpp - the production table of EconomyAI.dll (image base 0x19800000): rows of EcoProductionRecord at
 * 0x198182C8, the row counter at 0x1981A358 and an index table at 0x1981963C that maps (kind, productId) to a row number,
 * 83 entries per kind. The class name is a guess from the three functions below; they keep no state of their own.
 *
 * Ported here (original address, convention, ret N):
 *   0x19809AC0 AddRecord                       stdcall, 15 arguments, ret 0x3C
 *   0x19809BB0 FindProductIdBySearchKey        stdcall, 2 arguments, ret 8
 *   0x19809C30 FindNthProductIdByMatchKey      stdcall, 3 arguments, ret 0xC
 *   0x19809C00 SearchKeyOfProduct              stdcall, 2 arguments, ret 8
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPRODUCTIONTABLE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPRODUCTIONTABLE_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoProductionRecord.hpp"

namespace engine::economyai {

class EcoProductionTable {
public:
    /* first row of the table; row 0 is written by AddRecord but the searches start at row 1 */
    static constexpr uintptr_t kRecordsAddress = 0x198182C8u;
    /* row counter: the number of the row AddRecord writes next */
    static constexpr uintptr_t kNextRecordIndexAddress = 0x1981A358u;
    /* index table: entry [kind * 83 + productId] holds the row number of the record */
    static constexpr uintptr_t kRowIndexAddress = 0x1981963Cu;
    static constexpr int32_t kProductIdCount = 83;
    /* AddRecord with kind 5 writes the index entry of productId in rows 0 to 4 (not row 5) */
    static constexpr int32_t kAllKindsMarker = 5;
    static constexpr int32_t kRowsForAllKinds = 5;

    static EcoProductionRecord &Record(int32_t row) { return reinterpret_cast<EcoProductionRecord *>(kRecordsAddress)[row]; }
    static int32_t &NextRecordIndex() { return GAME_VAR(int32_t, kNextRecordIndexAddress); }
    static int32_t *RowIndexTable() { return reinterpret_cast<int32_t *>(kRowIndexAddress); }

    /* 0x19809AC0 (stdcall, 15 arguments, ret 0x3C): stores the arguments in the next row and sets the index entry of
     * (kind, productId) to that row; kind 5 sets the entries of rows 0 to 4. Kinds other than 0..5 are not checked. */
    static void AddRecord(int32_t kind, int32_t productId, int32_t unknown08, int32_t unknown0C, int32_t unknown10,
                          int32_t unknown14, int32_t unknown18, int32_t unknown1C, int32_t matchKey, int32_t unknown24,
                          int32_t searchKey, int32_t unknown2C, int32_t unknown30, int32_t unknown34, int32_t unknown38);

    /* 0x19809BB0 (stdcall, 2 arguments, ret 8; returns eax): productId of the first row (from 1) whose searchKey equals the
     * first argument; 0 when there is none, when the argument is -1 or when row 1 has productId 0. The second argument is
     * not read by the original. */
    static int32_t FindProductIdBySearchKey(int32_t searchKey, int32_t unusedArgument);

    /* 0x19809C30 (stdcall, 3 arguments, ret 0xC; returns eax): productId of the occurrence-th row (from 0, counted over the
     * rows from 1 that have matchKey equal to the first argument); 0 when matchKey is 0 or there is no such row. The third
     * argument is not read by the original. */
    static int32_t FindNthProductIdByMatchKey(int32_t matchKey, int32_t occurrence, int32_t unusedArgument);

    /* 0x19809C00 (stdcall, 2 arguments: productId, kind; ret 8; returns eax): the searchKey of the row that the index entry of
     * (kind, productId) names (index[productId + 83 * kind]). The original reads it without a range check. */
    static int32_t SearchKeyOfProduct(int32_t productId, int32_t kind);
};

/* hook thunks: the original calling convention and ret size, defined in EcoProductionTable.cpp */
void CC_STDCALL S4R_EcoProductionTable_AddRecord(int32_t kind, int32_t productId, int32_t unknown08, int32_t unknown0C,
                                                 int32_t unknown10, int32_t unknown14, int32_t unknown18, int32_t unknown1C,
                                                 int32_t matchKey, int32_t unknown24, int32_t searchKey, int32_t unknown2C,
                                                 int32_t unknown30, int32_t unknown34, int32_t unknown38);
int32_t CC_STDCALL S4R_EcoProductionTable_FindProductIdBySearchKey(int32_t searchKey, int32_t unusedArgument);
int32_t CC_STDCALL S4R_EcoProductionTable_FindNthProductIdByMatchKey(int32_t matchKey, int32_t occurrence, int32_t unusedArgument);
int32_t CC_STDCALL S4R_EcoProductionTable_SearchKeyOfProduct(int32_t productId, int32_t kind);

} /* namespace engine::economyai */

#endif
