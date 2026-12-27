/*
 * EcoSectorAiObject.hpp - the object of vtable 0x19816284 that IAIEcoSectorAI::CreateEcoSectorAI hands to the exe (one per eco
 * sector of a computer player). Interface slots 0 to 4 are stdcall with the object as the first stack argument (the
 * original's COM-style slots). The class and member names are guesses from the constructor (0x19811220), the destructor body
 * (0x19811330) and the slots; the parts A, B, C and the storage are objects built by functions outside this range.
 * Slot 0 of this vtable is the deleting destructor (0x198113A0): it deletes the object too.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORAIOBJECT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORAIOBJECT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

class EcoSectorAiObject {
public:
    /* vtable address written by the constructors and the destructor body */
    static constexpr uintptr_t kVtableAddress = 0x19816284u;

    /* 0x19811220 (thiscall, four arguments; ret 0x10; returns this). Builds the parts A, B, C and the storage object, then
     * keeps the first two arguments. The exception frame of the constructor is not reproduced (cleanup of a failed
     * construction only). */
    EcoSectorAiObject *Initialize(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument, int32_t fourthArgument);

    /* 0x19811330 (thiscall, no arguments; ret 0). Sets the vtable, then destroys and frees each part that exists: A, B, C,
     * storage (the order of the original). */
    void ReleaseMembers();

    /* 0x19811470 (interface slot 1, stdcall, one argument; ret 4). Calls the storage object's function 0x1980B6C0 and
     * returns the eax of that call (the original leaves it in eax). */
    uint32_t StorageFinish();

    /* 0x198113C0 (interface slot 2, stdcall, five arguments; ret 0x14; returns 1). The fifth argument is not read.
     * Builds an object of 0x70 bytes from the second to fourth argument and gives it to the storage object (0x1980B840). */
    uint32_t AppendObject(int32_t secondArgument, int32_t thirdArgument, int32_t fourthArgument);

    /* 0x19811450 (interface slot 3, stdcall, ret 4): the value at +0x20. */
    int32_t Value() const { return value; }

    /* 0x19811460 (interface slot 4, stdcall, two arguments; ret 8): stores the value at +0x20. */
    void SetValue(int32_t newValue) { value = newValue; }

    /* 0x19811210 (thiscall, no arguments; ret 0; returns this): default constructor, sets the vtable and the value. */
    EcoSectorAiObject *DefaultConstruct();

    void *vtable;             /* +0x00: vtable kVtableAddress (not a C++ vtable: the class has no virtual functions) */
    void *storage;            /* +0x04: 0x7C-byte object (built by 0x1980B5E0, finished by 0x1980B370, deleted in ReleaseMembers) */
    uint8_t unknownAt08[4];   /* +0x08: not named */
    void *partA;             /* +0x0C: 0x1C-byte object (constructor 0x19809D10) */
    void *partB;              /* +0x10: one-byte object (constructor 0x19808F80) */
    void *partC;              /* +0x14: one-byte object (constructor 0x198092F0) */
    int32_t firstArgument;    /* +0x18: first constructor argument (guess) */
    int32_t secondArgument;   /* +0x1C: second constructor argument (guess) */
    int32_t value;            /* +0x20: read and written by interface slots 3 and 4 */
};

static_assert(offsetof(EcoSectorAiObject, vtable) == 0x00, "EcoSectorAiObject::vtable");
static_assert(offsetof(EcoSectorAiObject, storage) == 0x04, "EcoSectorAiObject::storage");
static_assert(offsetof(EcoSectorAiObject, partA) == 0x0C, "EcoSectorAiObject::partA");
static_assert(offsetof(EcoSectorAiObject, partB) == 0x10, "EcoSectorAiObject::partB");
static_assert(offsetof(EcoSectorAiObject, partC) == 0x14, "EcoSectorAiObject::partC");
static_assert(offsetof(EcoSectorAiObject, firstArgument) == 0x18, "EcoSectorAiObject::firstArgument");
static_assert(offsetof(EcoSectorAiObject, secondArgument) == 0x1C, "EcoSectorAiObject::secondArgument");
static_assert(offsetof(EcoSectorAiObject, value) == 0x20, "EcoSectorAiObject::value");
static_assert(sizeof(EcoSectorAiObject) == 0x24, "EcoSectorAiObject size");

/* Hook entry points (the original calling conventions). */
EcoSectorAiObject *CC_THISCALL S4R_EcoSectorAiObject_DefaultConstruct(EcoSectorAiObject *self);
EcoSectorAiObject *CC_THISCALL S4R_EcoSectorAiObject_Initialize(EcoSectorAiObject *self, int32_t firstArgument, int32_t secondArgument,
                                                    int32_t thirdArgument, int32_t fourthArgument);
void CC_THISCALL S4R_EcoSectorAiObject_ReleaseMembers(EcoSectorAiObject *self);
void CC_STDCALL S4R_EcoSectorAiObject_DestroyAndFree(EcoSectorAiObject *self);
uint32_t CC_STDCALL S4R_EcoSectorAiObject_StorageFinish(EcoSectorAiObject *self);
uint32_t CC_STDCALL S4R_EcoSectorAiObject_AppendObject(EcoSectorAiObject *self, int32_t secondArgument, int32_t thirdArgument,
                                                 int32_t fourthArgument, int32_t unusedFifthArgument);
int32_t CC_STDCALL S4R_EcoSectorAiObject_GetValue(EcoSectorAiObject *self);
void CC_STDCALL S4R_EcoSectorAiObject_SetValue(EcoSectorAiObject *self, int32_t newValue);

} /* namespace economyai */
} /* namespace engine */

#endif
