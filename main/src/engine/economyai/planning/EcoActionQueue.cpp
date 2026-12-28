/*
 * EcoActionQueue.cpp - InsertNode and ProbeAndApply of EcoActionQueue (see EcoActionQueue.hpp). The thunks at the bottom keep the
 * calling convention and ret N of each entry.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"
#include "engine/economyai/nodes/EcoPartConstruction.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

namespace {

/* 0x19801300 (thiscall, three stack arguments: prNr, part, entry; ret 0xC; returns an int32): the insertion, not rebuilt yet */
using InsertIntoListFn = int32_t(CC_THISCALL *)(void *self, int32_t prNr, void *part, void *entry);

} /* namespace */

/* 0x19801220 (thiscall, ret 0x14; returns eax of 0x19801300):
 *   new(0x1C): part = (block ? 0x19802970(block, arg2, arg3, arg4, arg5) : 0)
 *   new(0x18): entry = (block ? 0x19802110(block) : 0)
 *   nodeCount = 0; result = 0x19801300(this, arg1, part, entry)
 *   if (part) part->vtable[0](part, 1); if (entry) { 0x19802130(entry); operator delete(entry) }; return result */
int32_t EcoActionQueue::InsertNode(int32_t prNr, int32_t partWordFirst, int32_t partWordSecond, int32_t partWordThird, int32_t partWordFourth)
{
    EcoListNode *part = nullptr;
    void *partBlock = EconomyNew(0x1Cu);
    if (partBlock != nullptr)
        part = static_cast<EcoListNode *>(ConstructPart(partBlock, partWordFirst, partWordSecond, partWordThird, partWordFourth));

    EcoCandidateEntry *entry = nullptr;
    void *entryBlock = EconomyNew(0x18u);
    if (entryBlock != nullptr)
        entry = static_cast<EcoCandidateEntry *>(entryBlock)->Construct();

    nodeCount = 0;
    const int32_t result = reinterpret_cast<InsertIntoListFn>(static_cast<uintptr_t>(0x19801300u))(this, prNr, part, entry);

    if (part != nullptr) {
        auto deletingDestructor = reinterpret_cast<EcoListNode *(CC_THISCALL *)(EcoListNode *, uint8_t)>(VFUNC(part, 0));
        deletingDestructor(part, 1);
    }
    if (entry != nullptr) {
        EcoCandidateEntry::OriginalDestructorBody(entry);
        EconomyDelete(entry);
    }
    return result;
}

/* 0x19801950 (thiscall, ret 8; eax = the result):
 *   state = [vptr+0x24](this, arg1, arg2); if (state == 1 || state == 2) return [vptr+0x28](this, arg1, arg2); return 0 */
int32_t EcoActionQueue::ProbeAndApply(int32_t firstArgument, int32_t secondArgument)
{
    using SlotFn = int32_t(CC_THISCALL *)(void *, int32_t, int32_t);
    const int32_t state = reinterpret_cast<SlotFn>(VFUNC(this, 9))(this, firstArgument, secondArgument);
    if (state == 1 || state == 2)
        return reinterpret_cast<SlotFn>(VFUNC(this, 10))(this, firstArgument, secondArgument);
    return 0;
}

/* ---- thunks: original calling convention and ret N ---- */

int32_t CC_THISCALL S4R_EcoActionQueue_InsertNode(EcoActionQueue *self, int32_t prNr, int32_t partWordFirst, int32_t partWordSecond,
                                                  int32_t partWordThird, int32_t partWordFourth)
{
    const int32_t result = self->InsertNode(prNr, partWordFirst, partWordSecond, partWordThird, partWordFourth);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoActionQueue_ProbeAndApply(EcoActionQueue *self, int32_t firstArgument, int32_t secondArgument)
{
    const int32_t result = self->ProbeAndApply(firstArgument, secondArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
