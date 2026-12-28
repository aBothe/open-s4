/*
 * EcoOwnerNode.cpp - constructor, deleting destructor, destructor body and the +0x14 setter of EcoOwnerNode (see
 * EcoOwnerNode.hpp). The original destructor body has an exception frame that is not reproduced: it only guards the two
 * deletions, which do not throw. The thunks at the bottom keep the original calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoOwnerNode.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

/* 0x198020E0 (thiscall, ret 0xC; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90 (EcoListNode::Construct); mov [esi+0xC],arg1; mov [esi],0x198160D8;
 *   mov [esi+0x10],arg2; mov [esi+0x14],arg3; mov eax,esi; pop esi; ret 0xC */
EcoOwnerNode *EcoOwnerNode::Construct(int32_t valueArgument, EcoListNode *ownedNodeArgument, EcoCandidateEntry *entryArgument)
{
    EcoListNode::Construct();
    value0C = valueArgument;
    vtable = reinterpret_cast<void *>(kVtableAddress);
    ownedNode = ownedNodeArgument;
    entry = entryArgument;
    return this;
}

/* 0x19802040 (thiscall, ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x19802060; test byte [esp+8],1; je skip; push esi; call operator delete; skip: mov eax,esi; ret 4 */
EcoOwnerNode *EcoOwnerNode::DeletingDestructor(uint32_t flags)
{
    DestructorBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19802060 (thiscall, ret 0):
 *   vptr = 0x198160D8; if (+0x10) { call [vptr of +0x10](flag 1) }; entry = +0x14; if (entry) { call 0x19802130; operator delete(entry) };
 *   vptr = 0x198160D0 */
void EcoOwnerNode::DestructorBody()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    if (ownedNode != nullptr) {
        auto deletingDestructor = reinterpret_cast<EcoListNode *(CC_THISCALL *)(EcoListNode *, uint8_t)>(VFUNC(ownedNode, 0));
        deletingDestructor(ownedNode, 1);
    }
    if (entry != nullptr) {
        EcoCandidateEntry::OriginalDestructorBody(entry);
        EconomyDelete(entry);
    }
    vtable = reinterpret_cast<void *>(EcoListNode::kVtableAddress);
}

/* 0x19801F50 (stdcall, two stack arguments: this and the value; ret 8): mov ecx,[esp+4]; mov eax,[esp+8]; mov [ecx+0x14],eax */
void EcoOwnerNode::SetEntry(EcoCandidateEntry *value)
{
    entry = value;
}

/* ---- thunks: original calling convention and ret N ---- */

EcoOwnerNode *CC_THISCALL S4R_EcoOwnerNode_Construct(EcoOwnerNode *self, int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry)
{
    EcoOwnerNode *result = self->Construct(value, ownedNode, entry);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoOwnerNode *CC_THISCALL S4R_EcoOwnerNode_DeletingDestructor(EcoOwnerNode *self, uint32_t flags)
{
    EcoOwnerNode *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoOwnerNode_DestructorBody(EcoOwnerNode *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_EcoOwnerNode_SetEntry(EcoOwnerNode *self, EcoCandidateEntry *value)
{
    self->SetEntry(value);
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */
