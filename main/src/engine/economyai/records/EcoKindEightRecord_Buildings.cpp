/*
 * EcoKindEightRecord_Buildings.cpp - 0x19805630 and 0x198057F0 of EconomyAI.dll: the two walks of EcoKindEightRecord over the
 * lists that the evaluator's slot 40 gives for the codes 0x28, 0x29 and 0x2A (see EcoKindEightRecord.hpp). The buffer of the
 * list is grown by the game and freed with the DLL's operator delete. The exception frames are not reproduced. The calls of
 * the empty function 0x19805180 and the copy loops over empty ranges are left out.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoKindEightRecord.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "util/DwordVector.hpp"

namespace engine::economyai {

namespace {

constexpr int32_t kCodeCount = 3;
/* added to the evaluator's slot 71 before it is taken from slot 72 */
constexpr int32_t kSpareReserve = 0x32;
/* a listed id whose slot 17 value is below this clears the ready flag (guess: a percentage) */
constexpr int32_t kFullSlot17Value = 100;

} /* namespace */

/* 0x19805630 (thiscall, no arguments; ret 0; returns al): when slot72 - (slot71 + 50) is above the slot 22 count of a code, and
 * the slot 39 value of the code is above 0, the first id of the code's list is asked with slot 19; the first one accepted gets
 * slot 26 and the answer is true. */
bool EcoKindEightRecord::OrderFirstEligibleBuilding()
{
    util::DwordVector buildings{};

    const uint32_t reserved = owner->parent->evaluatorObject->Slot71() + static_cast<uint32_t>(kSpareReserve);
    const int32_t spare = static_cast<int32_t>(owner->parent->evaluatorObject->Slot72() - reserved);

    int32_t counts[kCodeCount];
    counts[0] = static_cast<int32_t>(owner->parent->evaluatorObject->Slot22(0x28));
    counts[1] = static_cast<int32_t>(owner->parent->evaluatorObject->Slot22(0x29));
    counts[2] = static_cast<int32_t>(owner->parent->evaluatorObject->Slot22(0x2A));
    const uint32_t codes[kCodeCount] = {0x28, 0x29, 0x2A};

    for (int32_t i = 0; i < kCodeCount; ++i) {
        if (spare <= counts[i])
            continue;
        if (static_cast<int32_t>(owner->parent->evaluatorObject->Slot39(codes[i])) <= 0)
            continue;
        buildings.last = buildings.first;
        owner->parent->evaluatorObject->Slot40(codes[i], &buildings);
        if (buildings.first == nullptr || (buildings.last - buildings.first) == 0)
            continue;
        if (static_cast<uint8_t>(owner->parent->evaluatorObject->Slot19(buildings.first[0])) != 0) {
            owner->parent->evaluatorObject->Slot26(buildings.first[0]);
            EconomyDelete(buildings.first);
            return true;
        }
    }

    EconomyDelete(buildings.first);
    return false;
}

/* 0x198057F0 (thiscall, no arguments; ret 0; returns al): the lists of the three codes are appended to one vector (it is not
 * cleared between the codes, so earlier ids are asked again). An id with slot 17 below 100 or slot 23 above 0 clears the byte at
 * +0x3C. The result is that byte; nothing here sets it. */
bool EcoKindEightRecord::ClearReadyFlagForWeakBuildings()
{
    util::DwordVector buildings{};
    const uint32_t codes[kCodeCount] = {0x28, 0x29, 0x2A};

    for (int32_t code = 0; code < kCodeCount; ++code) {
        owner->parent->evaluatorObject->Slot40(codes[code], &buildings);
        for (uint32_t i = 0;; ++i) {
            if (buildings.first == nullptr || i >= static_cast<uint32_t>(buildings.last - buildings.first))
                break;
            if (static_cast<int32_t>(owner->parent->evaluatorObject->Slot17(buildings.first[i])) < kFullSlot17Value ||
                static_cast<int32_t>(owner->parent->evaluatorObject->Slot23(buildings.first[i])) > 0)
                BuildingsReadyFlag() = 0;
        }
    }

    const uint8_t ready = BuildingsReadyFlag();
    EconomyDelete(buildings.first);
    return ready != 0;
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoKindEightRecord_OrderFirstEligibleBuilding(EcoKindEightRecord *self)
{
    const bool result = self->OrderFirstEligibleBuilding();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoKindEightRecord_ClearReadyFlagForWeakBuildings(EcoKindEightRecord *self)
{
    const bool result = self->ClearReadyFlagForWeakBuildings();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
