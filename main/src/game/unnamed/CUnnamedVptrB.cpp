/**
 * @file CUnnamedVptrB.cpp
 * @brief CUnnamedVptrB (namespace game::unnamed, dummy name): the base-part vptr store (0x00594070, vtable 0x00604CDC).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/unnamed/CUnnamedVptrB.hpp"

using game::unnamed::CUnnamedVptrB;

/* 0x00594070 (thiscall, no arguments; ret 0): stores the vptr 0x00604CDC at +0x00 and nothing else */
void CUnnamedVptrB::SetVtableOnly()
{
    StoreVtable<0x00604cdcu>(this);
}

/* 0x594060 (thiscall, no arguments; ret 0): mov eax, ecx; mov [eax], 0x604CDC; ret */
void *CUnnamedVptrB::SetVtableOnlyReturnThis()
{
    StoreVtable<0x00604CDCu>(this);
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
