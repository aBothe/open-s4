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
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/sector/EcoSectorContext.hpp"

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

    /* 0x198130D0 (virtual slot 0 of vtable 0x19816298; thiscall, two arguments: kind, request; ret 8; returns the result list
     * in eax). Builds the production records of one kind (kinds 3 to 10; other kinds return the list at once). Its functions
     * and every branch are in EcoSectorPlanner_KindRecords.cpp, with the original's block addresses as labels. The exception
     * frame of the original is not reproduced: its state numbers are dropped, so a throw from a callee runs no cleanup. */
    void *BuildKindRecords(int32_t kind, EcoPlanRequest *request);

    /* 0x19813AA0 (virtual slot 10 of vtable 0x19816298, i.e. slot 15 of the 0x19816284 table; thiscall, two arguments: count,
     * request; ret 8; returns eax). Guess: the state of the kind-B node that the request's keys select. count must be 4, 5 or 8
     * (else 0). The request is read at +0x0C..+0x18 (its layout matches EcoPlanRequest, the second argument of
     * BuildKindRecords; that the argument is the same type is a guess from the layout). The linked id is configuredValue (+0x1C)
     * and the registry is valueOne (+0x2C, see above). Returns 0 when no node is found, else
     * EcoNodeRegistry::ReadNodeReference of the node's id. */
    int32_t ReadKindBNodeState(int32_t count, const EcoPlanRequest *request);

    /* 0x19811590 (thiscall, no arguments; ret 0): sets the vtable and tail-jumps to the base destructor 0x198010A0. Returns
     * the eax of that destructor, as the jump leaves it. */
    uint32_t DestroyBody();

    /* 0x19813B00 (thiscall, two arguments: the demand or stock record, its six code slots; ret 8): zeroes the slots and puts
     * in the first one the code of what the record's product needs first (guess). See EcoSectorPlanner_RequiredCodes.cpp. */
    void FillRequiredCodes(const void *record, int32_t *codes);

    /* 0x19813BD0 (thiscall, five arguments; ret 0x14; returns eax): the point of the product code, x in the low and y in the
     * high 16 bits (guess); 0 for codes without one. The second and fourth argument are not read. */
    int32_t TargetPointOfProduct(int32_t code, int32_t unusedSecond, int32_t thirdValue, int32_t unusedFourth,
                                 int32_t fifthValue);

    /* +0x00: vtable kVtableAddress (not a C++ vtable: the class has no virtual functions) */
    void *vtable;
    /* +0x04..+0x1B: fields of the base class (0x19801000), not named */
    uint8_t unknownBaseFields[0x18];
    int32_t configuredValue;        /* +0x1C: the value of ConfigureIndexPairs (guess) */
    int32_t rowIndex;               /* +0x20: row of the kind table at 0x19819CB8 (0x20-byte rows) that BuildKindRecords reads */
    int32_t status;                 /* +0x24: set to 1, 2 or 3 by BuildKindRecords before its allocations (meaning not known) */
    void *childObject;              /* +0x28: context->childObject (object with a vtable, guess) */
    /* +0x2C: context->valueOne (guess). CONFLICT: BuildKindRecords passes it as the this of EcoNodeRegistry (0x1980F6E0,
     * 0x1980FCD0) and of EcoSectorStorage::AddRecord (0x1980B840), so it is an object pointer there. Left as int32_t until
     * the context's type is known. */
    int32_t valueOne;
    EcoSectorContext *context;      /* +0x30: the context argument (guess) */
    int32_t valueThree;             /* +0x34: context->valueThree (guess) */
    int32_t valueFour;              /* +0x38: context->valueFour (guess) */
    /* +0x3C: context->valueTwo (guess). CONFLICT: BuildKindRecords passes it as the this of the function 0x1980A560, so it is an
     * object pointer there; EcoDecisionPlanner (same vtable) names +0x3C a state byte. Left as int32_t. */
    int32_t valueTwo;
    void *childResult;              /* +0x40: result of the childObject's interface slot 34 (guess) */
    int32_t unknownAt44;            /* +0x44: set to 0 by the constructor */
};

static_assert(offsetof(EcoSectorPlanner, vtable) == 0x00, "EcoSectorPlanner::vtable");
static_assert(offsetof(EcoSectorPlanner, configuredValue) == 0x1C, "EcoSectorPlanner::configuredValue");
static_assert(offsetof(EcoSectorPlanner, rowIndex) == 0x20, "EcoSectorPlanner::rowIndex");
static_assert(offsetof(EcoSectorPlanner, status) == 0x24, "EcoSectorPlanner::status");
static_assert(offsetof(EcoSectorPlanner, childObject) == 0x28, "EcoSectorPlanner::childObject");
static_assert(offsetof(EcoSectorPlanner, valueOne) == 0x2C, "EcoSectorPlanner::valueOne");
static_assert(offsetof(EcoSectorPlanner, context) == 0x30, "EcoSectorPlanner::context");
static_assert(offsetof(EcoSectorPlanner, valueThree) == 0x34, "EcoSectorPlanner::valueThree");
static_assert(offsetof(EcoSectorPlanner, valueFour) == 0x38, "EcoSectorPlanner::valueFour");
static_assert(offsetof(EcoSectorPlanner, valueTwo) == 0x3C, "EcoSectorPlanner::valueTwo");
static_assert(offsetof(EcoSectorPlanner, childResult) == 0x40, "EcoSectorPlanner::childResult");
static_assert(offsetof(EcoSectorPlanner, unknownAt44) == 0x44, "EcoSectorPlanner::unknownAt44");

/* Hook entry points (the original calling conventions). */
void CC_THISCALL S4R_EcoSectorPlanner_FillRequiredCodes(EcoSectorPlanner *self, const void *record, int32_t *codes);
int32_t CC_THISCALL S4R_EcoSectorPlanner_TargetPointOfProduct(EcoSectorPlanner *self, int32_t code, int32_t unusedSecond,
                                                              int32_t thirdValue, int32_t unusedFourth, int32_t fifthValue);
EcoSectorPlanner *CC_THISCALL S4R_EcoSectorPlanner_Construct(EcoSectorPlanner *self, EcoSectorContext *context, int32_t variant);
void CC_THISCALL S4R_EcoSectorPlanner_ConfigureIndexPairs(EcoSectorPlanner *self, int32_t value);
uint32_t CC_THISCALL S4R_EcoSectorPlanner_DestroyBody(EcoSectorPlanner *self);
void *CC_THISCALL S4R_EcoSectorPlanner_BuildKindRecords(EcoSectorPlanner *self, int32_t kind, EcoPlanRequest *request);
int32_t CC_THISCALL S4R_EcoSectorPlanner_ReadKindBNodeState(EcoSectorPlanner *self, int32_t count, const EcoPlanRequest *request);

} /* namespace economyai */
} /* namespace engine */

#endif
