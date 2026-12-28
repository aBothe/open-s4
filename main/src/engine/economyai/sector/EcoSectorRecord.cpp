/*
 * EcoSectorRecord.cpp - the methods of EcoSectorRecord that the listing at 0x198043E0..0x19804F50 implements (see
 * EcoSectorRecord.hpp). The evaluator is the owner's parent's +0x18 object (EcoSectorParent::evaluatorObject). The SEH frame of
 * 0x19804F50 is not reproduced: the callees it calls do not throw.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the record kinds and the keys of the blocking test in IsNotBlockedBy */
constexpr int32_t kRecordKindSeven = 7;
constexpr int32_t kRecordKindNine = 9;
constexpr int32_t kBlockingKeyFirst = 0x2E;
constexpr int32_t kBlockingKeySecond = 0x2F;

/* the kind of the demand child that DemandChild adds (the second value of its constructor) */
constexpr int32_t kDemandChildKind = 0x0B;

/* VFUNC index 76 (offset +0x130 of the evaluator's table): thiscall on the evaluator, one argument (key30); returns al */
using EvaluatorSlotSeventySixFn = uint8_t(CC_THISCALL *)(void *evaluator, int32_t key);

/* VFUNC index 9 (offset +0x24 of the evaluator's table): stdcall, the evaluator is its first argument; returns al */
using EvaluatorSlotNineFn = uint8_t(CC_STDCALL *)(void *evaluator, int32_t key2C, int32_t x, int32_t y);

} /* namespace */

/* 0x198043E0 (thiscall, ret 0; returns al):
 *   mov eax,[esi+0x28]; mov ecx,[eax+0x24]; mov eax,[esi+0x30]; push eax; mov ecx,[ecx+0x18]; mov edx,[ecx]; call [edx+0x130];
 *   test al,al; jne accepted; mov dword [esi+0x14],3; ... */
bool EcoSectorRecord::ApplyEvaluatorAcceptance()
{
    if (key34 == 1)
        return true;
    void *evaluator = owner->parent->evaluatorObject;
    const uint8_t accepted = reinterpret_cast<EvaluatorSlotSeventySixFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 76)))(evaluator, key30);
    if (accepted == 0)
        subKind = kExcludedSubKind;
    return accepted != 0;
}

/* 0x19804410 (thiscall, ret 0; returns al):
 *   mov eax,[ecx+0x44]; mov edx,[ecx+0x28]; mov edx,[edx+0x24]; mov edi,eax; sar edi,0x10; mov edx,[edx+0x18]; and eax,0xffff;
 *   push edi; push eax; mov eax,[ecx+0x2c]; push eax; push edx; call [esi+0x24]; test al,al; setne al */
bool EcoSectorRecord::IsPackedPointAccepted()
{
    void *evaluator = owner->parent->evaluatorObject;
    const int32_t x = static_cast<int32_t>(packedPoint44 & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packedPoint44) >> 16;
    const uint8_t accepted = reinterpret_cast<EvaluatorSlotNineFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 9)))(evaluator, key2C, x, y);
    return accepted != 0;
}

/* 0x198046E0 (thiscall, one argument (the other record); ret 4; returns al):
 *   key2C = 0; for each record of the owner's list (head first, +0x04 links): kind 7 with an id different from the argument's
 *   id returns 0; kind 9 with key2C 0x2E or 0x2F returns 0; otherwise returns 1. */
bool EcoSectorRecord::IsNotBlockedBy(EcoSectorRecord *other)
{
    key2C = 0;
    EcoSectorRecord *node = reinterpret_cast<EcoSectorRecord *>(owner->records->First());
    while (node != nullptr) {
        if (node->kind == kRecordKindSeven) {
            if (node->id != other->id)
                return false;
        } else if (node->kind == kRecordKindNine &&
                   (node->key2C == kBlockingKeyFirst || node->key2C == kBlockingKeySecond)) {
            return false;
        }
        node = reinterpret_cast<EcoSectorRecord *>(node->listNode.next);
    }
    return true;
}

/* 0x19804F50 (thiscall, no arguments; ret 0; returns 1 in eax):
 *   block = operator new(0x70); child = block ? EcoDemandRecord::Construct(block, id, 0x0B, key58, 0, 0, 0) : 0;
 *   key54 = owner->AddRecordWithValue(child, id); subKind = 1; return 1 */
int32_t EcoSectorRecord::AddDemandChild()
{
    EcoDemandRecord *child = nullptr;
    void *block = EconomyNew(0x70);
    if (block != nullptr)
        child = reinterpret_cast<EcoDemandRecord *>(block)->Construct(id, kDemandChildKind, key58, 0, 0, 0);
    key54 = owner->AddRecordWithValue(reinterpret_cast<EcoSectorRecord *>(child), id);
    subKind = 1;
    return 1;
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoSectorRecord_ApplyEvaluatorAcceptance(EcoSectorRecord *self)
{
    const bool result = self->ApplyEvaluatorAcceptance();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorRecord_IsPackedPointAccepted(EcoSectorRecord *self)
{
    const bool result = self->IsPackedPointAccepted();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorRecord_IsNotBlockedBy(EcoSectorRecord *self, EcoSectorRecord *other)
{
    const bool result = self->IsNotBlockedBy(other);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorRecord_AddDemandChild(EcoSectorRecord *self)
{
    const int32_t result = self->AddDemandChild();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
