/*
 * EcoGoalPlan_Destructor.cpp - the destructor of EcoGoalPlan (0x19804A10, thiscall, no arguments; ret 0). The SEH frame of the
 * listing is not reproduced: it only restores the frame on the normal path.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* 0x19804A10: the original's frees are in this order: the object at +0x2C (its deleting destructor, flag 1), the block at +0x44,
 * then the block at +0x34. The two stores to +0x38 and +0x48 made before the frees are overwritten by the clears after them, so
 * they are not kept. The copy loops of the listing compare a value with itself and never run. */
EcoGoalPlan::~EcoGoalPlan()
{
    if (candidates != nullptr)
        delete candidates;

    EconomyDelete(secondVector.begin);
    secondVector.begin = nullptr;
    secondVector.end = nullptr;
    secondVector.capacityEnd = nullptr;

    EconomyDelete(firstVector.begin);
    firstVector.begin = nullptr;
    firstVector.end = nullptr;
    firstVector.capacityEnd = nullptr;
}

} /* namespace engine::economyai */
