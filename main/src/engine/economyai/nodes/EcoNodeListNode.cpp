/*
 * EcoNodeListNode.cpp - constructor, deleting destructor and destructor body of EcoNodeListNode (see EcoNodeListNode.hpp). The
 * original exception frames of the constructor and the destructor body are not reproduced (they only free blocks on an
 * exception). The thunks at the bottom keep the original calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeListNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

namespace {

/* 0x19802C20: EcoNodeList::Clear (a jump to 0x19802E40; thiscall, no arguments; ret 0). Called by address: not rebuilt here. */
void ClearNodeList(EcoNodeList *list)
{
    reinterpret_cast<void(CC_THISCALL *)(void *)>(static_cast<uintptr_t>(0x19802C20u))(list);
}

} /* namespace */

/* 0x19802340 (thiscall, ret 0; eax = this):
 *   push esi; mov esi,ecx; call 0x19802C90; push 0xC; mov [esi],0x198160F0; call operator new; if (block) call 0x19802C10 on it;
 *   mov [esi+0xC],eax; mov eax,esi; ret */
EcoNodeListNode *EcoNodeListNode::Construct()
{
    EcoListNode::Construct();
    vtable = reinterpret_cast<void *>(kVtableAddress);
    EcoNodeList *list = nullptr;
    void *block = EconomyNew(0x0Cu);
    if (block != nullptr) {
        list = static_cast<EcoNodeList *>(block);
        list->Construct();
    }
    nodes = list;
    return this;
}

/* 0x198023B0 (thiscall, ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x198023D0; test byte [esp+8],1; je skip; push esi; call operator delete; skip: mov eax,esi; ret 4 */
EcoNodeListNode *EcoNodeListNode::DeletingDestructor(uint32_t flags)
{
    DestructorBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x198023D0 (thiscall, ret 0):
 *   vptr = 0x198160F0; list = +0x0C; if (list) { call 0x19802C20 (Clear) on it; operator delete(list) }; vptr = 0x198160D0 */
void EcoNodeListNode::DestructorBody()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    if (nodes != nullptr) {
        ClearNodeList(nodes);
        EconomyDelete(nodes);
    }
    vtable = reinterpret_cast<void *>(EcoListNode::kVtableAddress);
}

/* ---- thunks: original calling convention and ret N ---- */

EcoNodeListNode *CC_THISCALL S4R_EcoNodeListNode_Construct(EcoNodeListNode *self)
{
    EcoNodeListNode *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoNodeListNode *CC_THISCALL S4R_EcoNodeListNode_DeletingDestructor(EcoNodeListNode *self, uint32_t flags)
{
    EcoNodeListNode *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoNodeListNode_DestructorBody(EcoNodeListNode *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */
