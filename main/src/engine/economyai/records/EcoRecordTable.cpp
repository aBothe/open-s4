/*
 * EcoRecordTable.cpp - the static tables of EconomyAI.dll (0x198091F0, 0x198092A0 and 0x198092F0 of the listing). The fixed rows
 * are the 46 argument lists of the first call of InitializeFixedRows, in call order and in parameter order (the listing pushes
 * them backwards). The row helper 0x19809AC0 is in another port and is called by address. The thunks at the bottom keep the
 * original calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoRecordTable.hpp"

namespace engine::economyai {

namespace {

/* 0x19809AC0 (stdcall, fifteen int32 arguments; ret 0x3C): the row helper of another port. */
using FixedRowAppendFn = void(CC_STDCALL *)(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t,
                                           int32_t, int32_t, int32_t, int32_t, int32_t, int32_t);

constexpr uint32_t kFixedRowCount = 46;

/* the argument lists of 198092F0's first call, generated from the listing (its 15 pushes before each call) */
const int32_t kFixedRows[kFixedRowCount][15] = {
    {5, 1, 70, 20, 8000, 2, 0, 0, 22, 4, 112, 4, 22, 0, 1},
    {5, 2, 20, 5, 10, 1, 0, 0, 0, 0, -1, 6, 50, 0, 1},
    {5, 3, 70, 0, 8000, 3, 22, 0, 7, 28, -1, 12, 51, 0, 1},
    {5, 4, 40, 0, 8000, 1, 0, 0, 32, 25, 96, 5, 20, 0, 1},
    {5, 5, 200, 0, 8000, 2, 0, 0, 36, 0, -1, 10, 83, 0, 1},
    {5, 6, 20, 0, 8000, 1, 0, 0, 11, 27, 0, 9, 42, 0, 1},
    {2, 8, 140, 0, 8000, 2, 13, 0, 24, 4, -1, 18, 91, 0, 1},
    {1, 8, 140, 0, 8000, 2, 26, 0, 24, 4, -1, 18, 91, 0, 1},
    {0, 8, 140, 0, 8000, 2, 30, 0, 24, 4, -1, 18, 91, 0, 1},
    {4, 8, 140, 0, 8000, 2, 39, 0, 24, 4, -1, 18, 91, 0, 1},
    {5, 7, 20, 10, 8000, 1, 0, 0, 24, 8, 112, 11, 40, 0, 1},
    {5, 9, 40, 0, 8000, 1, 16, 0, 12, 0, -1, 16, 111, 0, 1},
    {5, 10, 140, 0, 8000, 5, 12, 36, 9, 0, -1, 17, 30, 0, 1},
    {5, 11, 40, 0, 8000, 5, 0, 0, 16, 29, -3, 7, 25, 0, 1},
    {2, 12, 40, 0, 8000, 3, 16, 36, 13, 0, -1, 8, 40, 0, 1},
    {1, 12, 40, 0, 8000, 3, 16, 36, 26, 0, -1, 8, 40, 0, 1},
    {0, 12, 40, 0, 8000, 3, 16, 36, 30, 0, -1, 8, 40, 0, 1},
    {4, 12, 40, 0, 8000, 3, 16, 36, 30, 0, -1, 8, 40, 0, 1},
    {5, 14, 80, 0, 8000, 1, 0, 0, 32, 25, 80, 14, 50, 0, 1},
    {5, 15, 200, 0, 8000, 3, 0, 0, 21, 25, 32, 14, 59, 0, 1},
    {5, 16, 200, 0, 8000, 5, 0, 0, 15, 25, 48, 14, 71, 0, 1},
    {5, 17, 200, 0, 8000, 5, 0, 0, 10, 25, 16, 14, 77, 0, 1},
    {5, 18, 20, 0, 8000, 5, 0, 0, 33, 25, 64, 14, 67, 0, 1},
    {5, 19, 200, 0, 8000, 3, 15, 10, 14, 0, -1, 13, 43, 0, 1},
    {5, 20, 60, 0, 8000, 3, 10, 21, 20, 0, -1, 13, 48, 0, 1},
    {5, 21, 80, 0, 8000, 1, 10, 21, 0, 18, -1, 15, 50, 0, 1},
    {5, 22, 200, 0, 8000, 3, 20, 10, 34, 18, -1, 15, 37, 0, 1},
    {5, 24, 20, 0, 8000, 1, 0, 0, 0, 0, -1, 0, 500, 0, 1},
    {5, 25, 20, 0, 8000, 3, 22, 0, 10, 0, -1, 21, 500, 0, 1},
    {5, 28, 20, 0, 8000, 1, 0, 0, 0, 0, -1, 22, 500, 0, 1},
    {5, 31, 20, 0, 8000, 1, 0, 0, 0, 0, -1, 19, 500, 0, 1},
    {5, 32, 20, 0, 8000, 1, 0, 0, 0, 0, -1, 0, 500, 0, 1},
    {5, 33, 20, 0, 8000, 1, 0, 0, 0, 0, -1, 0, 500, 0, 1},
    {0, 35, 20, 0, 8000, 5, 0, 0, 37, 0, -2, 24, 17, 0, 1},
    {2, 36, 70, 0, 8000, 5, 0, 0, 1, 0, -6, 27, 500, 0, 1},
    {2, 37, 70, 0, 8000, 5, 1, 36, 35, 0, -1, 28, 500, 0, 1},
    {1, 38, 70, 0, 8000, 3, 0, 0, 19, 0, -4, 25, 500, 0, 1},
    {1, 39, 70, 0, 8000, 3, 19, 36, 23, 0, -1, 26, 500, 0, 1},
    {4, 82, 70, 0, 8000, 5, 0, 0, 42, 0, -4, 64, 500, 0, 1},
    {4, 81, 70, 0, 8000, 5, 42, 0, 41, 0, -1, 65, 500, 0, 1},
    {5, 40, 20, 0, 8000, 1, 0, 0, 0, 0, -1, 0, 500, 0, 1},
    {5, 41, 20, 0, 8000, 1, 0, 0, 0, 0, -1, 0, 500, 0, 1},
    {5, 42, 20, 0, 8000, 1, 0, 0, 0, 0, -1, 0, 500, 0, 1},
    {5, 43, 200, 0, 8000, 1, 0, 0, 0, 0, -1, 0, 500, 0, 1},
    {5, 44, 200, 0, 8000, 1, 0, 0, 0, 0, -1, 0, 500, 0, 1},
    {5, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0},
};

void AppendFixedRow(const int32_t (&row)[15])
{
    reinterpret_cast<FixedRowAppendFn>(0x19809AC0u)(row[0], row[1], row[2], row[3], row[4], row[5], row[6], row[7], row[8], row[9], row[10], row[11], row[12], row[13], row[14]);
}

} /* namespace */

/* 0x198091F0 (stdcall, eight arguments; ret 0x20; returns the old entry counter times 0x20): the index table, then the entry. */
uint32_t EcoRecordTable::AppendEntry(int32_t firstValue, int32_t row, int32_t column, int32_t fourthValue, int32_t fifthValue,
                                     int32_t sixthValue, int32_t seventhValue, int32_t eighthValue)
{
    const int32_t entryNumber = EntryCounter();
    if (static_cast<uint32_t>(row) == kAllRowsSelector) {
        for (uint32_t rowNumber = 0; rowNumber < kRowCount; ++rowNumber) {
            IndexAt(rowNumber, static_cast<uint32_t>(column)) = entryNumber;
        }
    } else {
        IndexAt(static_cast<uint32_t>(row), static_cast<uint32_t>(column)) = entryNumber;
    }

    EcoRecordTableEntry *entry = EntryAt(static_cast<uint32_t>(entryNumber));
    entry->firstValue = firstValue;
    entry->row = row;
    entry->column = column;
    entry->fourthValue = fourthValue;
    entry->fifthValue = fifthValue;
    entry->sixthValue = sixthValue;
    entry->seventhValue = seventhValue;
    entry->eighthValue = eighthValue;

    EntryCounter() = entryNumber + 1;
    return static_cast<uint32_t>(entryNumber) << 5;
}

/* 0x198092A0 (stdcall, two arguments: column, then row; ret 8): the entry n + 1 when the index table's n at (row, column) names
 * an entry with that row and column; else 0. */
int32_t EcoRecordTable::FindEntryNumber(int32_t column, int32_t row)
{
    const int32_t entryNumber = IndexAt(static_cast<uint32_t>(row), static_cast<uint32_t>(column));
    const EcoRecordTableEntry *entry = EntryAt(static_cast<uint32_t>(entryNumber) + 1u);
    if (entry->column == column && entry->row == row) {
        return entryNumber + 1;
    }
    return 0;
}

/* 0x198092F0 (thiscall, no arguments; ret 0; returns self): the first call fills the count table and the fixed rows. */
void *EcoRecordTable::InitializeFixedRows(void *self)
{
    if (FixedRowCounter() != 0) {
        return self;
    }

    for (uint32_t index = 0; index < 0x19Fu; ++index) {
        CountTable()[index] = 0;
    }
    FixedRowCounter() = 1;

    for (uint32_t rowNumber = 0; rowNumber < kFixedRowCount; ++rowNumber) {
        AppendFixedRow(kFixedRows[rowNumber]);
    }
    return self;
}

uint32_t CC_STDCALL S4R_EcoRecordTable_AppendEntry(int32_t firstValue, int32_t row, int32_t column, int32_t fourthValue,
                                                   int32_t fifthValue, int32_t sixthValue, int32_t seventhValue, int32_t eighthValue)
{
    const uint32_t result = EcoRecordTable::AppendEntry(firstValue, row, column, fourthValue, fifthValue, sixthValue, seventhValue,
                                                        eighthValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_STDCALL S4R_EcoRecordTable_FindEntryNumber(int32_t column, int32_t row)
{
    const int32_t result = EcoRecordTable::FindEntryNumber(column, row);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_EcoRecordTable_InitializeFixedRows(void *self)
{
    void *result = EcoRecordTable::InitializeFixedRows(self);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
