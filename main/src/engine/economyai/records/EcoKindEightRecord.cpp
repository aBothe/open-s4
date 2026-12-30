/*
 * EcoKindEightRecord.cpp - the constructor and the deleting destructor of EcoKindEightRecord (see EcoKindEightRecord.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoKindEightRecord.hpp"

namespace engine::economyai {

namespace {

/* the record kind and subKind the constructor stores */
constexpr int32_t kKindEightRecordKind = 8;
constexpr int32_t kKindEightRecordSubKind = 2;

} /* namespace */

/* 0x19805220 (thiscall, ret 0; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; xor eax,eax; mov [esi],0x19816194; mov [esi+0x20],eax; mov [esi+0x2C],eax;
 *   mov [esi+0x40],eax; mov [esi+0x10],8; mov [esi+0x14],2; mov byte [esi+0x3C],1; mov eax,esi; pop esi; ret */
EcoKindEightRecord *EcoKindEightRecord::Construct()
{
    EcoListNode::ConstructBase(&listNode);
    listNode.StoreVtable(kVtableAddress);
    storedValue = 0;
    key2C = 0;
    key40 = 0;
    kind = kKindEightRecordKind;
    subKind = kKindEightRecordSubKind;
    *reinterpret_cast<uint8_t *>(&key3C) = 1;
    return this;
}

/* 0x19805250 (thiscall, one argument: flags; ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x19805270 (mov [ecx],0x198160D0; ret); test byte [esp+8],1; je skip; push esi;
 *   call operator delete (0x19814822); add esp,4; skip: mov eax,esi; pop esi; ret 4 */
EcoKindEightRecord *EcoKindEightRecord::DeletingDestructor(uint8_t flags)
{
    EcoListNode::StoreBaseVtable(&listNode);
    if ((flags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* ---- thunks: original calling convention and ret N ---- */

EcoKindEightRecord *CC_THISCALL S4R_EcoKindEightRecord_Construct(EcoKindEightRecord *self)
{
    EcoKindEightRecord *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoKindEightRecord *CC_THISCALL S4R_EcoKindEightRecord_DeletingDestructor(EcoKindEightRecord *self, uint8_t flags)
{
    EcoKindEightRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
