/*
 * EcoKeyedListNode.cpp - the keyed list node of EconomyAI.dll (see EcoKeyedListNode.hpp). The thunks at the bottom keep the
 * original calling convention and ret N of each entry.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C20 (thiscall, no arguments; jumps to 0x19802E40, the list's Clear; not ported) */
using NodeListClearFn = void(CC_THISCALL *)(void *);

/* size of the key node the constructor allocates (push 0x1C before operator new) */
constexpr uint32_t kKeyNodeAllocationSize = 0x1C;

/* size of the list the constructor allocates (push 0xC before operator new) */
constexpr uint32_t kOwnedListSize = 0x0C;

} /* namespace */

/* 0x19802560 (thiscall, two stack arguments: storedValue, keySource; ret 8; returns this):
 *   push esi; mov esi, ecx; call 0x19802C90 (base construction); [esi] = 0x198160F8;
 *   node = operator new(0x1C); if node != null { node = copy construction 0x19802920(node, keySource) (returns node) }
 *   [esi+0x0C] = node; [esi+0x10] = storedValue;
 *   list = operator new(0xC); if list != null { 0x19802C10 on list }; [esi+0x14] = list; eax = esi; ret 8 */
EcoKeyedListNode *EcoKeyedListNode::Construct(int32_t storedValue, const EcoKeyNode *keySource)
{
    EcoListNode::Construct();
    vtable = reinterpret_cast<void *>(kKeyedListNodeVtableAddress);
    EcoKeyNode *newKeyNode = reinterpret_cast<EcoKeyNode *>(EconomyNew(kKeyNodeAllocationSize));
    if (newKeyNode != nullptr)
        newKeyNode = newKeyNode->ConstructFrom(keySource);
    keyNode = newKeyNode;
    this->storedValue = storedValue;
    EcoNodeList *newList = reinterpret_cast<EcoNodeList *>(EconomyNew(kOwnedListSize));
    if (newList != nullptr)
        newList->Construct();
    list = newList;
    return this;
}

/* 0x198024D0 (thiscall, one argument: flags; ret 4; returns this):
 *   push esi; mov esi, ecx; call 0x198024F0; if (flags & 1) { push esi; call operator delete }; eax = esi; ret 4 */
EcoKeyedListNode *EcoKeyedListNode::ScalarDeletingDestructor(uint8_t flags)
{
    DestructBody();
    if ((flags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x198024F0 (thiscall, ret 0):
 *   [esi] = 0x198160F8; edi = [esi+0x14]; if edi != 0 { ecx = edi; call 0x19802C20; operator delete(edi) };
 *   ecx = [esi+0x0C]; if ecx != 0 { eax = [ecx] (its vptr); push 1; call [eax] } (its deleting destructor, flags 1);
 *   [esi] = 0x198160D0; ret */
void EcoKeyedListNode::DestructBody()
{
    vtable = reinterpret_cast<void *>(kKeyedListNodeVtableAddress);
    EcoNodeList *owned = list;
    if (owned != nullptr) {
        reinterpret_cast<NodeListClearFn>(static_cast<uintptr_t>(0x19802C20u))(owned);
        EconomyDelete(owned);
    }
    EcoKeyNode *node = keyNode;
    if (node != nullptr) {
        /* a virtual call: slot 0 of the node's own table (the table holds the code address at its first dword) */
        const uintptr_t tableAddress = reinterpret_cast<uintptr_t>(node->vtable);
        const uintptr_t deletingDestructor = *reinterpret_cast<const uintptr_t *>(tableAddress);
        reinterpret_cast<void *(CC_THISCALL *)(void *, uint32_t)>(deletingDestructor)(node, 1u);
    }
    vtable = reinterpret_cast<void *>(kVtableAddress);
}

/* 0x19802680 (thiscall, one argument: node; ret 4; returns the Append result of the list at +0x14):
 *   eax = [esp+4]; ecx = [ecx+0x14]; push eax; call 0x19802C30; ret 4 */
int32_t EcoKeyedListNode::AppendNode(EcoListNode *node)
{
    return list->Append(node);
}

/* ---- thunks: original calling convention and ret N ---- */

/* 0x19802560 thunk: Construct (thiscall, two stack arguments; ret 8; eax = this) */
EcoKeyedListNode *CC_THISCALL S4R_EcoKeyedListNode_Construct(EcoKeyedListNode *self, int32_t storedValue, const EcoKeyNode *keySource)
{
    EcoKeyedListNode *result = self->Construct(storedValue, keySource);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x198024D0 thunk: ScalarDeletingDestructor (thiscall, one stack argument; ret 4; eax = this) */
EcoKeyedListNode *CC_THISCALL S4R_EcoKeyedListNode_ScalarDeletingDestructor(EcoKeyedListNode *self, uint8_t flags)
{
    EcoKeyedListNode *result = self->ScalarDeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x198024F0 thunk: DestructBody (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_EcoKeyedListNode_DestructBody(EcoKeyedListNode *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x19802680 thunk: AppendNode (thiscall, one stack argument; ret 4; eax = Append result) */
int32_t CC_THISCALL S4R_EcoKeyedListNode_AppendNode(EcoKeyedListNode *self, EcoListNode *node)
{
    int32_t result = self->AppendNode(node);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
