/*
 * EcoSectorAgent.cpp - UpdateEntries (0x19804B10) and ChooseAction (0x19806060) of the object in EcoSectorAgent.hpp, followed
 * by their thunks. The bodies follow the listings branch by branch. Callees are called by address through the aliases below
 * (each names the original address and the calling convention); the calls that are members of the ported classes use them.
 * The exception frames of the original are not reproduced; the stores to the frame that only keep the frame state are left out.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/planning/EcoBudgetEstimate.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/records/EcoProductionRecord.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/sector/EcoSectorAgent.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* ---- callee aliases (the original address is in each comment) ---- */

/* 0x1980DCF0 (thiscall on the storage, two arguments x, y; ret 8; returns the packed point of the cell). */
using StoragePackedPointFn = int32_t(CC_THISCALL *)(void *storage, int32_t x, int32_t y);

/* 0x19813EF0 (thiscall on an EcoAllocatedRecord, one argument: an estimate; ret 4). Inserts the estimate into the record's list. */
using AllocatedRecordInsertFn = void(CC_THISCALL *)(void *record, void *estimate);

/* 0x198046E0 (thiscall on the kind 6 record, one argument: the agent; ret 4; returns bool). */
using KindSixRecordCheckFn = bool(CC_THISCALL *)(void *kindSixRecord, EcoSectorAgent *agent);

/* 0x198069F0 (thiscall on the agent, no arguments; ret 0). Name not known. */
using AgentStepFn = void(CC_THISCALL *)(EcoSectorAgent *agent);

/* 0x19806930 (thiscall on the agent, no arguments; ret 0; returns eax). Name not known. */
using AgentValueFn = uint32_t(CC_THISCALL *)(EcoSectorAgent *agent);

/* 0x19806BC0 (thiscall on the agent, no arguments; ret 0; returns al). Name not known. */
using AgentFlagFn = bool(CC_THISCALL *)(EcoSectorAgent *agent);

/* 0x19807C50 (thiscall on the storage's economy object, one argument; ret 4; returns eax). Name not known. */
using EconomyObjectQueryFn = int32_t(CC_THISCALL *)(void *economyObject, int32_t value);

/* 0x1980DB90 (LimitForCode: thiscall on the storage, one argument, the code; ret 4; returns eax). */
using StorageLimitForCodeFn = int32_t(CC_THISCALL *)(void *storage, int32_t code);

/* Evaluator slots (VFUNC index = original offset / 4). The stdcall ones take the evaluator object as their first argument. */
using EvaluatorStdcallIntTwoFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t value, int32_t second);      /* slot 14 */
using EvaluatorStdcallBoolOneFn = bool(CC_STDCALL *)(void *evaluator, int32_t key);                       /* slot 21 */
using EvaluatorStdcallVoidOneFn = void(CC_STDCALL *)(void *evaluator, int32_t key);                       /* slot 69 */
using EvaluatorStdcallVoidThreeFn = void(CC_STDCALL *)(void *evaluator, int32_t key, int32_t first, int32_t second); /* 68 */
using EvaluatorStdcallVoidWithAddressFn = void(CC_STDCALL *)(void *evaluator, int32_t key, int32_t address); /* slot 63, ret 0xC */
using EvaluatorStdcallIntWithPointerFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t state, void *header); /* 47 */
using EvaluatorThiscallBoolOneFn = bool(CC_THISCALL *)(void *evaluator, int32_t key);                     /* 76 */

/* PackedPointDistance (the same as EcoSectorStorage.cpp, which keeps its copy in an anonymous namespace). */
int32_t PackedPointDistance(int32_t dx, int32_t dy)
{
    const int32_t absoluteX = dx < 0 ? -dx : dx;
    const int32_t absoluteY = dy < 0 ? -dy : dy;
    if ((dx ^ dy) < 0)
        return absoluteX + absoluteY;
    return absoluteX > absoluteY ? absoluteX : absoluteY;
}

/* A packed point: x in the low 16 bits, y in the high 16 bits (the listing's shl 16 and add). */
int32_t PackPoint(int32_t x, int32_t y)
{
    return static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x));
}

/* The address of a local as the 32-bit word the listings pass to the callees. */
int32_t AddressAsWord(const void *pointer)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(pointer));
}

/* A 32-bit word read from a field that holds a pointer in one function and a counter or a dword in another. */
EcoSectorAgent::Entry *EntriesFromWord(int32_t word)
{
    return reinterpret_cast<EcoSectorAgent::Entry *>(static_cast<uintptr_t>(static_cast<uint32_t>(word)));
}

/* The original's "begin != 0 and count != 0" test of a vector of 12-byte entries. */
bool VectorIsNonEmpty(const EcoSectorAgent::Entry *begin, const EcoSectorAgent::Entry *end)
{
    return begin != nullptr && end - begin != 0;
}

/* The evaluator object of the agent's storage (storage->parent->evaluatorObject). */
void *EvaluatorOf(EcoSectorStorage *storage)
{
    return storage->parent->evaluatorObject;
}

/* The production row of a state for the storage's kind (RowIndexTable[kind * 83 + state], the listing's index table). */
EcoProductionRecord &ProductionRecordOf(EcoSectorStorage *storage, int32_t state)
{
    const int32_t row = EcoProductionTable::RowIndexTable()[storage->kind * 83 + state];
    return EcoProductionTable::Record(row);
}

/* The estimates of one vector (the B loop reads the begin once; nothing in the loop changes the vector's fields). Each entry
 * whose packed point is within threshold + 0x28 of the storage's point P gets a 0x20-byte EcoBudgetEstimate that is inserted
 * into the record at key2C. The estimate is null when the allocation fails, and that null is inserted as well. */
void AddEstimatesOfVector(EcoSectorAgent *agent, EcoSectorStorage *storage, EcoSectorAgent::Entry *begin, int32_t endWord)
{
    if (begin == nullptr)
        return;
    const EcoSectorAgent::Entry *end = EntriesFromWord(endWord);
    const int32_t count = static_cast<int32_t>(end - begin);
    for (uint32_t index = 0; index < static_cast<uint32_t>(count); ++index) {
        EcoSectorAgent::Entry *entry = begin + index;
        const int32_t x = entry->xAt06;
        const int32_t y = entry->yAt08;
        const int32_t point = reinterpret_cast<StoragePackedPointFn>(static_cast<uintptr_t>(0x1980DCF0u))(storage, x, y);
        const int32_t cell = PackPoint(x, y);
        const int32_t dx = (cell & 0xFFFF) - (point & 0xFFFF);
        const int32_t dy = (cell >> 16) - (point >> 16);
        const int32_t distance = PackedPointDistance(dx, dy);
        if (distance > agent->threshold68 + 0x28)
            continue;
        void *block = EconomyNew(0x20);
        EcoBudgetEstimate *estimate = nullptr;
        if (block != nullptr)
            estimate = reinterpret_cast<EcoBudgetEstimate *>(block)->Construct(x, y, entry->valueAt04, point, distance);
        reinterpret_cast<AllocatedRecordInsertFn>(static_cast<uintptr_t>(0x19813EF0u))(
            reinterpret_cast<void *>(static_cast<uintptr_t>(agent->key2C)), estimate);
    }
}

} /* namespace */

/* 0x19804B10 (thiscall, no arguments; ret 0; returns al): see the header. */
bool EcoSectorAgent::UpdateEntries()
{
    EcoSectorRecord *kindSixRecord = storage->FindRecordByKind(6);
    void *evaluator = EvaluatorOf(storage);

    /* The listing's first test: when vector A or B has entries, the estimate section runs. */
    const bool aNonEmpty = VectorIsNonEmpty(vectorABegin44, vectorAEnd48);
    const bool bNonEmpty = VectorIsNonEmpty(vectorBegin34, EntriesFromWord(endOrCounter38));
    if (!aNonEmpty && !bNonEmpty) {
        /* dispatch on the state at +0x58 (the jump table 0x19804F3C: case 0 push 2, case 2 push 1, case 3 push 5, case 4
         * push 6; case 1 and the others take the default path) */
        const uint32_t stateIndex = static_cast<uint32_t>(state58 + 6);
        int32_t pushValue = 0;
        bool pushPath = false;
        if (stateIndex <= 4) {
            switch (stateIndex) {
            case 0:
                pushValue = 2;
                pushPath = true;
                break;
            case 2:
                pushValue = 1;
                pushPath = true;
                break;
            case 3:
                pushValue = 5;
                pushPath = true;
                break;
            case 4:
                pushValue = 6;
                pushPath = true;
                break;
            default:
                break;
            }
        }
        if (pushPath) {
            flag70 = 1;
            /* the listing pushes ecx (= this + 0x40) before the key, so slot 63 takes three stack arguments (ret 0xC) */
            reinterpret_cast<EvaluatorStdcallVoidWithAddressFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 63)))(
                evaluator, pushValue, AddressAsWord(&resultAt40));
            return false;
        }
        flag70 = 0;
        const int32_t result = reinterpret_cast<EvaluatorStdcallIntWithPointerFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 47)))(
            evaluator, state58, &modeAt30);
        if (result == 0)
            phase14 = 3;
        return false;
    }

    /* L4C80: the estimate section */
    if (key2C == 0) {
        void *allocated = EconomyNew(0x18);
        if (allocated != nullptr)
            key2C = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
                reinterpret_cast<EcoAllocatedRecord *>(allocated)->Construct(5)));
        else
            key2C = 0;
    }
    if (flag70 != 0)
        AddEstimatesOfVector(this, storage, vectorABegin44, AddressAsWord(vectorAEnd48));
    else
        AddEstimatesOfVector(this, storage, vectorBegin34, endOrCounter38);

    /* exit (L4EF4): the record at key2C with a non-zero zeroedFieldA asks the kind 6 record, else the threshold grows */
    if (reinterpret_cast<EcoAllocatedRecord *>(static_cast<uintptr_t>(key2C))->zeroedFieldA != 0)
        return reinterpret_cast<KindSixRecordCheckFn>(static_cast<uintptr_t>(0x198046E0u))(kindSixRecord, this);
    threshold68 += 0x32;
    return false;
}

/* 0x19806060 (thiscall, no arguments; ret 0; returns al): see the header. */
bool EcoSectorAgent::ChooseAction()
{
    EcoSectorRecord *kindThreeRecord = storage->FindRecordByKind(3);
    void *evaluator = EvaluatorOf(storage);
    int32_t local18 = 0;
    int32_t local14 = 0;

    if (modeAt30 != 1) {
        if (!reinterpret_cast<EvaluatorThiscallBoolOneFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 76)))(evaluator, key2C)) {
            phase14 = 3;
            return false;
        }
    }

    /* the timer: 60 steps between the checks of the goal slots (the checks that pass keep the counter running) */
    timer6C -= 1;
    if (timer6C < 0) {
        bool keepRunning = false;
        if (kindThreeRecord->key5C == 0)
            keepRunning = true;
        else if (modeAt30 == 1)
            keepRunning = true;
        else if (reinterpret_cast<EvaluatorStdcallBoolOneFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 21)))(evaluator, key2C))
            keepRunning = true;
        else if (reinterpret_cast<EvaluatorStdcallIntTwoFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 14)))(
                     evaluator, kindThreeRecord->key5C, 10) <= 3)
            keepRunning = true;
        else if (reinterpret_cast<EvaluatorStdcallIntTwoFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 14)))(
                     evaluator, kindThreeRecord->key5C, 20) <= 3)
            keepRunning = true;
        if (!keepRunning) {
            flag65 = 0;
            timer6C = 0x3C;
        }
    }

    /* main: the step counter, then the current point and the state's case */
    endOrCounter38 -= 1;
    if (endOrCounter38 > 0)
        return false;
    endOrCounter38 = 1;
    reinterpret_cast<AgentStepFn>(static_cast<uintptr_t>(0x198069F0u))(this);
    const int32_t point = static_cast<int32_t>(reinterpret_cast<uintptr_t>(vectorABegin44));
    local18 = point & 0xFFFF;
    local14 = point >> 16;
    resultAt40 = reinterpret_cast<AgentValueFn>(static_cast<uintptr_t>(0x19806930u))(this);

    /* the case table of the states 1 to 43 (byte table 0x198065D4) and the case numbers 0 to 10; 11 is the exit */
    static const uint8_t kCaseForStateIndex[43] = {0, 1, 11, 2,  2, 2,  0,  11, 11, 3,  4,  3,  11, 5,  5, 5,
                                                   5, 5, 11, 11, 11, 6, 11, 7,  11, 11, 11, 11, 11, 11, 11, 11,
                                                   11, 11, 8, 4, 9, 11, 9,  11, 11, 11, 10};
    const uint32_t stateIndex = static_cast<uint32_t>(state54 - 1);
    if (stateIndex > 0x2A)
        return false;
    const uint8_t caseNumber = kCaseForStateIndex[stateIndex];
    const int32_t state = state54;

    const int32_t key = static_cast<int32_t>(key2C);

    switch (caseNumber) {
    case 0: { /* states 1 and 7 */
        if (modeAt30 == 1)
            return false;
        storage->UpdateBestCell(key, state, AddressAsWord(&local18), AddressAsWord(&local14));
        const int32_t count = storage->CountMatchingCells(state, local18, local14);
        if (state == 7)
            return false;
        const int32_t reloaded = static_cast<int32_t>(reinterpret_cast<uintptr_t>(vectorABegin44));
        local18 = reloaded & 0xFFFF;
        local14 = reloaded >> 16;
        if (flag59() != 0)
            return false;
        if (storage->NearRecordWithinLimit(state, 2, local18, local14, 0x32))
            return false;
        if (count > ProductionRecordOf(storage, state).unknown0C)
            return false;
        return true;
    }
    case 1: { /* state 2 */
        if (modeAt30 != 3)
            return false;
        const int32_t count = storage->CountMatchingCells(1, local18, local14);
        if (count > ProductionRecordOf(storage, state).unknown10 && flag59() == 0) {
            flag59() = 1;
            reinterpret_cast<EvaluatorStdcallVoidOneFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 69)))(evaluator, key);
        }
        if (count >= ProductionRecordOf(storage, state).unknown0C)
            return false;
        if (flag59() == 0)
            return false;
        flag59() = 0;
        reinterpret_cast<EvaluatorStdcallVoidOneFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 69)))(evaluator, key);
        return false;
    }
    case 2: { /* states 4, 5 and 6 */
        if (modeAt30 == 1)
            return false;
        if (storage->UpdateBestCell(key, state, AddressAsWord(&local18), AddressAsWord(&local14)))
            return false;
        if (modeAt30 != 3)
            return false;
        const int32_t classified = storage->ClassifyAtCell(key, state);
        if (classified > ProductionRecordOf(storage, state).unknown0C)
            return false;
        return true;
    }
    case 3: { /* states 10 and 12 */
        if (storage->CountForCodeWithinLimit(5))
            return false;
        if (flag59() != 0)
            return false;
        if (storage->NearRecordWithinLimit(state, 5, local18, local14, 0x96))
            return false;
        return true;
    }
    case 4: { /* states 11 and 36 */
        if (modeAt30 != 3)
            return false;
        storage->FindBestCellInWindow(key, state, AddressAsWord(&local18), AddressAsWord(&local14), 0);
        return false;
    }
    case 5: { /* states 14 to 18 */
        mode60 = 0;
        if (modeAt30 == 3 && !reinterpret_cast<AgentFlagFn>(static_cast<uintptr_t>(0x19806BC0u))(this))
            return false;
        if (modeAt30 == 1)
            return false;
        if (storage->ClassifyAtCell(key, state) != 0)
            return false;
        mode60 = 2;
        return true;
    }
    case 6: { /* state 22 */
        if (reinterpret_cast<EcoGoalSlots *>(kindThreeRecord)->ContainsInTenSlots(0x18))
            return false;
        if (flag59() != 0)
            return false;
        return reinterpret_cast<StorageLimitForCodeFn>(static_cast<uintptr_t>(0x1980DB90u))(storage, 0x18) < 1;
    }
    case 7: { /* state 24 */
        if (modeAt30 != 3)
            return false;
        if (flag59() != 0)
            return false;
        reinterpret_cast<EvaluatorStdcallVoidThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 68)))(evaluator, key, 0x1D, 2);
        flag59() = 1;
        return false;
    }
    case 8: { /* state 35: the window search, then the checks of case 9 */
        if (modeAt30 == 3)
            storage->FindBestCellInWindow(key, state, AddressAsWord(&local18), AddressAsWord(&local14), 0);
        if (reinterpret_cast<EcoGoalSlots *>(kindThreeRecord)->ContainsInTenSlots(0x2B))
            return false;
        if (modeAt30 == 1)
            return false;
        if (flag59() != 0)
            return false;
        return reinterpret_cast<StorageLimitForCodeFn>(static_cast<uintptr_t>(0x1980DB90u))(storage, 0x2B) < 1;
    }
    case 9: { /* states 37 and 39 */
        if (reinterpret_cast<EcoGoalSlots *>(kindThreeRecord)->ContainsInTenSlots(0x2B))
            return false;
        if (modeAt30 == 1)
            return false;
        if (flag59() != 0)
            return false;
        return reinterpret_cast<StorageLimitForCodeFn>(static_cast<uintptr_t>(0x1980DB90u))(storage, 0x2B) < 1;
    }
    case 10: { /* state 43 */
        if (reinterpret_cast<EcoGoalSlots *>(kindThreeRecord)->ContainsInTenSlots(0x2C))
            return false;
        if (reinterpret_cast<EconomyObjectQueryFn>(static_cast<uintptr_t>(0x19807C50u))(storage->economyObject, 9) != 0)
            return false;
        if (modeAt30 == 1)
            return false;
        if (flag59() != 0)
            return false;
        return reinterpret_cast<StorageLimitForCodeFn>(static_cast<uintptr_t>(0x1980DB90u))(storage, 0x2C) < 1;
    }
    default: /* case 11: the state has no action */
        return false;
    }
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoSectorAgent_UpdateEntries(EcoSectorAgent *self)
{
    const bool result = self->UpdateEntries();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorAgent_ChooseAction(EcoSectorAgent *self)
{
    const bool result = self->ChooseAction();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
