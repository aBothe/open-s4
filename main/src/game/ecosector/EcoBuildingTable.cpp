/* game/ecosector/EcoBuildingTable.cpp - the digest of the building table that the economy manager reads (EcoBuildingTable.hpp).
   The hook thunks of these functions are in CEcoManager.cpp. */
#include "game/ecosector/EcoBuildingTable.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"

namespace game::ecosector {

EcoBuildingTable::Entry *EcoBuildingTable::TableEntry(uint32_t row, uint32_t column)
{
    /* signed compare (jl at 0x4F7134): a negative row takes the table branch */
    if (static_cast<int32_t>(row) >= static_cast<int32_t>(kRows))
        return nullptr;
    const uint32_t index = column + kColumns * row;
    return entries_ + index;
}

uint32_t EcoBuildingTable::TableWord81C(int32_t row, uint32_t column) const
{
    if (row >= static_cast<int32_t>(kRows))
        return 0;
    return siteCells_[column + kColumns * static_cast<uint32_t>(row)];
}

uint32_t EcoBuildingTable::TableByteB5A(int32_t row, uint32_t column) const
{
    if (row >= static_cast<int32_t>(kRows))
        return 0;
    return boardsCost_[column + kColumns * static_cast<uint32_t>(row)];
}

uint32_t EcoBuildingTable::TableByteCF9(int32_t row, uint32_t column) const
{
    if (row >= static_cast<int32_t>(kRows))
        return 0;
    return stoneCost_[column + kColumns * static_cast<uint32_t>(row)];
}

uint32_t EcoBuildingTable::TableByteE98(int32_t row, uint32_t column) const
{
    if (row >= static_cast<int32_t>(kRows))
        return 0;
    return goldCost_[column + kColumns * static_cast<uint32_t>(row)];
}

void EcoBuildingTable::ClearSingleton()
{
    SingletonSlot() = nullptr;
}

EcoBuildingTable *EcoBuildingTable::Singleton()
{
    if (SingletonSlot() == nullptr) {
        void *const block = msvc6::OperatorNew(sizeof(EcoBuildingTable));
        if (block != nullptr)
            static_cast<EcoBuildingTable *>(block)->Construct();
    }
    return SingletonSlot();
}

EcoBuildingTable *EcoBuildingTable::Construct()
{
    SingletonSlot() = this;
    InitEntryTable();
    InitWordCounts();
    InitByteTableB5A();
    return this;
}

/* The five rows and the 82 columns come from the original's two nested loops: the rows advance by 83 records of the source and
   the columns by one; column 0 of each row is not written. */
void EcoBuildingTable::InitEntryTable()
{
    for (uint32_t row = 0; row < kRows; ++row) {
        for (uint32_t column = 1; column < kColumns; ++column) {
            const buildings::BuildingFootprint &source = buildings::BuildingFootprint::At(column + kColumns * row);
            Entry *entry = TableEntry(row, column);
            entry->minDx = source.minDx;
            entry->maxDx = source.maxDx;
            entry->minDy = source.minDy;
            entry->maxDy = source.maxDy;
            entry->maxReach = source.maxReach;
        }
    }
}

/* the dwords from the begin of the site mask to its end are added up by their set bits; the low word of the count is stored */
void EcoBuildingTable::InitWordCounts()
{
    for (uint32_t row = 0; row < kRows; ++row) {
        for (uint32_t column = 1; column < kColumns; ++column) {
            const buildings::BuildingFootprint &record = buildings::BuildingFootprint::At(column + kColumns * row);
            const uint32_t begin = record.siteMask.begin;
            const uint32_t end = record.siteMask.end;
            uint32_t count = 0;
            for (uint32_t p = begin; p != end; p += 4) {
                const uint32_t bits = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(p));
                for (int32_t bit = 31; bit >= 0; --bit) {
                    if (bits & (1u << bit))
                        ++count;
                }
            }
            siteCells_[column + kColumns * row] = static_cast<uint16_t>(count);
        }
    }
}

void EcoBuildingTable::InitByteTableB5A()
{
    for (uint32_t row = 0; row < kRows; ++row) {
        for (uint32_t column = 1; column < kColumns; ++column) {
            const buildings::BuildingFootprint &record = buildings::BuildingFootprint::At(column + kColumns * row);
            const uint32_t index = kColumns * row + column;
            boardsCost_[index] = record.boardsCost;
            stoneCost_[index] = record.stoneCost;
            goldCost_[index] = record.goldCost;
        }
    }
}

} /* namespace game::ecosector */
