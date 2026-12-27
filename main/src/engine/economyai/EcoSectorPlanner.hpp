/*
 * EcoSectorPlanner.hpp - an object of vtable 0x19816298 of EconomyAI.dll, built from an EcoSectorContext. The class name is a
 * guess (the names of its functions and fields are unknown). Its base class is built by 0x19801000 (outside this range); the
 * fields of the base are not known, so +0x04 to +0x1B are not named. Virtual slot 3 (0x198115A0, 6924 bytes) is not ported.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORPLANNER_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORPLANNER_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/EcoSectorContext.hpp"

namespace engine {
namespace economyai {

class EcoSectorPlanner {
public:
    /* vtable address written by the constructor and the destructor body */
    static constexpr uintptr_t kVtableAddress = 0x19816298u;

    /* 0x19811490 (thiscall, two arguments: context, variant; ret 8; returns this). Copies the values of the context, calls
     * the context object's interface slot 34 (offset 0x88, stdcall, one argument) and keeps its result, then configures the
     * index pairs with the variant. The exception frame is not reproduced (cleanup of a failed construction only). */
    EcoSectorPlanner *Construct(EcoSectorContext *context, int32_t variant);

    /* 0x19811520 (thiscall, one argument: value; ret 4). Stores the value at +0x1C, then makes nine calls of the base class
     * function 0x19801170 (thiscall, two arguments: first, second) with the pairs (1,1) (2,2) (4,3) (8,8) (3,10) (5,4) (6,5)
     * (9,9) (10,11), in this order. */
    void ConfigureIndexPairs(int32_t value);

    /* 0x19811590 (thiscall, no arguments; ret 0): sets the vtable and tail-jumps to the base destructor 0x198010A0. Returns
     * the eax of that destructor, as the jump leaves it. */
    uint32_t DestroyBody();

    /* +0x00: vtable kVtableAddress (not a C++ vtable: the class has no virtual functions) */
    void *vtable;
    /* +0x04..+0x1B: fields of the base class (0x19801000), not named */
    uint8_t unknownBaseFields[0x18];
    int32_t configuredValue;        /* +0x1C: the value of ConfigureIndexPairs (guess) */
    uint8_t unknownAt20[8];         /* +0x20..+0x27: not named */
    void *childObject;              /* +0x28: context->childObject (object with a vtable, guess) */
    int32_t valueOne;               /* +0x2C: context->valueOne (guess) */
    EcoSectorContext *context;      /* +0x30: the context argument (guess) */
    int32_t valueThree;             /* +0x34: context->valueThree (guess) */
    int32_t valueFour;              /* +0x38: context->valueFour (guess) */
    int32_t valueTwo;               /* +0x3C: context->valueTwo (guess) */
    void *childResult;              /* +0x40: result of the childObject's interface slot 34 (guess) */
    int32_t unknownAt44;            /* +0x44: set to 0 by the constructor */
};

static_assert(offsetof(EcoSectorPlanner, vtable) == 0x00, "EcoSectorPlanner::vtable");
static_assert(offsetof(EcoSectorPlanner, configuredValue) == 0x1C, "EcoSectorPlanner::configuredValue");
static_assert(offsetof(EcoSectorPlanner, childObject) == 0x28, "EcoSectorPlanner::childObject");
static_assert(offsetof(EcoSectorPlanner, valueOne) == 0x2C, "EcoSectorPlanner::valueOne");
static_assert(offsetof(EcoSectorPlanner, context) == 0x30, "EcoSectorPlanner::context");
static_assert(offsetof(EcoSectorPlanner, valueThree) == 0x34, "EcoSectorPlanner::valueThree");
static_assert(offsetof(EcoSectorPlanner, valueFour) == 0x38, "EcoSectorPlanner::valueFour");
static_assert(offsetof(EcoSectorPlanner, valueTwo) == 0x3C, "EcoSectorPlanner::valueTwo");
static_assert(offsetof(EcoSectorPlanner, childResult) == 0x40, "EcoSectorPlanner::childResult");
static_assert(offsetof(EcoSectorPlanner, unknownAt44) == 0x44, "EcoSectorPlanner::unknownAt44");

/* Hook entry points (the original calling conventions). */
EcoSectorPlanner *CC_THISCALL S4R_EcoSectorPlanner_Construct(EcoSectorPlanner *self, EcoSectorContext *context, int32_t variant);
void CC_THISCALL S4R_EcoSectorPlanner_ConfigureIndexPairs(EcoSectorPlanner *self, int32_t value);
uint32_t CC_THISCALL S4R_EcoSectorPlanner_DestroyBody(EcoSectorPlanner *self);

} /* namespace economyai */
} /* namespace engine */

#endif
