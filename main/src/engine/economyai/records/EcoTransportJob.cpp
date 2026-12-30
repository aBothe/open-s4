/*
 * EcoTransportJob.cpp - the record of kind 9 of EconomyAI.dll (see EcoTransportJob.hpp). Review is in EcoTransportJob_Step.cpp.
 * The destructor 0x198040D0 only stores the base vtable.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoTransportJob.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

constexpr int32_t kNoBuildingState = 1;

} /* namespace */

/* 0x19804040 (thiscall, seven arguments, ret 0x1C; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; the arguments are stored at +0x2C (1), +0x48 (2), +0x3C (3), +0x40 (4), +0x44 (5),
 *   +0x30 (6), +0x34 (7); +0x54 = (argument6 != 0); +0x38 = 4; +0x10 = 9; +0x14 = 2; +0x50 and +0x55 = 0; mov eax,esi; ret 0x1C */
EcoTransportJob::EcoTransportJob(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument, int32_t fourthArgument,
                                 int32_t fifthArgument, int32_t sixthArgument, int32_t seventhArgument)
{
    productId = firstArgument;
    argument2 = secondArgument;
    cellX = thirdArgument;
    cellY = fourthArgument;
    packedPoint = fifthArgument;
    buildingId = sixthArgument;
    buildingState = seventhArgument;
    modeTaskChecked = sixthArgument != 0 ? 1 : 0;
    step = 4;
    kind = 9;
    subKind = 2;
    countdown = 0;
    shortfallAsked = 0;
}

/* 0x19804300 (thiscall, no arguments; ret 0; returns al = 1): jump table 0x198043BC has seven entries, index = step - 1. Step 2
 * and every other value only return. */
bool EcoTransportJob::Execute()
{
    switch (static_cast<uint32_t>(step) - 1u) {
    case 0: {
        /* step 1: the packed point (x low, y high) is passed to the evaluator's slot 25 with the product */
        const uint32_t x = static_cast<uint32_t>(packedPoint) & 0xFFFFu;
        const int32_t y = packedPoint >> 16;
        owner->parent->evaluatorObject->Slot25(static_cast<uint32_t>(productId), x, static_cast<uint32_t>(y));
        step = 2;
        return true;
    }
    case 2:
        /* step 3 */
        owner->ReplaceKind2Keys(buildingId, 0, 2);
        step = 4;
        return true;
    case 3:
        /* step 4 */
        owner->parent->evaluatorObject->Slot69(static_cast<uint32_t>(buildingId));
        step = 5;
        return true;
    case 4:
        /* step 5: the same call as step 4 (listing 0x19804382) */
        owner->parent->evaluatorObject->Slot69(static_cast<uint32_t>(buildingId));
        step = 4;
        return true;
    case 5:
        /* step 6 */
        step = 7;
        return true;
    case 6:
        /* step 7 */
        subKind = kExcludedSubKind;
        return true;
    default:
        return true;
    }
}

/* 0x198043E0 (thiscall, ret 0; returns al) */
bool EcoTransportJob::IsReadyToStart()
{
    if (buildingState == kNoBuildingState)
        return true;
    const uint8_t accepted = owner->parent->evaluatorObject->Slot76(static_cast<uint32_t>(buildingId));
    if (accepted == 0)
        subKind = kExcludedSubKind;
    return accepted != 0;
}

/* 0x19804410 (thiscall, ret 0; returns al):
 *   mov eax,[ecx+0x44]; ... mov edi,eax; sar edi,0x10; and eax,0xffff; slot9(evaluator, product, eax, edi) */
bool EcoTransportJob::TryStart()
{
    const uint32_t x = static_cast<uint32_t>(packedPoint) & 0xFFFFu;
    const int32_t y = packedPoint >> 16;
    return owner->parent->evaluatorObject->Slot9(static_cast<uint32_t>(productId), x, static_cast<uint32_t>(y));
}

} /* namespace engine::economyai */
