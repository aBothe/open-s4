/*
 * EcoRecordTable.cpp - the storage of EcoRecordTable and AppendEntry (0x198091F0 of EconomyAI.dll). The thunk at the bottom
 * keeps the original calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoRecordTable.hpp"

namespace engine::economyai {

EcoRecordTable::Storage EcoRecordTable::s_storage;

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

uint32_t CC_STDCALL S4R_EcoRecordTable_AppendEntry(int32_t firstValue, int32_t row, int32_t column, int32_t fourthValue,
                                                   int32_t fifthValue, int32_t sixthValue, int32_t seventhValue, int32_t eighthValue)
{
    const uint32_t result = EcoRecordTable::AppendEntry(firstValue, row, column, fourthValue, fifthValue, sixthValue, seventhValue,
                                                        eighthValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
