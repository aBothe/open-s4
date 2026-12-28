/*
 * EcoKeyNode.cpp - the list node with four key words of EconomyAI.dll (see EcoKeyNode.hpp). The thunks at the bottom keep the
 * original calling convention and ret N of each entry.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoKeyNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* 0x19802970 (thiscall, four arguments; ret 0x10; returns this):
 *   push esi; mov esi, ecx; call 0x19802C90 (base construction); [esi+0x0C] = arg1; [esi+0x10] = arg2; [esi+0x14] = arg3;
 *   [esi+0x18] = arg4; [esi] = 0x19816100; eax = esi; ret 0x10 */
EcoKeyNode *EcoKeyNode::ConstructWithKey(uint32_t keyWordA, uint32_t keyWordB, uint32_t keyWordC, uint32_t keyWordD)
{
    EcoListNode::Construct();
    this->keyWordA = keyWordA;
    this->keyWordB = keyWordB;
    this->keyWordC = keyWordC;
    this->keyWordD = keyWordD;
    vtable = reinterpret_cast<void *>(kKeyNodeVtableAddress);
    return this;
}

/* 0x19802A10 (thiscall, ret 0; returns this):
 *   push esi; mov esi, ecx; call 0x19802C90; eax = 0; [esi] = 0x19816100; [esi+0x0C..0x18] = 0; eax = esi; pop esi; ret */
EcoKeyNode *EcoKeyNode::ConstructZeroed()
{
    EcoListNode::Construct();
    vtable = reinterpret_cast<void *>(kKeyNodeVtableAddress);
    keyWordA = 0;
    keyWordB = 0;
    keyWordC = 0;
    keyWordD = 0;
    return this;
}

/* 0x19802920 (thiscall, one argument; ret 4; returns this):
 *   push esi; mov esi, ecx; call 0x19802C90; copy [source+0x0C..0x18] to [esi+0x0C..0x18]; [esi] = 0x19816100; ret 4 */
EcoKeyNode *EcoKeyNode::ConstructFrom(const EcoKeyNode *source)
{
    EcoListNode::Construct();
    keyWordA = source->keyWordA;
    keyWordB = source->keyWordB;
    keyWordC = source->keyWordC;
    keyWordD = source->keyWordD;
    vtable = reinterpret_cast<void *>(kKeyNodeVtableAddress);
    return this;
}

/* 0x19802950 (thiscall, one argument: flags; ret 4; returns this):
 *   push esi; mov esi, ecx; call 0x19802A30; if (flags & 1) { push esi; call operator delete (0x19814822) }; eax = esi; ret 4 */
EcoKeyNode *EcoKeyNode::ScalarDeletingDestructor(uint8_t flags)
{
    ResetToBaseVtable();
    if ((flags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19802A30 (thiscall, ret 0): mov [ecx], 0x198160D0; ret */
void EcoKeyNode::ResetToBaseVtable()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
}

/* 0x19802A40 (thiscall, one argument; ret 4): eax = 1 when the four words of this and other match in order, else 0. */
uint32_t EcoKeyNode::HasSameKey(const EcoKeyNode *other) const
{
    if (keyWordA != other->keyWordA)
        return 0;
    if (keyWordB != other->keyWordB)
        return 0;
    if (keyWordC != other->keyWordC)
        return 0;
    if (keyWordD != other->keyWordD)
        return 0;
    return 1;
}

/* ---- thunks: original calling convention and ret N ---- */

/* 0x19802970 thunk: ConstructWithKey (thiscall, four stack arguments; ret 0x10; eax = this) */
EcoKeyNode *CC_THISCALL S4R_EcoKeyNode_ConstructWithKey(EcoKeyNode *self, uint32_t keyWordA, uint32_t keyWordB, uint32_t keyWordC, uint32_t keyWordD)
{
    EcoKeyNode *result = self->ConstructWithKey(keyWordA, keyWordB, keyWordC, keyWordD);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802A10 thunk: ConstructZeroed (thiscall, no arguments; ret 0; eax = this) */
EcoKeyNode *CC_THISCALL S4R_EcoKeyNode_ConstructZeroed(EcoKeyNode *self)
{
    EcoKeyNode *result = self->ConstructZeroed();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802920 thunk: ConstructFrom (thiscall, one stack argument; ret 4; eax = this) */
EcoKeyNode *CC_THISCALL S4R_EcoKeyNode_ConstructFrom(EcoKeyNode *self, const EcoKeyNode *source)
{
    EcoKeyNode *result = self->ConstructFrom(source);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802950 thunk: ScalarDeletingDestructor (thiscall, one stack argument; ret 4; eax = this) */
EcoKeyNode *CC_THISCALL S4R_EcoKeyNode_ScalarDeletingDestructor(EcoKeyNode *self, uint8_t flags)
{
    EcoKeyNode *result = self->ScalarDeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19802A30 thunk: ResetToBaseVtable (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_EcoKeyNode_ResetToBaseVtable(EcoKeyNode *self)
{
    self->ResetToBaseVtable();
    S4R_NO_TAIL_JUMP();
}

/* 0x19802A40 thunk: HasSameKey (thiscall, one stack argument; ret 4; eax = 0 or 1) */
uint32_t CC_THISCALL S4R_EcoKeyNode_HasSameKey(const EcoKeyNode *self, const EcoKeyNode *other)
{
    uint32_t result = self->HasSameKey(other);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
