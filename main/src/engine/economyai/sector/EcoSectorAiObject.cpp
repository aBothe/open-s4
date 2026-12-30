/*
 * EcoSectorAiObject.cpp - EcoSectorAiObject of EconomyAI.dll (vtable 0x19816284): constructor (0x19811220), destructor body
 * (0x19811330), the deleting destructor of interface slot 0 (0x198113A0) and interface slots 1 to 4 (0x19811470, 0x198113C0,
 * 0x19811450, 0x19811460). The storage object is an EcoSectorStorage.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorAiObject.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"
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
EcoSectorAiObject *EcoSectorAiObject::Initialize(int32_t firstArgumentValue, int32_t secondArgumentValue, int32_t thirdArgumentValue,
                                     int32_t fourthArgumentValue)
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    value = 0;

    void *memoryPartA = EconomyNew(0x1Cu);
    partA = memoryPartA != nullptr ? ::new (memoryPartA) EcoNumberedNodeRegistry() : nullptr;

    void *memoryPartB = EconomyNew(1u);
    partB = memoryPartB != nullptr ? EcoRecordTable::InitializeEntries(memoryPartB) : nullptr;

    void *memoryPartC = EconomyNew(1u);
    partC = memoryPartC != nullptr ? EcoProductionTable::InitializeFixedRows(memoryPartC) : nullptr;

    firstArgument = firstArgumentValue;
    secondArgument = secondArgumentValue;

    void *memoryStorage = EconomyNew(0x7Cu);
    EcoSectorStorage *sectorStorage =
        memoryStorage != nullptr
            ? static_cast<EcoSectorStorage *>(memoryStorage)
                  ->Initialize(reinterpret_cast<EcoSectorParent *>(this), thirdArgumentValue, fourthArgumentValue)
            : nullptr;
    storage = sectorStorage;
    /* called even with a null pointer, as the original does: the compiler must not assume it is not null */
    asm volatile("" : "+r"(sectorStorage));
    EcoStorageScoring::AddProductRecords(*sectorStorage);
    return this;
}

/* 0x19811330 (thiscall, no arguments; ret 0). */
void EcoSectorAiObject::ReleaseMembers()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    if (partA != nullptr) {
        static_cast<EcoNumberedNodeRegistry *>(partA)->~EcoNumberedNodeRegistry();
        EconomyDelete(partA);
    }
    if (partB != nullptr) {
        EcoRecordTable::DestructEntries(partB);
        EconomyDelete(partB);
    }
    if (partC != nullptr) {
        EcoProductionTable::DestructFixedRows(partC);
        EconomyDelete(partC);
    }
    if (storage != nullptr) {
        static_cast<EcoSectorStorage *>(storage)->ReleaseOwnedObjects();
        EconomyDelete(storage);
    }
}

/* 0x19811470 (interface slot 1, stdcall, one argument; ret 4). */
uint32_t EcoSectorAiObject::StorageFinish()
{
    /* the original passes on eax of 0x1980B6C0, a bool in al; the exe ignores the result (CAIEcoSectorAIEx::Execute) */
    return static_cast<EcoSectorStorage *>(storage)->ScanRecordsFromCursor();
}

/* 0x198113C0 (interface slot 2, stdcall, five arguments; ret 0x14; returns 1). The second to fourth argument go into the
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

/* Interface slot 0: deleting destructor (stdcall, the object is the one stack argument). */
void CC_STDCALL S4R_EcoSectorAiObject_DestroyAndFree(EcoSectorAiObject *self)
{
    if (self != nullptr) {
        self->ReleaseMembers();
        EconomyDelete(self);
    }
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_STDCALL S4R_EcoSectorAiObject_StorageFinish(EcoSectorAiObject *self)
{
    uint32_t result = self->StorageFinish();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_STDCALL S4R_EcoSectorAiObject_AppendObject(EcoSectorAiObject *self, int32_t secondArgument, int32_t thirdArgument,
                                                 int32_t fourthArgument, int32_t unusedFifthArgument)
{
    (void)unusedFifthArgument;
    uint32_t result = self->AppendObject(secondArgument, thirdArgument, fourthArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_STDCALL S4R_EcoSectorAiObject_GetValue(EcoSectorAiObject *self)
{
    int32_t result = self->Value();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_STDCALL S4R_EcoSectorAiObject_SetValue(EcoSectorAiObject *self, int32_t newValue)
{
    self->SetValue(newValue);
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */
