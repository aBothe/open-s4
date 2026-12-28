/*
 * EcoRecordTableEntry.hpp - one 0x20-byte entry of the record table of EconomyAI.dll (the array at 0x19819CB8, entry number n at
 * 0x19819CB8 + 0x20 * n). EcoRecordTable::AppendEntry writes the eight arguments, the lookup reads row and column. The field
 * names are guesses from those two uses; the first, fourth to eighth values are not known.
 */
#ifndef S4R_ECONOMYAI_ECORECORDTABLEENTRY_HPP
#define S4R_ECONOMYAI_ECORECORDTABLEENTRY_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

struct EcoRecordTableEntry {
    int32_t firstValue;   /* +0x00: the first argument of AppendEntry (meaning not known) */
    int32_t row;          /* +0x04: the second argument; the lookup compares it with the row of the index table */
    int32_t column;       /* +0x08: the third argument; the lookup compares it with the column of the index table */
    int32_t fourthValue;  /* +0x0C: the fourth argument (meaning not known) */
    int32_t fifthValue;   /* +0x10: the fifth argument (meaning not known) */
    int32_t sixthValue;   /* +0x14: the sixth argument (meaning not known) */
    int32_t seventhValue; /* +0x18: the seventh argument (meaning not known) */
    int32_t eighthValue;  /* +0x1C: the eighth argument (meaning not known) */
};

static_assert(offsetof(EcoRecordTableEntry, firstValue) == 0x00, "EcoRecordTableEntry::firstValue");
static_assert(offsetof(EcoRecordTableEntry, row) == 0x04, "EcoRecordTableEntry::row");
static_assert(offsetof(EcoRecordTableEntry, column) == 0x08, "EcoRecordTableEntry::column");
static_assert(offsetof(EcoRecordTableEntry, fourthValue) == 0x0C, "EcoRecordTableEntry::fourthValue");
static_assert(offsetof(EcoRecordTableEntry, eighthValue) == 0x1C, "EcoRecordTableEntry::eighthValue");
static_assert(sizeof(EcoRecordTableEntry) == 0x20, "EcoRecordTableEntry size");

} /* namespace engine::economyai */

#endif
