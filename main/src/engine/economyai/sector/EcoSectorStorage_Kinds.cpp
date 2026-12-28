/*
 * EcoSectorStorage_Kinds.cpp - two members of EcoSectorStorage in EconomyAI.dll: ScoreRecordsForCode (0x1980EDF0) and
 * UpdateKindSevenNodes (0x1980F860). Each body follows its listing branch by branch. The evaluator's slots are called through
 * its vtable (VFUNC index = the original offset / 4). Callees outside the ported code are called by address through the
 * aliases below.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeKind.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* 0x19807710 (thiscall on a kind 5 record, two arguments: first, second; ret 8; bool in al; meaning not known) */
using RecordTestFn = bool(CC_THISCALL *)(void *record, int32_t first, int32_t second);

/* Evaluator slots 58 (+0xE8) and 56 (+0xE0): stdcall, three arguments (the object, first, second), bool in al */
using EvaluatorSlotBoolFn = bool(CC_STDCALL *)(void *evaluator, int32_t first, int32_t second);

/* Evaluator slot 61 (+0xF4): stdcall, four arguments (the object, result, first, second), returns eax */
using EvaluatorSlotIntFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t result, int32_t first, int32_t second);

/* Evaluator slot 13 (+0x34): stdcall, four arguments (the object, value, secondOut, firstOut); the callee writes both outs */
using EvaluatorSlotOutFn = void(CC_STDCALL *)(void *evaluator, int32_t value, int32_t *secondOut, int32_t *firstOut);

constexpr int32_t kRecordKindFive = 5;
constexpr int32_t kRecordKindSix = 6;
constexpr int32_t kCodeExcludedFromScore = 0x2E;
constexpr int32_t kEvaluatorSlotPlusTwo = 2;
constexpr int32_t kStateFlagKindSevenNode = 3;
constexpr int32_t kLinkedNodeFlagValue = 1;
constexpr int32_t kScoreKeyOffsetBase = 0x0F;

/* The case of a record's key2C in the switch of ScoreRecordsForCode. The original reads a byte table at 0x1980EF44 indexed by
 * key2C (keys above 0x70 are skipped); the table holds the case for the keys below, and "none" elsewhere. */
enum class ScoreKeyCase {
    None,
    FirstOutsideFiveToSix, /* key 0: adds 1 when first is below 5 or above 6 */
    FirstOffsetSwitch,     /* keys 16 and 32: adds 2 from the switch on first - 0x0F */
    FirstFifteenOrSeventeen, /* keys 48 and 64: adds 1 when first is 0x0F or 0x11 */
    FirstNotFour,          /* key 96: adds 1 when first is not 4 */
    FirstTwoToFourOrSix,   /* key 112: adds 1 when first is 2, 3, 4 or 6 */
};

ScoreKeyCase ScoreKeyCaseOf(uint32_t key2C)
{
    switch (key2C) {
    case 0x00:
        return ScoreKeyCase::FirstOutsideFiveToSix;
    case 0x10:
    case 0x20:
        return ScoreKeyCase::FirstOffsetSwitch;
    case 0x30:
    case 0x40:
        return ScoreKeyCase::FirstFifteenOrSeventeen;
    case 0x60:
        return ScoreKeyCase::FirstNotFour;
    case 0x70:
        return ScoreKeyCase::FirstTwoToFourOrSix;
    default:
        return ScoreKeyCase::None;
    }
}

/* The amount a record adds for its key2C case, given the code's first argument (the switch of 0x1980EEB4..0x1980EF13). */
int32_t ScoreForKeyCase(ScoreKeyCase keyCase, int32_t first)
{
    switch (keyCase) {
    case ScoreKeyCase::FirstOutsideFiveToSix:
        return (first < 5 || first > 6) ? 1 : 0;
    case ScoreKeyCase::FirstOffsetSwitch: {
        /* the original's unsigned range check of first - 0x0F; the offsets 1, 3 and 4 add 2 (the table of 0x1980EFB8), any
         * offset above 7 adds 2 too */
        const uint32_t offset = static_cast<uint32_t>(first - kScoreKeyOffsetBase);
        if (offset > 7)
            return 2;
        return (offset == 1 || offset == 3 || offset == 4) ? 2 : 0;
    }
    case ScoreKeyCase::FirstFifteenOrSeventeen:
        return (first == 0x0F || first == 0x11) ? 1 : 0;
    case ScoreKeyCase::FirstNotFour:
        return first != 4 ? 1 : 0;
    case ScoreKeyCase::FirstTwoToFourOrSix:
        return ((first >= 2 && first <= 4) || first == 6) ? 1 : 0;
    case ScoreKeyCase::None:
        return 0;
    }
    return 0;
}

} /* namespace */

/* 0x1980EDF0 (thiscall, three arguments: code, first, second; ret 0xC; returns the score):
 *   score = 0;
 *   if (code < 5 || (code > 6 && code != 0x2E)) {
 *       if (slot58(evaluator, first, second) || slot56(evaluator, first, second)) score = 2;
 *       if (ForwardToKind6Record(first, second) & 0xFF) score += 10;
 *   }
 *   if (slot61(evaluator, 2, first, second) > 0) score += 30;
 *   for each record in the list: if (record.kind == 5 && TestAt19807710(record, first, second)) {
 *       score += 1; score += ScoreForKeyCase(case of record.key2C, first);
 *   }
 * The meaning of the code and of the arguments is not known. */
int32_t EcoSectorStorage::ScoreRecordsForCode(int32_t code, int32_t first, int32_t second)
{
    int32_t score = 0;
    if (code < 5 || (code > 6 && code != kCodeExcludedFromScore)) {
        void *evaluator = parent->evaluatorObject;
        const bool slotFiftyEight = reinterpret_cast<EvaluatorSlotBoolFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 58)))(
            evaluator, first, second);
        const bool slotFiftySix = reinterpret_cast<EvaluatorSlotBoolFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 56)))(
            evaluator, first, second);
        if (slotFiftyEight || slotFiftySix)
            score = 2;
        if ((ForwardToKind6Record(first, second) & 0xFFu) != 0)
            score += 10;
    }

    void *evaluator = parent->evaluatorObject;
    if (reinterpret_cast<EvaluatorSlotIntFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 61)))(evaluator, kEvaluatorSlotPlusTwo,
                                                                                               first, second) > 0)
        score += 30;

    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->kind == kRecordKindFive
            && reinterpret_cast<RecordTestFn>(0x19807710u)(record, first, second)) {
            score += 1;
            score += ScoreForKeyCase(ScoreKeyCaseOf(static_cast<uint32_t>(record->key2C)), first);
        }
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return score;
}

/* 0x1980F860 (thiscall, one argument: value; ret 4):
 *   slot13(evaluator, value, &secondOut, &firstOut) (the outs are not read back);
 *   for (index = 0; index < list.count; ++index) { node = list.FindByIndex(index); if (node.kind == 7) {
 *       node.stateFlag = 3; SetNodeStateFromFlag(node.linkedId, 1) (0x1980F5B0 on this object); } }
 *   FindRecordByKind(6)->updatedFlag4C = 1;
 * The name is a guess from these steps. */
void EcoSectorStorage::UpdateKindSevenNodes(int32_t value)
{
    void *evaluator = parent->evaluatorObject;
    int32_t secondOut = 0;
    int32_t firstOut = 0;
    reinterpret_cast<EvaluatorSlotOutFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 13)))(evaluator, value, &secondOut,
                                                                                           &firstOut);

    for (int32_t index = 0; index < records->count; ++index) {
        EcoNode *node = reinterpret_cast<EcoNode *>(records->FindByIndex(index));
        if (node->kind == EcoNodeKindSeven) {
            node->stateFlag = kStateFlagKindSevenNode;
            /* the registry's SetNodeStateFromFlag runs on this object in the original: its +0x04 is the same list */
            reinterpret_cast<EcoNodeRegistry *>(this)->SetNodeStateFromFlag(node->linkedId,
                                                                            static_cast<uint8_t>(kLinkedNodeFlagValue));
        }
    }

    /* bug of the original kept: without a kind 6 record the flag write is to address 0x4C (an access violation there too) */
    EcoSectorRecord *kindSixRecord = FindRecordByKind(kRecordKindSix);
    kindSixRecord->updatedFlag4C = 1;
}

/* Thunks: the original calling convention and ret N of each entry. */

void CC_THISCALL S4R_EcoSectorStorage_UpdateKindSevenNodes(EcoSectorStorage *self, int32_t value)
{
    self->UpdateKindSevenNodes(value);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_EcoSectorStorage_ScoreRecordsForCode(EcoSectorStorage *self, int32_t code, int32_t first, int32_t second)
{
    const int32_t result = self->ScoreRecordsForCode(code, first, second);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
