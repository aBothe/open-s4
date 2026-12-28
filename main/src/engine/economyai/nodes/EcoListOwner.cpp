/*
 * EcoListOwner.cpp - the list owner of EconomyAI.dll (see EcoListOwner.hpp). The thunks at the bottom keep the original
 * calling convention and ret N of each entry.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListOwner.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C20 (thiscall, no arguments; jumps to 0x19802E40, the list's Clear; not ported) */
using NodeListClearFn = void(CC_THISCALL *)(void *);

/* size of the list the constructor allocates (push 0xC before operator new) */
constexpr uint32_t kOwnedListSize = 0x0C;

} /* namespace */

/* 0x19802690 (thiscall, ret 0; returns this):
 *   push esi; mov esi, ecx; push 0xC; block = operator new; if block != null { 0x19802C10 on block; eax = block } else eax = 0;
 *   [esi] = eax; eax = esi; ret */
EcoListOwner *EcoListOwner::ConstructWithList()
{
    EcoNodeList *newList = reinterpret_cast<EcoNodeList *>(EconomyNew(kOwnedListSize));
    if (newList != nullptr)
        newList->Construct();
    list = newList;
    return this;
}

/* 0x19802700 (thiscall, ret 0):
 *   esi = [ecx]; if esi != 0 { ecx = esi; call 0x19802C20; operator delete(esi) }; ret */
void EcoListOwner::ReleaseList()
{
    EcoNodeList *owned = list;
    if (owned != nullptr) {
        reinterpret_cast<NodeListClearFn>(static_cast<uintptr_t>(0x19802C20u))(owned);
        EconomyDelete(owned);
    }
}

/* 0x19802720 (thiscall, ret 0): eax = [[ecx]+4]; ret (the count of the list). */
int32_t EcoListOwner::ListCount() const
{
    return list->count;
}

/* 0x19802730 (thiscall, one argument: index; ret 4): return [ecx].FindByIndex(index); the list's result in eax. */
EcoListNode *EcoListOwner::FindListNodeByIndex(int32_t index) const
{
    return list->FindByIndex(index);
}

/* ---- thunks: original calling convention and ret N ---- */

/* 0x19802690 thunk: ConstructWithList (thiscall, no arguments; ret 0; eax = this) */
EcoListOwner *CC_THISCALL S4R_EcoListOwner_ConstructWithList(EcoListOwner *self)
{
    EcoListOwner *result = self->ConstructWithList();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802700 thunk: ReleaseList (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_EcoListOwner_ReleaseList(EcoListOwner *self)
{
    self->ReleaseList();
    S4R_NO_TAIL_JUMP();
}

/* 0x19802720 thunk: ListCount (thiscall, no arguments; ret 0; eax = count) */
int32_t CC_THISCALL S4R_EcoListOwner_ListCount(const EcoListOwner *self)
{
    int32_t result = self->ListCount();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802730 thunk: FindListNodeByIndex (thiscall, one stack argument; ret 4; eax = node) */
EcoListNode *CC_THISCALL S4R_EcoListOwner_FindListNodeByIndex(const EcoListOwner *self, int32_t index)
{
    EcoListNode *result = self->FindListNodeByIndex(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
