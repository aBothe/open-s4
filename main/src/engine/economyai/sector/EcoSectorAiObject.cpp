/*
 * EcoSectorAiObject.cpp - EcoSectorAiObject of EconomyAI.dll (vtable 0x19816284): constructors (0x19811210, 0x19811220), destructor body
 * (0x19811330), the deleting destructor of interface slot 0 (0x198113A0) and interface slots 1 to 4 (0x19811470, 0x198113C0,
 * 0x19811450, 0x19811460). Calls out of this range are made through their original addresses (aliases below).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorAiObject.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

namespace {

/* 0x19809D10, 0x19808F80, 0x198092F0 (thiscall, no arguments; ret 0): constructors of parts A, B, C; the eax they leave is
 * stored by the caller. */
using EcoSectorAiObjectPartConstructFn = void *(CC_THISCALL *)(void *self);

/* 0x1980B5E0 (thiscall, three arguments: owner, two values; ret 0xC): constructor of the storage object; eax is stored. */
using EcoSectorAiObjectStorageConstructFn = void *(CC_THISCALL *)(void *self, void *owner, int32_t thirdArgument, int32_t fourthArgument);

/* 0x1980B370 (thiscall, no arguments; ret 0): finishes the storage object (called with the stored pointer, even when null). */
using EcoSectorAiObjectStorageFinishFn = void(CC_THISCALL *)(void *self);

/* 0x19809F20 (part A), 0x198091E0 (part B), 0x19809AB0 (part C), 0x1980B680 (storage): destructor bodies (thiscall, ret 0). */
using EcoSectorAiObjectPartDestroyFn = void(CC_THISCALL *)(void *self);

/* 0x1980B6C0 (thiscall, no arguments; ret 0): the storage object's function of interface slot 1; its eax is the result. */
using EcoSectorAiObjectStorageCallFn = uint32_t(CC_THISCALL *)(void *self);

/* 0x19807E60 (thiscall, six arguments; ret 0x18): constructor of the 0x70-byte object of interface slot 2; eax is the object. */
using EcoSectorAiObjectGoalConstructFn = void *(CC_THISCALL *)(void *self, int32_t firstArgument, int32_t secondArgument,
                                                         int32_t thirdArgument, int32_t fourthArgument, int32_t fifthArgument,
                                                         int32_t sixthArgument);

/* 0x1980B840 (thiscall, one argument: the item; ret 4): adds an item to the storage object. */
using EcoSectorAiObjectStorageAddFn = void(CC_THISCALL *)(void *self, void *item);

} /* namespace */

/* 0x19811210 (thiscall, no arguments; ret 0; returns this). */
EcoSectorAiObject *EcoSectorAiObject::DefaultConstruct()
{
    value = 0;
    vtable = reinterpret_cast<void *>(kVtableAddress);
    return this;
}

/* 0x19811220 (thiscall, four arguments; ret 0x10; returns this). The sizes of the allocations are the original's: part A
 * 0x1C bytes, parts B and C one byte each, the storage 0x7C bytes. */
EcoSectorAiObject *EcoSectorAiObject::Initialize(int32_t firstArgumentValue, int32_t secondArgumentValue, int32_t thirdArgumentValue,
                                     int32_t fourthArgumentValue)
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    value = 0;

    void *memoryPartA = EconomyNew(0x1Cu);
    partA = memoryPartA != nullptr ? reinterpret_cast<EcoSectorAiObjectPartConstructFn>(0x19809D10u)(memoryPartA) : nullptr;

    void *memoryPartB = EconomyNew(1u);
    partB = memoryPartB != nullptr ? reinterpret_cast<EcoSectorAiObjectPartConstructFn>(0x19808F80u)(memoryPartB) : nullptr;

    void *memoryPartC = EconomyNew(1u);
    partC = memoryPartC != nullptr ? reinterpret_cast<EcoSectorAiObjectPartConstructFn>(0x198092F0u)(memoryPartC) : nullptr;

    firstArgument = firstArgumentValue;
    secondArgument = secondArgumentValue;

    void *memoryStorage = EconomyNew(0x7Cu);
    storage = memoryStorage != nullptr
                  ? reinterpret_cast<EcoSectorAiObjectStorageConstructFn>(0x1980B5E0u)(memoryStorage, this, thirdArgumentValue,
                                                                                 fourthArgumentValue)
                  : nullptr;
    reinterpret_cast<EcoSectorAiObjectStorageFinishFn>(0x1980B370u)(storage);
    return this;
}

/* 0x19811330 (thiscall, no arguments; ret 0). */
void EcoSectorAiObject::ReleaseMembers()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    if (partA != nullptr) {
        reinterpret_cast<EcoSectorAiObjectPartDestroyFn>(0x19809F20u)(partA);
        EconomyDelete(partA);
    }
    if (partB != nullptr) {
        reinterpret_cast<EcoSectorAiObjectPartDestroyFn>(0x198091E0u)(partB);
        EconomyDelete(partB);
    }
    if (partC != nullptr) {
        reinterpret_cast<EcoSectorAiObjectPartDestroyFn>(0x19809AB0u)(partC);
        EconomyDelete(partC);
    }
    if (storage != nullptr) {
        reinterpret_cast<EcoSectorAiObjectPartDestroyFn>(0x1980B680u)(storage);
        EconomyDelete(storage);
    }
}

/* 0x19811470 (interface slot 1, stdcall, one argument; ret 4). */
uint32_t EcoSectorAiObject::StorageFinish()
{
    return reinterpret_cast<EcoSectorAiObjectStorageCallFn>(0x1980B6C0u)(storage);
}

/* 0x198113C0 (interface slot 2, stdcall, five arguments; ret 0x14; returns 1). The second to fourth argument go into the
 * new object; the object (or null when the allocation failed) is added to the storage object, as the original does. */
uint32_t EcoSectorAiObject::AppendObject(int32_t secondArgumentValue, int32_t thirdArgumentValue, int32_t fourthArgumentValue)
{
    const int32_t packedValue = static_cast<int32_t>((static_cast<uint32_t>(fourthArgumentValue) << 16) +
                                                     static_cast<uint32_t>(thirdArgumentValue));
    void *memoryGoal = EconomyNew(0x70u);
    void *goal = nullptr;
    if (memoryGoal != nullptr) {
        goal = reinterpret_cast<EcoSectorAiObjectGoalConstructFn>(0x19807E60u)(memoryGoal, -1, 9, secondArgumentValue, packedValue, 0, 0);
    }
    reinterpret_cast<EcoSectorAiObjectStorageAddFn>(0x1980B840u)(storage, goal);
    return 1u;
}

/* Hook entry points: the original calling conventions, the members above do the work. */
EcoSectorAiObject *CC_THISCALL S4R_EcoSectorAiObject_DefaultConstruct(EcoSectorAiObject *self)
{
    EcoSectorAiObject *result = self->DefaultConstruct();
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorAiObject *CC_THISCALL S4R_EcoSectorAiObject_Initialize(EcoSectorAiObject *self, int32_t firstArgument, int32_t secondArgument,
                                                    int32_t thirdArgument, int32_t fourthArgument)
{
    EcoSectorAiObject *result = self->Initialize(firstArgument, secondArgument, thirdArgument, fourthArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoSectorAiObject_ReleaseMembers(EcoSectorAiObject *self)
{
    self->ReleaseMembers();
    S4R_NO_TAIL_JUMP();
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
