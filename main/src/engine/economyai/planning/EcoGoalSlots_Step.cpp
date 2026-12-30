/*
 * EcoGoalSlots_Step.cpp - 0x198032A0 (slot 2 of the vtable 0x19816110), 0x19803670 and 0x19803B20 of EconomyAI.dll (see
 * EcoGoalSlots.hpp). The exception frame of 0x198032A0 (it frees its local vector) is not reproduced, and neither are its two
 * calls on the still empty vector (0x198051D0 copies an empty range, 0x19805180 does nothing).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoCandidateSearch.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "util/DwordVector.hpp"

namespace engine::economyai {

namespace {

constexpr int32_t kProductionBuildingKind = 2;
constexpr int32_t kBuildingKind9 = 9;

/* record keys with a case of their own in Step (byte table 0x19803480) */
constexpr int32_t kSettlerRequestKey = 0x12;

/* evaluator slot 70: the message that asks for count of a settler column (slots 32 and 33 are read in this order) */
void SendSettlerRequest(game::ecosector::IAIEcoManager &evaluator, uint32_t column, uint32_t count)
{
    const uint32_t first = static_cast<uint32_t>(evaluator.Slot32());
    const uint32_t second = static_cast<uint32_t>(evaluator.Slot33());
    evaluator.Slot70(0x13A3, second, column, first, count);
}

/* the keys that pass their shortfall to the target building */
bool IsShortfallKey(int32_t key)
{
    switch (key) {
    case 4:
    case kSettlerRequestKey:
    case 0x19:
    case 0x1B:
    case 0x1C:
    case 0x1D:
    case 0x1F:
        return true;
    default:
        return false;
    }
}

} /* namespace */

/* 0x198032A0 (thiscall, no arguments; ret 0; returns al). */
bool EcoGoalSlots::Step()
{
    util::DwordVector buildings{};
    Update(1);

    if (owner->CountKind2RecordsByKey54(0x15) == 0 && owner->CountKind2RecordsByKey54(0x14) > 0) {
        EconomyDelete(buildings.first);
        return true;
    }

    if (static_cast<int32_t>(owner->parent->evaluatorObject->Slot39(0x15)) > 0 && targetBuildingId == 0) {
        owner->parent->evaluatorObject->Slot40(0x15, &buildings);
        if (buildings.first != nullptr && buildings.last - buildings.first != 0 &&
            static_cast<uint8_t>(owner->parent->evaluatorObject->Slot19(buildings.first[0])) != 0)
            targetBuildingId = static_cast<int32_t>(buildings.first[0]);
    }

    for (EcoSlotRecord &record : records) {
        if (record.zeroedWordA <= record.zeroedWordB || !IsShortfallKey(record.key))
            continue;
        if (record.key == kSettlerRequestKey)
            SendSettlerRequest(*owner->parent->evaluatorObject, 3, 0);
        if (targetBuildingId != 0)
            owner->parent->evaluatorObject->Slot67(static_cast<uint32_t>(targetBuildingId), static_cast<uint32_t>(record.key),
                                                   static_cast<uint32_t>(record.zeroedWordA - record.zeroedWordB));
    }

    EconomyDelete(buildings.first);
    return false;
}

/* 0x19803670 (thiscall, one argument; ret 4). No caller reads eax. */
void EcoGoalSlots::Update(uint8_t markCounted)
{
    acceptedBuildingCount = 0;
    settlerCount2 = static_cast<int32_t>(owner->parent->evaluatorObject->Slot38(2));
    settlerCount3 = static_cast<int32_t>(owner->parent->evaluatorObject->Slot38(3));
    settlerCount1 = static_cast<int32_t>(owner->parent->evaluatorObject->Slot38(1));
    emptyBuildingCount40 = 0;
    emptyBuildingCount44 = 0;
    stockedBuildingCount = 0;
    if (targetBuildingId != 0 && owner->parent->evaluatorObject->Slot76(static_cast<uint32_t>(targetBuildingId)) == 0)
        targetBuildingId = 0;

    /* zeroedWordA collects what is wanted of a key, zeroedWordB what there is */
    for (EcoSlotRecord &record : records) {
        record.zeroedWordA = 0;
        record.zeroedWordB = static_cast<int32_t>(owner->parent->evaluatorObject->Slot36(static_cast<uint32_t>(record.key)));
    }

    /* one more of the key is wanted. bug of the original kept: an unknown key gives the index 11, whose count is the second
     * of fiveSlots */
    const auto countWanted = [this](int32_t key) {
        const int32_t index = FindRecordIndex(key);
        if (index < 11)
            ++records[index].zeroedWordA;
        else
            ++fiveSlots[1];
    };

    for (int32_t position = 0; position < owner->records->count; ++position) {
        EcoSectorRecord *node = reinterpret_cast<EcoSectorRecord *>(owner->records->FindByIndex(position));
        if (node->subKind == EcoSectorRecord::kExcludedSubKind)
            continue;

        if (node->kind == kBuildingKind9) {
            if (node->key34 == 1) {
                for (int32_t index = 0; index < 3; ++index)
                    records[index].zeroedWordA += static_cast<int32_t>(owner->parent->evaluatorObject->Slot15(
                        static_cast<uint32_t>(node->key2C), static_cast<uint32_t>(index)));
            } else {
                if (owner->parent->evaluatorObject->Slot76(static_cast<uint32_t>(node->key30)) == 0)
                    continue;
                ++acceptedBuildingCount;
                bool empty = true;
                for (int32_t index = 0; index < 3; ++index) {
                    const int32_t amount = static_cast<int32_t>(owner->parent->evaluatorObject->Slot16(
                        static_cast<uint32_t>(node->key30), static_cast<uint32_t>(index)));
                    records[index].zeroedWordA += amount;
                    if (amount > 0)
                        empty = false;
                }
                if (empty) {
                    ++emptyBuildingCount40;
                    ++emptyBuildingCount44;
                } else {
                    ++stockedBuildingCount;
                }
            }

            const int32_t wantedKey =
                EcoProductionTable::Record(EcoProductionTable::RowIndexTable()[node->key2C]).unknown24;
            if (wantedKey != 0) {
                EcoSectorRecord *producer = owner->FindKind2ByKeys2CAnd30(node->key30, node->key34);
                if (producer != nullptr && producer->isCounted == 0 && targetBuildingId != 0) {
                    if (markCounted != 0)
                        producer->isCounted = 1;
                    countWanted(wantedKey);
                }
            }
        }

        if (node->kind == kProductionBuildingKind && node->key30 == 3 &&
            owner->parent->evaluatorObject->Slot76(static_cast<uint32_t>(node->key2C)) != 0 && node->isCounted == 0 &&
            targetBuildingId != 0) {
            const int32_t wantedKey =
                EcoProductionTable::Record(EcoProductionTable::RowIndexTable()[node->key54]).unknown24;
            if (wantedKey != 0 &&
                static_cast<uint8_t>(owner->parent->evaluatorObject->Slot21(static_cast<uint32_t>(node->key2C))) == 0) {
                countWanted(wantedKey);
                if (markCounted != 0)
                    node->isCounted = 1;
            }
        }
    }

    int32_t wantedCount2 = 7;
    int32_t wantedCount3 = 7;
    if (owner->CountKind2ByKey54WhenKey30IsThree(0x15) != 0) {
        wantedCount3 = 15 - settlerCount3;
        wantedCount2 = 10 - settlerCount2;
        if (targetBuildingId != 0)
            owner->parent->evaluatorObject->Slot67(static_cast<uint32_t>(targetBuildingId), 0x1F,
                                                   static_cast<uint32_t>(wantedCount2 - settlerCount2));
        if (targetBuildingId != 0)
            owner->parent->evaluatorObject->Slot67(static_cast<uint32_t>(targetBuildingId), 0x12,
                                                   static_cast<uint32_t>(wantedCount3 - settlerCount3));
    }

    if (settlerCount2 < wantedCount2 && owner->parent->evaluatorObject->Slot37(2) == 0) {
        int32_t available = static_cast<int32_t>(owner->parent->evaluatorObject->Slot36(0x1F));
        if (available > 0) {
            if (available > 5)
                available = 5;
            SendSettlerRequest(*owner->parent->evaluatorObject, 2, static_cast<uint32_t>(available));
        } else if (targetBuildingId != 0) {
            owner->parent->evaluatorObject->Slot67(static_cast<uint32_t>(targetBuildingId), 0x1F,
                                                   static_cast<uint32_t>(wantedCount2 - settlerCount2));
        }
    }

    if (settlerCount3 < wantedCount3 && owner->parent->evaluatorObject->Slot37(3) == 0) {
        int32_t available = static_cast<int32_t>(owner->parent->evaluatorObject->Slot36(0x12)) - 2;
        if (available > 0) {
            if (available > 5)
                available = 5;
            SendSettlerRequest(*owner->parent->evaluatorObject, 3, static_cast<uint32_t>(available));
        }
    }

    /* a new request (state 0), then a waiting one (state 1): kept while its building is accepted and slot 17 is below 100 */
    for (int32_t state = 0; state <= 1; ++state) {
        if (requestState != state || requestBuildingId == 0)
            continue;
        if (owner->parent->evaluatorObject->Slot76(static_cast<uint32_t>(requestBuildingId)) != 0 &&
            static_cast<int32_t>(owner->parent->evaluatorObject->Slot17(static_cast<uint32_t>(requestBuildingId))) < 100)
            return;
        requestState = 2;
        requestColumn = 0;
        requestBuildingId = 0;
    }

    if (!SelectRequest())
        ReturnsFalse();
}

/* 0x19803B20 (thiscall, no arguments; ret 0; returns al). */
bool EcoGoalSlots::SelectRequest()
{
    const auto setRequest = [this](int32_t column) {
        requestState = 0;
        requestColumn = column;
        requestBuildingId = 0;
    };

    const int32_t shortfall = records[0].zeroedWordA - records[0].zeroedWordB;
    if (shortfall > 0) {
        if (shortfall > static_cast<int32_t>(owner->parent->evaluatorObject->Slot36(0x16)) && owner->CountKind2ByKey54WhenKey30IsThree(1) == 0) {
            setRequest(1);
            return true;
        }
        if (owner->CountKind2ByKey54WhenKey30IsThree(3) == 0) {
            setRequest(3);
            return true;
        }
    }
    if (records[1].zeroedWordB - records[1].zeroedWordA < 0 && owner->CountKind2ByKey54WhenKey30IsThree(4) == 0) {
        setRequest(4);
        return true;
    }

    if (requestColumn == 0)
        return false;

    int32_t amount = 0;
    if (requestBuildingId != 0) {
        amount = static_cast<int32_t>(owner->parent->evaluatorObject->Slot15(static_cast<uint32_t>(requestColumn), 1));
        owner->parent->evaluatorObject->Slot15(static_cast<uint32_t>(requestColumn), 0); /* result not used */
    } else if (owner->parent->evaluatorObject->Slot76(0) != 0) {
        amount = static_cast<int32_t>(owner->parent->evaluatorObject->Slot16(static_cast<uint32_t>(requestBuildingId), 1));
        owner->parent->evaluatorObject->Slot16(static_cast<uint32_t>(requestBuildingId), 0); /* result not used */
    }

    /* slot 36 is asked a second time when the first answer is not exceeded */
    if (amount > static_cast<int32_t>(owner->parent->evaluatorObject->Slot36(0x20)) ||
        amount > static_cast<int32_t>(owner->parent->evaluatorObject->Slot36(0x20)))
        EcoCandidateSearch::ReleaseSurplusObject(*owner);
    return false;
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoGoalSlots_Step(EcoGoalSlots *self)
{
    const bool result = self->Step();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoGoalSlots_Update(EcoGoalSlots *self, uint8_t markCounted)
{
    self->Update(markCounted);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_EcoGoalSlots_SelectRequest(EcoGoalSlots *self)
{
    const bool result = self->SelectRequest();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
