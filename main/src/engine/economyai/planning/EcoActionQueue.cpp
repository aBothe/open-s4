/*
 * EcoActionQueue.cpp - InsertNode and ProbeAndApply of EcoActionQueue (see EcoActionQueue.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"
#include "engine/economyai/nodes/EcoKeyNode.hpp"

namespace engine {
namespace economyai {

/* 0x19801220 (thiscall, ret 0x14; returns eax of 0x19801300):
 *   new(0x1C): part = (block ? 0x19802970(block, arg2, arg3, arg4, arg5) : 0)
 *   new(0x18): entry = (block ? 0x19802110(block) : 0)
 *   nodeCount = 0; result = 0x19801300(this, arg1, part, entry)
 *   if (part) part->vtable[0](part, 1); if (entry) { 0x19802130(entry); operator delete(entry) }; return result */
int32_t EcoActionQueue::InsertNode(int32_t prNr, int32_t partWordFirst, int32_t partWordSecond, int32_t partWordThird, int32_t partWordFourth)
{
    void *partBlock = operator new(sizeof(EcoKeyNode));
    EcoKeyNode *part = partBlock != nullptr
                           ? ::new (partBlock) EcoKeyNode(partWordFirst, partWordSecond, partWordThird, partWordFourth)
                           : nullptr;

    void *entryBlock = operator new(sizeof(EcoCandidateEntry));
    EcoCandidateEntry *entry = entryBlock != nullptr ? ::new (entryBlock) EcoCandidateEntry() : nullptr;

    nodeCount = 0;
    const int32_t result = static_cast<int32_t>(reinterpret_cast<uintptr_t>(InsertIntoList(prNr, part, entry)));

    delete part;
    delete entry;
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

} /* namespace economyai */
} /* namespace engine */
