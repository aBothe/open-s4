/*
 * EcoSectorAiObject.cpp - EcoSectorAiObject of EconomyAI.dll: constructor (0x19811220), destructor (0x19811330, slot 0
 * 0x198113A0) and slots 1 to 4 (0x19811470, 0x198113C0, 0x19811450, 0x19811460). The storage object is an EcoSectorStorage.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorAiObject.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStorageScoring.hpp"

namespace engine {
namespace economyai {

/* 0x19811220 (thiscall, four arguments; ret 0x10; returns this). The sizes of the allocations are the original's: part A
 * 0x1C bytes, parts B and C one byte each, the storage 0x7C bytes. */
EcoSectorAiObject::EcoSectorAiObject(game::ecosector::IAIEcoManager *managerArgument, int32_t secondArgumentValue,
                                     int32_t thirdArgumentValue, int32_t fourthArgumentValue)
{
    value = 0;

    void *memoryPartA = operator new(0x1Cu);
    partA = memoryPartA != nullptr ? ::new (memoryPartA) EcoNumberedNodeRegistry() : nullptr;

    void *memoryPartB = operator new(1u);
    partB = memoryPartB != nullptr ? EcoRecordTable::InitializeEntries(memoryPartB) : nullptr;

    void *memoryPartC = operator new(1u);
    partC = memoryPartC != nullptr ? EcoProductionTable::InitializeFixedRows(memoryPartC) : nullptr;

    manager = managerArgument;
    secondArgument = secondArgumentValue;

    void *memoryStorage = operator new(0x7Cu);
    EcoSectorStorage *sectorStorage =
        memoryStorage != nullptr
            ? static_cast<EcoSectorStorage *>(memoryStorage)
                  ->Initialize(reinterpret_cast<EcoSectorParent *>(this), thirdArgumentValue, fourthArgumentValue)
            : nullptr;
    storage = sectorStorage;
    /* called even with a null pointer, as the original does: the compiler must not assume it is not null */
    asm volatile("" : "+r"(sectorStorage));
    EcoStorageScoring::AddProductRecords(*sectorStorage);
}

/* 0x19811330 (thiscall, no arguments; ret 0). */
EcoSectorAiObject::~EcoSectorAiObject()
{
    if (partA != nullptr) {
        static_cast<EcoNumberedNodeRegistry *>(partA)->~EcoNumberedNodeRegistry();
        operator delete(partA);
    }
    if (partB != nullptr) {
        EcoRecordTable::DestructEntries(partB);
        operator delete(partB);
    }
    if (partC != nullptr) {
        EcoProductionTable::DestructFixedRows(partC);
        operator delete(partC);
    }
    if (storage != nullptr) {
        static_cast<EcoSectorStorage *>(storage)->ReleaseOwnedObjects();
        operator delete(storage);
    }
}

/* 0x19811470 (slot 1) */
uint32_t EcoSectorAiObject::StorageFinish()
{
    /* the original passes on eax of 0x1980B6C0, a bool in al; the exe ignores the result (CAIEcoSectorAIEx::Execute) */
    return static_cast<EcoSectorStorage *>(storage)->ScanRecordsFromCursor();
}

/* 0x198113C0 (slot 2; returns 1). The second to fourth argument go into the
 * new object; the object (or null when the allocation failed) is added to the storage object, as the original does. */
uint32_t EcoSectorAiObject::AppendObject(int32_t secondArgumentValue, int32_t thirdArgumentValue, int32_t fourthArgumentValue)
{
    const int32_t packedValue = static_cast<int32_t>((static_cast<uint32_t>(fourthArgumentValue) << 16) +
                                                     static_cast<uint32_t>(thirdArgumentValue));
    void *const memoryGoal = operator new(sizeof(EcoDemandRecord));
    EcoDemandRecord *const goal =
        memoryGoal != nullptr ? ::new (memoryGoal) EcoDemandRecord(-1, 9, secondArgumentValue, packedValue, 0, 0) : nullptr;
    static_cast<EcoSectorStorage *>(storage)->AddRecord(goal);
    return 1u;
}

/* 0x19811450 */
int32_t EcoSectorAiObject::Value() const
{
    return value;
}

/* 0x19811460 */
void EcoSectorAiObject::SetValue(int32_t newValue)
{
    value = newValue;
}

} /* namespace economyai */
} /* namespace engine */
