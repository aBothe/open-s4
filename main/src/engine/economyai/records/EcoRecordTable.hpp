/*
 * EcoRecordTable.hpp - the record table of EconomyAI.dll that the record setup fills (0x19808F80, 0x198091F0). The class
 * name is a guess. It owns the entries (0x20 bytes each, at 0x19819CB8 in the DLL), the index table int32 [5][43]
 * (0x19819FF8) that maps (row, column) to an entry number, and the entry counter (0x1981A354). The three keep the DLL's
 * order, so that the unchecked indices of the readers reach the same neighbours.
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
    static constexpr uint32_t kEntryCount = 26;

    /* 0x198091F0 (stdcall, eight arguments; ret 0x20; returns the old entry counter times 0x20). Writes the entry number
     * counter into the index table at (row, column), or into every row when row is 5, then fills the entry with the eight
     * arguments and increments the counter. */
    static uint32_t AppendEntry(int32_t firstValue, int32_t row, int32_t column, int32_t fourthValue, int32_t fifthValue,
                                int32_t sixthValue, int32_t seventhValue, int32_t eighthValue);

    /* 0x19808F80 (thiscall, no arguments; ret 0; returns self): the first call zeroes the index table and appends the
     * production rows (German names); the entry counter, 1 from then on, is the once flag. */
    static void *InitializeEntries(void *self);

    /* 0x198091E0 (thiscall, no arguments; ret 0): the empty destructor body of the one-byte object that InitializeEntries
     * constructs */
    static void DestructEntries(void *self);

    /* the index table element at (row, column) (the row stride is kColumnCount dwords); neither is range checked */
    static int32_t &IndexAt(uint32_t row, uint32_t column) { return s_storage.index[column + kColumnCount * row]; }

    /* the entry counter (the next entry number) */
    static int32_t &EntryCounter() { return s_storage.entryCounter; }

    /* the entry number n (the lookup passes n + 1) */
    static EcoRecordTableEntry *EntryAt(uint32_t entryNumber) { return s_storage.entries + entryNumber; }

    /* the dword at a byte offset from the start of an entry; the offset may reach into the following entries */
    static int32_t Word(int32_t entryNumber, uint32_t byteOffset)
    {
        const uint8_t *const entry = reinterpret_cast<const uint8_t *>(EntryAt(static_cast<uint32_t>(entryNumber)));
        return *reinterpret_cast<const int32_t *>(entry + byteOffset);
    }

private:
    struct Storage {
        EcoRecordTableEntry entries[kEntryCount];
        int32_t index[kRowCount * kColumnCount];
        int32_t entryCounter;
    };
    static_assert(offsetof(Storage, index) == 0x340, "EcoRecordTable index follows the entries");
    static_assert(offsetof(Storage, entryCounter) == 0x69C, "EcoRecordTable counter follows the index");

    static Storage s_storage; /* zero until InitializeEntries; lives as long as the process */
};

/* hook thunks: the original calling convention and ret N of each entry (EcoRecordTable.cpp) */
uint32_t CC_STDCALL S4R_EcoRecordTable_AppendEntry(int32_t firstValue, int32_t row, int32_t column, int32_t fourthValue,
                                                   int32_t fifthValue, int32_t sixthValue, int32_t seventhValue, int32_t eighthValue);
void *CC_THISCALL S4R_EcoRecordTable_InitializeEntries(void *self);
void CC_THISCALL S4R_EcoRecordTable_DestructEntries(void *self);

} /* namespace engine::economyai */

#endif
