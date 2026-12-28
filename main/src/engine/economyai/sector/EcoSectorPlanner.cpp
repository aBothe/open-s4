/*
 * EcoSectorPlanner.cpp - EcoSectorPlanner of EconomyAI.dll (vtable 0x19816298): constructor (0x19811490), ConfigureIndexPairs
 * (0x19811520) and the destructor body (0x19811590). Base class functions (0x19801000, 0x198010A0, 0x19801170) and the
 * child object's interface slot 34 are called by their original addresses.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"

namespace engine {
namespace economyai {

namespace {

/* 0x19801000 (thiscall, no arguments; ret 0): constructor of the base class, called before the vtable is set. */
using EcoSectorPlannerBaseConstructFn = void(CC_THISCALL *)(void *self);

/* 0x198010A0 (thiscall, no arguments; ret 0): destructor of the base class. Its eax is kept by the destructor body. */
using EcoSectorPlannerBaseDestructFn = uint32_t(CC_THISCALL *)(void *self);

/* 0x19801170 (thiscall, two arguments: first, second; ret 8): a base class function that the configuration calls. */
using EcoSectorPlannerIndexPairFn = void(CC_THISCALL *)(void *self, int32_t first, int32_t second);

/* Interface slot 34 (offset 0x88) of the child object: stdcall, one argument (the object); its eax is the result. */
using EcoSectorPlannerChildSlotFn = void *(CC_STDCALL *)(void *self);

/* 0x19801170 with one pair: the base class function, called on the planner. */
void AddIndexPair(EcoSectorPlanner *self, int32_t first, int32_t second)
{
    reinterpret_cast<EcoSectorPlannerIndexPairFn>(0x19801170u)(self, first, second);
}

} /* namespace */

/* 0x19811490 (thiscall, two arguments: context, variant; ret 8; returns this). */
EcoSectorPlanner *EcoSectorPlanner::Construct(EcoSectorContext *contextArgument, int32_t variant)
{
    reinterpret_cast<EcoSectorPlannerBaseConstructFn>(0x19801000u)(this);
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

/* 0x19811590 (thiscall, no arguments; ret 0): the vtable store, then the base destructor by a jump (the eax it leaves is
 * returned). */
uint32_t EcoSectorPlanner::DestroyBody()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    return reinterpret_cast<EcoSectorPlannerBaseDestructFn>(0x198010A0u)(this);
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
