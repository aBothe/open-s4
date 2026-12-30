/*
 * EcoRecordTable_Entries.cpp - the production rows of EcoRecordTable (0x19808F80) and the two empty destructor bodies
 * (0x198091E0, 0x19809AB0). The rows were generated from the pushes of the listing; the names are copied from the DLL, so the
 * entries point to the strings of the rebuild.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoRecordTable.hpp"

namespace engine::economyai {

namespace {

struct ProductionRow {
    const char *name;
    int32_t row;
    int32_t column;
    int32_t values[5];
};

/* in the order of the listing; G\xE4nse is latin-1, as in the DLL */
const ProductionRow kProductionRows[] = {
    {"Holzproduktion", 5, 7, {1, 3, 0, 0, 0}},
    {"Steinproduktion", 5, 32, {4, 0, 0, 0, 0}},
    {"Waffenproduktion", 5, 34, {17, 20, 22, 0, 0}},
    {"Eisenproduktion", 5, 20, {17, 20, 0, 0, 0}},
    {"Goldproduktion", 5, 14, {16, 19, 0, 0, 0}},
    {"Fischproduktion", 5, 11, {6, 0, 0, 0, 0}},
    {"Brotproduktion", 5, 9, {11, 9, 10, 0, 0}},
    {"Ziegenproduktion", 2, 24, {11, 12, 8, 0, 0}},
    {"Schweineproduktion", 1, 24, {11, 12, 8, 0, 0}},
    {"Schafproduktion", 0, 24, {11, 12, 8, 0, 0}},
    {"G\xE4nseproduktion", 4, 24, {11, 12, 8, 0, 0}},
    {"Alcoholproduktion", 2, 35, {36, 37, 0, 0, 0}},
    {"Alcoholproduktion", 0, 37, {35, 0, 0, 0, 0}},
    {"Alcoholproduktion", 1, 23, {38, 39, 0, 0, 0}},
    {"Alcoholproduktion", 4, 41, {82, 81, 0, 0, 0}},
    {"Munitionsproduktion", 2, 2, {18, 28, 0, 0, 0}},
    {"Munitionsproduktion", 0, 2, {4, 28, 0, 0, 0}},
    {"Munitionsproduktion", 1, 2, {28, 0, 0, 0, 0}},
    {"Munitionsproduktion", 4, 2, {1, 3, 17, 18, 28}},
    {"Baumstammproduktion", 5, 22, {1, 0, 0, 0, 0}},
    {"End", 0, 0, {0, 0, 0, 0, 0}},
};

constexpr uint32_t kIndexTableDwords = EcoRecordTable::kRowCount * EcoRecordTable::kColumnCount;
static_assert(kIndexTableDwords == 0xD7, "index table size");

} /* namespace */

/* 0x19808F80 (thiscall, no arguments; ret 0; returns self):
 *   if (counter == 0) { zero 0xD7 dwords at 0x19819FF8; counter = 1; 21 calls of 0x198091F0 } return this */
void *EcoRecordTable::InitializeEntries(void *self)
{
    if (EntryCounter() != 0)
        return self;

    for (uint32_t index = 0; index < kIndexTableDwords; ++index)
        IndexAt(0, index) = 0;
    EntryCounter() = 1;

    for (const ProductionRow &row : kProductionRows) {
        AppendEntry(static_cast<int32_t>(reinterpret_cast<uintptr_t>(row.name)), row.row, row.column, row.values[0],
                    row.values[1], row.values[2], row.values[3], row.values[4]);
    }
    return self;
}

/* 0x198091E0 (thiscall, ret 0): a plain ret */
void EcoRecordTable::DestructEntries(void *)
{
}

/* 0x19809AB0 (thiscall, ret 0): a plain ret */
void EcoRecordTable::DestructFixedRows(void *)
{
}

void *CC_THISCALL S4R_EcoRecordTable_InitializeEntries(void *self)
{
    void *result = EcoRecordTable::InitializeEntries(self);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoRecordTable_DestructEntries(void *self)
{
    EcoRecordTable::DestructEntries(self);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_EcoRecordTable_DestructFixedRows(void *self)
{
    EcoRecordTable::DestructFixedRows(self);
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
