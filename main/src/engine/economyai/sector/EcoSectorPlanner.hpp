/*
 * EcoSectorPlanner.hpp - the sector planner of EconomyAI.dll (vtable 0x19816298 of the original), an EcoActionQueue built from
 * an EcoSectorContext. The class name is a guess (the names of its functions and fields are unknown).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORPLANNER_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORPLANNER_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/sector/EcoSectorContext.hpp"

namespace engine {
namespace economyai {

class EcoSectorPlanner final : public EcoActionQueue {
public:
    /* 0x19811490 (thiscall, two arguments: context, variant; ret 8; returns this). Copies the values of the context, calls
     * the context object's interface slot 34 and keeps its result, then configures the index pairs with the variant.
     * The destructor (0x19811590) is that of the base. */
    EcoSectorPlanner(EcoSectorContext *context, int32_t variant);

    /* slot 0: BuildKindRecords(kind, part) */
    EcoListOwner *CandidatesOfAction(int32_t actionId, EcoListNode *part) override;
    /* slot 1 (0x198138A0, thiscall, four arguments of which the last two are not read; ret 0x10; returns st0) */
    double ScoreAction(int32_t code, const EcoListNode *part, int32_t maximize, int32_t mode) override;
    /* slot 2 (0x19813C90; ret 8): 2 for kind 2, else 1; the second argument is not read */
    int32_t CheckAction(int32_t kind, EcoListNode *part) override;
    /* slot 3 (0x198115A0): EcoPlannerDecision::Decide */
    EcoOwningListNode *RequirementsOfAction(int32_t kind, EcoListNode *part) override;
    /* slot 4 (0x19813CB0; ret 8): does nothing */
    void VisitAction(int32_t actionId, EcoListNode *part) override;
    /* slot 5 (0x19813CC0): returns 0 */
    int32_t UnusedSlot5() override;
    /* slot 6 (0x19813CD0; ret 4): does nothing */
    void UnusedSlot6(int32_t argument) override;
    /* slot 7 (0x19813D00; ret 8): step 1 queues a job for the request and returns the id that AddRecord gives; any other
     * step returns step - 1 */
    int32_t ApplyStep(int32_t step, EcoListNode *part) override;
    /* slot 8 (0x19813CF0; ret 8): does nothing */
    void UnusedSlot8(int32_t firstArgument, int32_t secondArgument) override;
    /* slot 9 (0x19813A80; ret 8): 2 for kinds 4, 5 and 8, else 0; the second argument is not read */
    int32_t ProbeAction(int32_t kind, EcoListNode *part) override;
    /* slot 10: ReadKindBNodeState(count, part) */
    int32_t ApplyAction(int32_t count, EcoListNode *part) override;

    /* 0x198140D0 (thiscall, four arguments; ret 0x10; returns st0): scores the kind B node of nodeId with the storage's
     * 0x1980E350; only the low byte of flagWord counts */
    double ScoreNode(int32_t code, int32_t nodeId, int32_t otherNodeId, uint32_t flagWord);

    /* 0x19811520 (thiscall, one argument: value; ret 4). Stores the value at +0x1C, then makes nine calls of the base class
     * function 0x19801170 (thiscall, two arguments: first, second) with the pairs (1,1) (2,2) (4,3) (8,8) (3,10) (5,4) (6,5)
     * (9,9) (10,11), in this order. */
    void ConfigureIndexPairs(int32_t value);

    /* 0x198130D0 (slot 0; thiscall, two arguments: kind, request; ret 8; returns the result list
     * in eax). Builds the production records of one kind (kinds 3 to 10; other kinds return the list at once). Its functions
     * and every branch are in EcoSectorPlanner_KindRecords.cpp, with the original's block addresses as labels. The exception
     * frame of the original is not reproduced: its state numbers are dropped, so a throw from a callee runs no cleanup. */
    void *BuildKindRecords(int32_t kind, EcoPlanRequest *request);

    /* 0x19813AA0 (slot 10; thiscall, two arguments: count,
     * request; ret 8; returns eax). Guess: the state of the kind-B node that the request's keys select. count must be 4, 5 or 8
     * (else 0). The request is read at +0x0C..+0x18 (its layout matches EcoPlanRequest, the second argument of
     * BuildKindRecords; that the argument is the same type is a guess from the layout). The linked id is configuredValue (+0x1C)
     * and the registry is valueOne (+0x2C, see above). Returns 0 when no node is found, else
     * EcoNodeRegistry::ReadNodeReference of the node's id. */
    int32_t ReadKindBNodeState(int32_t count, const EcoPlanRequest *request);

    /* 0x19813B00 (thiscall, two arguments: the demand or stock record, its six code slots; ret 8): zeroes the slots and puts
     * in the first one the code of what the record's product needs first (guess). See EcoSectorPlanner_RequiredCodes.cpp. */
    void FillRequiredCodes(const void *record, int32_t *codes);

    /* 0x19813BD0 (thiscall, five arguments; ret 0x14; returns eax): the point of the product code, x in the low and y in the
     * high 16 bits (guess); 0 for codes without one. The second and fourth argument are not read. */
    int32_t TargetPointOfProduct(int32_t code, int32_t unusedSecond, int32_t thirdValue, int32_t unusedFourth,
                                 int32_t fifthValue);

    int32_t unknownAt18;            /* +0x18: not written by the constructor */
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
     * object pointer there; Left as int32_t. */
    int32_t valueTwo;
    void *childResult;              /* +0x40: result of the childObject's interface slot 34 (guess) */
    int32_t unknownAt44;            /* +0x44: set to 0 by the constructor */
};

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
static_assert(sizeof(EcoSectorPlanner) == 0x48, "EcoSectorPlanner size");

} /* namespace economyai */
} /* namespace engine */

#endif
