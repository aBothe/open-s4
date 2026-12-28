/**
 * @file CUnnamedVptrB.cpp
 * @brief CUnnamedVptrB (namespace game::unnamed, dummy name): the base-part vptr store (0x00594070, vtable 0x00604CDC).
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/unnamed/CUnnamedVptrB.hpp"

using game::unnamed::CUnnamedVptrB;

/* operator delete of the game (0x5AFEF6, cdecl, one argument: the block) */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x00594070 (thiscall, no arguments; ret 0): stores the vptr 0x00604CDC at +0x00 and nothing else */
void CUnnamedVptrB::SetVtableOnly()
{
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x00604cdcu)));
}

/* 0x594060 (thiscall, no arguments; ret 0): mov eax, ecx; mov [eax], 0x604CDC; ret */
void *CUnnamedVptrB::SetVtableOnlyReturnThis()
{
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x00604CDCu)));
    return this;
}

void *CC_THISCALL S4R_CUnnamedVptrB_SetVtableOnlyReturnThis(CUnnamedVptrB *self)
{
    void *r = self->SetVtableOnlyReturnThis();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CUnnamedVptrB_SetVtableOnly(CUnnamedVptrB *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x58AA90 (thiscall, one argument: flags; ret 4): SetVtableOnly (0x594070), then operator delete when bit 0 of flags is set; returns this */
void *CUnnamedVptrB::ScalarDeletingDtor(uint32_t flags)
{
    SetVtableOnly();
    if ((flags & 1u) != 0) {
        OPERATOR_DELETE(this);
    }
    return this;
}

void *CC_THISCALL S4R_CUnnamedVptrB_ScalarDeletingDtor(CUnnamedVptrB *self, uint32_t flags)
{
    void *r = self->ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}
