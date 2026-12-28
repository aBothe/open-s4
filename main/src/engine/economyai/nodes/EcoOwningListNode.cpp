/*
 * EcoOwningListNode.cpp - the list-owning node of EconomyAI.dll (see EcoOwningListNode.hpp). The thunks at the bottom keep the
 * original calling convention and ret N of each entry. The exception frames of the original constructor and of AppendRecord
 * are not reproduced (they only clean up on an exception).
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoOwningListNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C20 (thiscall, no arguments; jumps to 0x19802E40, the list's Clear; not ported) */
using NodeListClearFn = void(CC_THISCALL *)(void *);

/* 0x19802140 (thiscall, two stack arguments; ret 8; returns the object in eax): constructor of the 0x14-byte record that
 * AppendRecord allocates. Not ported; called by address. */
using RecordTwoWordConstructorFn = void *(CC_THISCALL *)(void *, uint32_t, uint32_t);

/* size of the record AppendRecord allocates (push 0x14 before operator new) */
constexpr uint32_t kAppendedRecordSize = 0x14;

/* size of the list the node owns (push 0xC before operator new) */
constexpr uint32_t kOwnedListSize = 0x0C;

} /* namespace */

/* 0x19802A80 (thiscall, ret 0; returns this):
 *   push esi; mov esi, ecx; call 0x19802C90; push 0xC; [esi] = 0x19816108; block = operator new(0xC);
 *   if block != null { call 0x19802C10 on block; eax = block } else eax = 0; [esi+0x0C] = eax; eax = esi; ret */
EcoOwningListNode *EcoOwningListNode::ConstructWithList()
{
    EcoListNode::Construct();
    vtable = reinterpret_cast<void *>(kOwningListNodeVtableAddress);
    EcoNodeList *newList = reinterpret_cast<EcoNodeList *>(EconomyNew(kOwnedListSize));
    if (newList != nullptr)
        newList->Construct();
    list = newList;
    return this;
}

/* 0x19802AF0 (thiscall, one argument: flags; ret 4; returns this):
 *   push esi; mov esi, ecx; call 0x19802B10; if (flags & 1) { push esi; call operator delete }; eax = esi; ret 4 */
EcoOwningListNode *EcoOwningListNode::ScalarDeletingDestructor(uint8_t flags)
{
    DestructBody();
    if ((flags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19802B10 (thiscall, ret 0):
 *   [esi] = 0x19816108; edi = [esi+0x0C]; if edi != 0 { ecx = edi; call 0x19802C20; operator delete(edi) }; [esi] = 0x198160D0; ret */
void EcoOwningListNode::DestructBody()
{
    vtable = reinterpret_cast<void *>(kOwningListNodeVtableAddress);
    EcoNodeList *owned = list;
    if (owned != nullptr) {
        reinterpret_cast<NodeListClearFn>(static_cast<uintptr_t>(0x19802C20u))(owned);
        EconomyDelete(owned);
    }
    vtable = reinterpret_cast<void *>(kVtableAddress);
}

/* 0x19802B70 (thiscall, ret 0): eax = [[ecx+0x0C]+4]; ret (the count of the owned list). */
int32_t EcoOwningListNode::ListCount() const
{
    return list->count;
}

/* 0x19802B80 (thiscall, one argument: index; ret 4): return [ecx+0x0C].FindByIndex(index); the list's own result in eax. */
EcoListNode *EcoOwningListNode::FindListNodeByIndex(int32_t index) const
{
    return list->FindByIndex(index);
}

/* 0x19802B90 (thiscall, one argument: node; ret 4): return [ecx+0x0C].Append(node); the list's own result in eax. */
int32_t EcoOwningListNode::AppendListNode(EcoListNode *node)
{
    return list->Append(node);
}

/* 0x19802440 (thiscall, two stack arguments: first, second; ret 8):
 *   allocate 0x14 bytes; record = (block != null) ? 0x19802140(block, first, second) (returns the block) : null;
 *   return [esi+0x0C].Append(record) */
int32_t EcoOwningListNode::AppendRecord(uint32_t first, uint32_t second)
{
    void *record = EconomyNew(kAppendedRecordSize);
    if (record != nullptr)
        record = reinterpret_cast<RecordTwoWordConstructorFn>(static_cast<uintptr_t>(0x19802140u))(record, first, second);
    return list->Append(reinterpret_cast<EcoListNode *>(record));
}

/* ---- thunks: original calling convention and ret N ---- */

/* 0x19802A80 thunk: ConstructWithList (thiscall, no arguments; ret 0; eax = this) */
EcoOwningListNode *CC_THISCALL S4R_EcoOwningListNode_ConstructWithList(EcoOwningListNode *self)
{
    EcoOwningListNode *result = self->ConstructWithList();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802AF0 thunk: ScalarDeletingDestructor (thiscall, one stack argument; ret 4; eax = this) */
EcoOwningListNode *CC_THISCALL S4R_EcoOwningListNode_ScalarDeletingDestructor(EcoOwningListNode *self, uint8_t flags)
{
    EcoOwningListNode *result = self->ScalarDeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802B10 thunk: DestructBody (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_EcoOwningListNode_DestructBody(EcoOwningListNode *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x19802B70 thunk: ListCount (thiscall, no arguments; ret 0; eax = count) */
int32_t CC_THISCALL S4R_EcoOwningListNode_ListCount(const EcoOwningListNode *self)
{
    int32_t result = self->ListCount();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802430 thunk: the same body as ListCount (thiscall, no arguments; ret 0; eax = count). Its class is not confirmed. */
int32_t CC_THISCALL S4R_EcoOwningListNode_ListCountAt0x19802430(const EcoOwningListNode *self)
{
    int32_t result = self->ListCount();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802B80 thunk: FindListNodeByIndex (thiscall, one stack argument; ret 4; eax = node) */
EcoListNode *CC_THISCALL S4R_EcoOwningListNode_FindListNodeByIndex(const EcoOwningListNode *self, int32_t index)
{
    EcoListNode *result = self->FindListNodeByIndex(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802B90 thunk: AppendListNode (thiscall, one stack argument; ret 4; eax = Append result) */
int32_t CC_THISCALL S4R_EcoOwningListNode_AppendListNode(EcoOwningListNode *self, EcoListNode *node)
{
    int32_t result = self->AppendListNode(node);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802440 thunk: AppendRecord (thiscall, two stack arguments; ret 8; eax = Append result) */
int32_t CC_THISCALL S4R_EcoOwningListNode_AppendRecord(EcoOwningListNode *self, uint32_t first, uint32_t second)
{
    int32_t result = self->AppendRecord(first, second);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
