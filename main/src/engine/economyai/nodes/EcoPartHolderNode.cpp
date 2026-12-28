/*
 * EcoPartHolderNode.cpp - constructors, deleting destructors and destructor bodies of the two vtables of EcoPartHolderNode (see
 * EcoPartHolderNode.hpp). The original exception frames of the constructors and destructor bodies are not reproduced: they only
 * free blocks on an exception, and nothing here throws. The thunks at the bottom keep the calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoPartHolderNode.hpp"
#include "engine/economyai/nodes/EcoPartConstruction.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

/* 0x19802140 / 0x19802240 (thiscall, ret 8; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; mov [esi],vtable; mov [esi+0xC],arg1; push 0x1C; call operator new;
 *   if (block) { edx = arg2; call 0x19802970 (block, [edx+0xC], [edx+0x10], [edx+0x14], [edx+0x18]) } else eax = 0;
 *   mov [esi+0x10],eax; mov eax,esi; ret 8 */
EcoPartHolderNode *EcoPartHolderNode::Construct(uintptr_t vtableAddress, int32_t valueArgument, const int32_t *partWords)
{
    EcoListNode::Construct();
    vtable = reinterpret_cast<void *>(vtableAddress);
    value0C = valueArgument;
    EcoListNode *constructedPart = nullptr;
    void *block = EconomyNew(0x1Cu);
    if (block != nullptr)
        constructedPart = static_cast<EcoListNode *>(ConstructPart(block, partWords[3], partWords[4], partWords[5], partWords[6]));
    part = constructedPart;
    return this;
}

/* 0x198021D0 / 0x198022D0 (thiscall, ret 4; returns this):
 *   push esi; mov esi,ecx; call the body; test byte [esp+8],1; je skip; push esi; call operator delete; skip: mov eax,esi; ret 4 */
EcoPartHolderNode *EcoPartHolderNode::DeletingDestructor(uintptr_t vtableAddress, uint32_t flags)
{
    DestructorBody(vtableAddress);
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x198021F0 / 0x198022F0 (thiscall, ret 0):
 *   vptr = vtable; if (+0x10) { call [vptr of +0x10](flag 1) }; vptr = 0x198160D0 */
void EcoPartHolderNode::DestructorBody(uintptr_t vtableAddress)
{
    vtable = reinterpret_cast<void *>(vtableAddress);
    if (part != nullptr) {
        auto deletingDestructor = reinterpret_cast<EcoListNode *(CC_THISCALL *)(EcoListNode *, uint8_t)>(VFUNC(part, 0));
        deletingDestructor(part, 1);
    }
    vtable = reinterpret_cast<void *>(EcoListNode::kVtableAddress);
}

/* ---- thunks: original calling convention and ret N ---- */

EcoPartHolderNode *CC_THISCALL S4R_EcoPartHolderNode_ConstructFirst(EcoPartHolderNode *self, int32_t value, const int32_t *partWords)
{
    EcoPartHolderNode *result = self->Construct(EcoPartHolderNode::kVtableAddressFirst, value, partWords);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoPartHolderNode *CC_THISCALL S4R_EcoPartHolderNode_DeletingDestructorFirst(EcoPartHolderNode *self, uint32_t flags)
{
    EcoPartHolderNode *result = self->DeletingDestructor(EcoPartHolderNode::kVtableAddressFirst, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoPartHolderNode_DestructorBodyFirst(EcoPartHolderNode *self)
{
    self->DestructorBody(EcoPartHolderNode::kVtableAddressFirst);
    S4R_NO_TAIL_JUMP();
}

EcoPartHolderNode *CC_THISCALL S4R_EcoPartHolderNode_ConstructSecond(EcoPartHolderNode *self, int32_t value, const int32_t *partWords)
{
    EcoPartHolderNode *result = self->Construct(EcoPartHolderNode::kVtableAddressSecond, value, partWords);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoPartHolderNode *CC_THISCALL S4R_EcoPartHolderNode_DeletingDestructorSecond(EcoPartHolderNode *self, uint32_t flags)
{
    EcoPartHolderNode *result = self->DeletingDestructor(EcoPartHolderNode::kVtableAddressSecond, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoPartHolderNode_DestructorBodySecond(EcoPartHolderNode *self)
{
    self->DestructorBody(EcoPartHolderNode::kVtableAddressSecond);
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */
