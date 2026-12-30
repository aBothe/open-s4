/*
 * EcoRecordTable.hpp - the static tables of EconomyAI.dll that the record setup fills (0x198091F0..0x19809300). The class
 * name is a guess. The index table is int32 [5][43] at 0x19819FF8 (row stride 43 dwords); the counter of the entries
 * follows it at 0x1981A354. The entries are 0x20-byte records at 0x19819CB8. The fixed rows: the counter at 0x1981A358
 * (zero until the first call of InitializeFixedRows), the zeroed dword table at 0x1981963C and the rows that the helper
 * 0x19809AC0 writes (that helper is in another port and is called by address).
 */
#ifndef S4R_ECONOMYAI_ECORECORDTABLE_HPP
#define S4R_ECONOMYAI_ECORECORDTABLE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoRecordTableEntry.hpp"

namespace engine::economyai {

class EcoRecordTable {
public:
    /* the row selector: a row argument of 5 writes the column in every one of the five rows */
    static constexpr uint32_t kRowCount = 5;
    static constexpr uint32_t kAllRowsSelector = 5;
    static constexpr uint32_t kColumnCount = 43;
    static constexpr uint32_t kEntryBytes = 0x20;

    /* 0x198091F0 (stdcall, eight arguments; ret 0x20; returns the old entry counter times 0x20). Writes the entry number
     * counter into the index table at (row, column), or into every row when row is 5, then fills the entry with the eight
     * arguments and increments the counter. */
    static uint32_t AppendEntry(int32_t firstValue, int32_t row, int32_t column, int32_t fourthValue, int32_t fifthValue,
                                int32_t sixthValue, int32_t seventhValue, int32_t eighthValue);

    /* 0x198092A0 (stdcall, two arguments: column, then row; ret 8; returns the entry number plus one, or 0). The index table
     * gives the number n at (row, column); the entry n + 1 is returned when its row and column are the arguments. */
    static int32_t FindEntryNumber(int32_t column, int32_t row);

    /* 0x198092F0 (thiscall, no arguments; ret 0; returns self). When the fixed row counter is not zero, it returns at once.
     * Otherwise it zeroes 0x19F dwords of the count table, sets the counter to 1 and calls the row helper 0x19809AC0 for each of
     * the 46 fixed rows. */
    static void *InitializeFixedRows(void *self);

    /* 0x19808F80 (thiscall, no arguments; ret 0; returns self): the first call zeroes the index table and appends the
     * production rows (German names); the entry counter, 1 from then on, is the once flag. */
    static void *InitializeEntries(void *self);

    /* 0x198091E0 and 0x19809AB0 (thiscall, no arguments; ret 0): the empty destructor bodies of the two objects that
     * InitializeEntries and InitializeFixedRows construct */
    static void DestructEntries(void *self);
    static void DestructFixedRows(void *self);

    /* the index table element at (row, column) (the row stride is kColumnCount dwords) */
    static int32_t &IndexAt(uint32_t row, uint32_t column) { return GAME_VAR(int32_t, 0x19819FF8u + 4u * (column + kColumnCount * row)); }

    /* the entry counter at 0x1981A354 (the next entry number) */
    static int32_t &EntryCounter() { return GAME_VAR(int32_t, 0x1981A354u); }

    /* the entry number n (0x20-byte entries from 0x19819CB8; the lookup passes n + 1) */
    static EcoRecordTableEntry *EntryAt(uint32_t entryNumber)
    {
        return reinterpret_cast<EcoRecordTableEntry *>(static_cast<uintptr_t>(0x19819CB8u) + static_cast<uintptr_t>(entryNumber) * kEntryBytes);
    }

    /* the fixed row counter at 0x1981A358 (the row helper's counter; zero before the first InitializeFixedRows) */
    static int32_t &FixedRowCounter() { return GAME_VAR(int32_t, 0x1981A358u); }

    /* the dword table at 0x1981963C that InitializeFixedRows zeroes (its use is in the row helper, not in this port) */
    static uint32_t *CountTable() { return reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(0x1981963Cu)); }
};

/* hook thunks: the original calling convention and ret N of each entry (EcoRecordTable.cpp) */
uint32_t CC_STDCALL S4R_EcoRecordTable_AppendEntry(int32_t firstValue, int32_t row, int32_t column, int32_t fourthValue,
                                                   int32_t fifthValue, int32_t sixthValue, int32_t seventhValue, int32_t eighthValue);
int32_t CC_STDCALL S4R_EcoRecordTable_FindEntryNumber(int32_t column, int32_t row);
void *CC_THISCALL S4R_EcoRecordTable_InitializeFixedRows(void *self);
void *CC_THISCALL S4R_EcoRecordTable_InitializeEntries(void *self);
void CC_THISCALL S4R_EcoRecordTable_DestructEntries(void *self);
void CC_THISCALL S4R_EcoRecordTable_DestructFixedRows(void *self);

} /* namespace engine::economyai */

#endif
