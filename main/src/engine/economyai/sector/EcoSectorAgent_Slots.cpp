/*
 * EcoSectorAgent_Slots.cpp - the three constant-result virtual slots of EcoSectorAgent (vtable 0x1981609C, slots 57, 66 and 72):
 * each one is `mov al, 1; ret`. The thunks at the bottom keep the original calling convention (thiscall, ret 0).
 */
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorAgent.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/sector/EcoEconomyObject.hpp"
#include "engine/economyai/records/EcoProductionRecord.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"

namespace engine::economyai {

/* 0x19804FD0 (thiscall, no arguments; ret 0): mov al,1; ret */
bool EcoSectorAgent::ReturnsTrueSlot57()
{
    return true;
}

/* 0x19805470 (thiscall, no arguments; ret 0): mov al,1; ret */
bool EcoSectorAgent::ReturnsTrueSlot66()
{
    return true;
}

/* 0x19805CC0 (thiscall, no arguments; ret 0): mov al,1; ret */
bool EcoSectorAgent::ReturnsTrueSlot72()
{
    return true;
}

namespace {

/* Slot 25 of the evaluator's vtable (VFUNC index 25 = the original offset 0x64): stdcall with four arguments (the evaluator,
 * the key, x, y); no result is read by the caller. Its name is not known. */
using EvaluatorStdcallVoidKeyAndPointFn = void(CC_STDCALL *)(void *evaluator, int32_t key, int32_t x, int32_t y);

/* Slot 69 of the evaluator's vtable (see EcoSectorAgent.cpp): stdcall, the evaluator and one key. */
using EvaluatorStdcallVoidKeyFn = void(CC_STDCALL *)(void *evaluator, int32_t key);

} /* namespace */

/* 0x19804300 (thiscall, no arguments; ret 0; returns al = 1): one step of the state machine at +0x38. The state is the dword
 * at +0x38 (1..7; the listing's jump table at 0x198043BC has seven entries, index = state - 1). State 2 and every other value
 * only return. The step name is a guess. */
bool EcoSectorAgent::RunStateStep()
{
    const uint32_t stateIndex = static_cast<uint32_t>(endOrCounter38) - 1u;
    if (stateIndex > 6u)
        return true;

    switch (stateIndex) {
    case 0: {
        /* state 1: the packed point at +0x44 (x low, y high) is passed to the evaluator's slot 25 with the key at +0x2C */
        const int32_t packedPoint = static_cast<int32_t>(reinterpret_cast<uintptr_t>(vectorABegin44));
        const int32_t x = static_cast<int32_t>(static_cast<uint32_t>(packedPoint) & 0xFFFFu);
        const int32_t y = packedPoint >> 16;
        void *evaluator = storage->parent->evaluatorObject;
        reinterpret_cast<EvaluatorStdcallVoidKeyAndPointFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 25)))(evaluator, key2C, x, y);
        endOrCounter38 = 2;
        return true;
    }
    case 1:
        return true;
    case 2:
        /* state 3: ReplaceKind2Keys(mode, 0, 2) on the storage; the mode is the dword at +0x30 */
        storage->ReplaceKind2Keys(modeAt30, 0, 2);
        endOrCounter38 = 4;
        return true;
    case 3: {
        /* state 4: the evaluator's slot 69 with the mode; the state becomes 5 */
        void *evaluator = storage->parent->evaluatorObject;
        reinterpret_cast<EvaluatorStdcallVoidKeyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 69)))(evaluator, modeAt30);
        endOrCounter38 = 5;
        return true;
    }
    case 4: {
        /* state 5: the same call as state 4, the state becomes 4 (listing 0x19804382) */
        void *evaluator = storage->parent->evaluatorObject;
        reinterpret_cast<EvaluatorStdcallVoidKeyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 69)))(evaluator, modeAt30);
        endOrCounter38 = 4;
        return true;
    }
    case 5:
        /* state 6: the state becomes 7 */
        endOrCounter38 = 7;
        return true;
    case 6:
        /* state 7: the phase becomes 3 */
        phase14 = 3;
        return true;
    default:
        return true;
    }
}

/* 0x1980F8D0 (ContainsKindSevenNode: thiscall on the storage, no arguments; ret 0; returns al). */
using StorageContainsKindSevenFn = bool(CC_THISCALL *)(void *storage);

/* 0x19807560 (thiscall, no arguments; ret 0; returns al = 1): when the storage holds no kind 7 node, a 0x74-byte EcoGoalPlan is
 * built from (idAt0C, 0, key2C) (a null block is passed on as it is), added to the storage with AddRecord and its result is
 * stored at +0x20. The exception frame of the original is not reproduced. The name is a guess. */
bool EcoSectorAgent::AddGoalPlanWithoutKindSeven()
{
    if (!reinterpret_cast<StorageContainsKindSevenFn>(static_cast<uintptr_t>(0x1980F8D0u))(storage)) {
        EcoGoalPlan *plan = nullptr;
        void *block = EconomyNew(0x74);
        if (block != nullptr)
            plan = static_cast<EcoGoalPlan *>(block)->Construct(idAt0C, 0, key2C);
        valueAt20 = storage->AddRecord(reinterpret_cast<EcoSectorRecord *>(plan));
    }
    return true;
}

/* Slot 73 of the evaluator's vtable (VFUNC index 73 = the original offset 0x124): stdcall with the evaluator as its one argument;
 * returns eax. The name is not known. */
using EvaluatorStdcallIntNoKeyFn = int32_t(CC_STDCALL *)(void *evaluator);

/* 0x19805DF0 (thiscall, one argument: the key; ret 4; returns eax): the evaluator's slot 73 gives a threshold; the economy object's
 * lookup is then run with the storage's kind as key1, the argument as key2, flag 0 and that threshold. The name is a guess. */
int32_t EcoSectorAgent::LookupKindEntry(int32_t key)
{
    void *evaluator = storage->parent->evaluatorObject;
    const int32_t threshold = reinterpret_cast<EvaluatorStdcallIntNoKeyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 73)))(evaluator);
    EcoEconomyObject *economy = static_cast<EcoEconomyObject *>(storage->economyObject);
    return economy->FindEntryResult(storage->kind, key, 0, threshold);
}

namespace {

/* The distance of two packed points' differences (the formula of PackedPointDistance in EcoSectorAgent.cpp, kept here as a copy). */
int32_t PackedDifferenceDistance(int32_t dx, int32_t dy)
{
    const int32_t absoluteX = dx < 0 ? -dx : dx;
    const int32_t absoluteY = dy < 0 ? -dy : dy;
    if ((dx ^ dy) < 0)
        return absoluteX + absoluteY;
    return absoluteX > absoluteY ? absoluteX : absoluteY;
}

} /* namespace */

/* 0x19806930 (thiscall, no arguments; ret 0; returns eax). The row of the production table for (kind, state54) (index
 * kind * 83 + state54 into RowIndexTable) gives a record with two dwords read here as kind and productId. For state54 1 and
 * 4..6 the result is kind + 2 * (distance * productId), where distance is the distance of the packed points at +0x44 and +0x48
 * (x low, y high); for other states the result is kind. Both dwords are named after the table's record fields. The name is a
 * guess. */
int32_t EcoSectorAgent::StateProductionValue()
{
    const int32_t state = state54;
    const int32_t row = EcoProductionTable::RowIndexTable()[storage->kind * 83 + state];
    const EcoProductionRecord &record = EcoProductionTable::Record(row);
    const bool distanceStates = state == 1 || (state > 3 && state <= 6);
    if (!distanceStates)
        return record.kind;

    const int32_t from = static_cast<int32_t>(reinterpret_cast<uintptr_t>(vectorABegin44));
    const int32_t to = static_cast<int32_t>(reinterpret_cast<uintptr_t>(vectorAEnd48));
    const int32_t fromX = static_cast<int32_t>(static_cast<uint32_t>(from) & 0xFFFFu);
    const int32_t fromY = from >> 16;
    const int32_t toX = static_cast<int32_t>(static_cast<uint32_t>(to) & 0xFFFFu);
    const int32_t toY = to >> 16;
    const int32_t distance = PackedDifferenceDistance(toX - fromX, toY - fromY);
    return static_cast<int32_t>(static_cast<uint32_t>(record.kind)
                                + 2u * static_cast<uint32_t>(distance) * static_cast<uint32_t>(record.productId));
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoSectorAgent_RunStateStep(EcoSectorAgent *self)
{
    const bool result = self->RunStateStep();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorAgent_AddGoalPlanWithoutKindSeven(EcoSectorAgent *self)
{
    const bool result = self->AddGoalPlanWithoutKindSeven();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorAgent_LookupKindEntry(EcoSectorAgent *self, int32_t key)
{
    const int32_t result = self->LookupKindEntry(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorAgent_StateProductionValue(EcoSectorAgent *self)
{
    const int32_t result = self->StateProductionValue();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorAgent_ReturnsTrueSlot57(EcoSectorAgent *self)
{
    const bool result = self->ReturnsTrueSlot57();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorAgent_ReturnsTrueSlot66(EcoSectorAgent *self)
{
    const bool result = self->ReturnsTrueSlot66();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorAgent_ReturnsTrueSlot72(EcoSectorAgent *self)
{
    const bool result = self->ReturnsTrueSlot72();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
