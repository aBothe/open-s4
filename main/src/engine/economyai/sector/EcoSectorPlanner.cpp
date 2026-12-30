/*
 * EcoSectorPlanner.cpp - EcoSectorPlanner of EconomyAI.dll (vtable 0x19816298): constructor (0x19811490), ConfigureIndexPairs
 * (0x19811520) and the destructor body (0x19811590). The base class is EcoActionQueue. The
 * child object's interface slot 34 is a call through its table.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"

namespace engine {
namespace economyai {

namespace {

/* Interface slot 34 (offset 0x88) of the child object: stdcall, one argument (the object); its eax is the result. */
using EcoSectorPlannerChildSlotFn = void *(CC_STDCALL *)(void *self);

/* 0x19801170 with one pair: the base class function, called on the planner. */
void AddIndexPair(EcoSectorPlanner *self, int32_t first, int32_t second)
{
    reinterpret_cast<EcoActionQueue *>(self)->AppendAction(first, second);
}

} /* namespace */

/* 0x19811490 (thiscall, two arguments: context, variant; ret 8; returns this). */
EcoSectorPlanner *EcoSectorPlanner::Construct(EcoSectorContext *contextArgument, int32_t variant)
{
    reinterpret_cast<EcoActionQueue *>(this)->Construct();
    vtable = reinterpret_cast<void *>(kVtableAddress);
    context = contextArgument;
    childObject = contextArgument->childObject;
    valueOne = contextArgument->valueOne;
    valueThree = contextArgument->valueThree;
    valueFour = contextArgument->valueFour;
    valueTwo = contextArgument->valueTwo;
    childResult = reinterpret_cast<EcoSectorPlannerChildSlotFn>(VFUNC(childObject, 34))(childObject);
    unknownAt44 = 0;
    ConfigureIndexPairs(variant);
    return this;
}

/* 0x19811520 (thiscall, one argument: value; ret 4). The nine pairs are the original's calls, in the same order. */
void EcoSectorPlanner::ConfigureIndexPairs(int32_t value)
{
    configuredValue = value;
    AddIndexPair(this, 1, 1);
    AddIndexPair(this, 2, 2);
    AddIndexPair(this, 4, 3);
    AddIndexPair(this, 8, 8);
    AddIndexPair(this, 3, 10);
    AddIndexPair(this, 5, 4);
    AddIndexPair(this, 6, 5);
    AddIndexPair(this, 9, 9);
    AddIndexPair(this, 10, 11);
}

/* 0x19811590 (thiscall, no arguments; ret 0): the vtable store, then the base destructor by a jump. The eax it leaves has
 * no meaning and no caller reads it: 0 here. */
uint32_t EcoSectorPlanner::DestroyBody()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    reinterpret_cast<EcoActionQueue *>(this)->DestructBody();
    return 0;
}

/* Hook entry points: the original calling conventions, the members above do the work. */
EcoSectorPlanner *CC_THISCALL S4R_EcoSectorPlanner_Construct(EcoSectorPlanner *self, EcoSectorContext *context, int32_t variant)
{
    EcoSectorPlanner *result = self->Construct(context, variant);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoSectorPlanner_ConfigureIndexPairs(EcoSectorPlanner *self, int32_t value)
{
    self->ConfigureIndexPairs(value);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_EcoSectorPlanner_DestroyBody(EcoSectorPlanner *self)
{
    uint32_t result = self->DestroyBody();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
