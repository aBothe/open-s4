/*
 * EcoSectorAiObject.hpp - the object that IAIEcoSectorAI::CreateEcoSectorAI hands to the game (one per eco sector of a
 * computer player; the original's table 0x19816284). The class and member names are guesses from the constructor
 * (0x19811220), the destructor body (0x19811330) and the slots. The virtuals keep the original's slot order: slot 0 is the
 * deleting destructor (0x198113A0).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORAIOBJECT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORAIOBJECT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "game/ecosector/IAIEcoManager.hpp"

namespace engine {
namespace economyai {

class EcoSectorAiObject final {
public:
    /* 0x19811220 (thiscall, four arguments; ret 0x10; returns this). Builds the parts A, B, C and the storage object, then
     * keeps the first two arguments. The exception frame of the constructor is not reproduced (cleanup of a failed
     * construction only). */
    EcoSectorAiObject(game::ecosector::IAIEcoManager *managerArgument, int32_t secondArgumentValue, int32_t thirdArgumentValue,
                      int32_t fourthArgumentValue);

    /* slot 0 (the body is 0x19811330): destroys and frees each part that exists: A, B, C, storage (the order of the
     * original) */
    virtual ~EcoSectorAiObject();

    /* slot 1 (0x19811470): runs the storage object's function 0x1980B6C0; the game ignores the result */
    virtual uint32_t StorageFinish();

    /* slot 2 (0x198113C0; returns 1; a fifth argument of the original is not read). Builds a demand record from the
     * arguments and gives it to the storage object. No caller in the game. */
    virtual uint32_t AppendObject(int32_t secondArgumentValue, int32_t thirdArgumentValue, int32_t fourthArgumentValue);

    /* slot 3 (0x19811450): the value at +0x20. No caller in the game (the storage reads the field). */
    virtual int32_t Value() const;

    /* slot 4 (0x19811460): stores the value at +0x20 */
    virtual void SetValue(int32_t newValue);

    void *storage;            /* +0x04: the EcoSectorStorage (0x7C bytes) */
    uint8_t unknownAt08[4];   /* +0x08: not named */
    void *partA;             /* +0x0C: the EcoNumberedNodeRegistry (0x1C bytes) */
    void *partB;              /* +0x10: one-byte object (EcoRecordTable) */
    void *partC;              /* +0x14: one-byte object (EcoProductionTable) */
    game::ecosector::IAIEcoManager *manager; /* +0x18: first constructor argument */
    int32_t secondArgument;   /* +0x1C: second constructor argument (guess) */
    int32_t value;            /* +0x20: read and written by slots 3 and 4 */
};

static_assert(offsetof(EcoSectorAiObject, storage) == 0x04, "EcoSectorAiObject::storage");
static_assert(offsetof(EcoSectorAiObject, partA) == 0x0C, "EcoSectorAiObject::partA");
static_assert(offsetof(EcoSectorAiObject, partB) == 0x10, "EcoSectorAiObject::partB");
static_assert(offsetof(EcoSectorAiObject, partC) == 0x14, "EcoSectorAiObject::partC");
static_assert(offsetof(EcoSectorAiObject, manager) == 0x18, "EcoSectorAiObject::manager");
static_assert(offsetof(EcoSectorAiObject, secondArgument) == 0x1C, "EcoSectorAiObject::secondArgument");
static_assert(offsetof(EcoSectorAiObject, value) == 0x20, "EcoSectorAiObject::value");
static_assert(sizeof(EcoSectorAiObject) == 0x24, "EcoSectorAiObject size");

} /* namespace economyai */
} /* namespace engine */

#endif
