/**
 * @file CUnnamedVptrA.cpp
 * @brief CUnnamedVptrA (namespace game::unnamed, dummy name): the base-part vptr store (0x0058A8B0, vtable 0x00604CD4).
 */

#include "msvc6.h"
#include "StoreVtable.hpp"
#include "game/unnamed/CUnnamedVptrA.hpp"

using game::unnamed::CUnnamedVptrA;

const void *CUnnamedVptrA::Vtable()
{
    static void *const table[] = {reinterpret_cast<void *>(&S4R_CUnnamedVptrA_ScalarDeletingDtor)};
    return table;
}

/* operator delete of the game (0x5AFEF6, cdecl, one argument: the block) */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x0058A8B0 (thiscall, no arguments; ret 0): stores the vptr 0x00604CD4 at +0x00 and nothing else */
void CUnnamedVptrA::SetVtableOnly()
{
    StoreVtable(this, Vtable());
}

/* 0x0058A870 (thiscall, no arguments; ret 0): vptr 0x00604CD4, +0x04 = 0, +0x10 = 1, +0x14 = 0, +0x18 = 0; returns this */
void *CUnnamedVptrA::Construct()
{
    textBegin = 0;
    StoreVtable(this, Vtable());
    lineNumber = 1;
    columnNumber = 0;
    previousColumnNumber = 0;
    return this;
}

/* 0x0058A890 (thiscall, one argument; ret 4): SetVtableOnly, then operator delete when bit 0 of flags is set; returns this */
void *CUnnamedVptrA::ScalarDeletingDtor(uint32_t flags)
{
    SetVtableOnly();
    if ((flags & 1u) != 0) {
        OPERATOR_DELETE(this);
    }
    return this;
}

void CC_THISCALL S4R_CUnnamedVptrA_SetVtableOnly(CUnnamedVptrA *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_CUnnamedVptrA_Construct(CUnnamedVptrA *self)
{
    void *r = self->Construct();
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_THISCALL S4R_CUnnamedVptrA_ScalarDeletingDtor(CUnnamedVptrA *self, uint32_t flags)
{
    void *r = self->ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}
