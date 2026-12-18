/**
 * @file CUnnamedVptrA.cpp
 * @brief CUnnamedVptrA (namespace game::unnamed, dummy name): the base-part vptr store (0x0058A8B0, vtable 0x00604CD4).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/unnamed/CUnnamedVptrA.hpp"

using game::unnamed::CUnnamedVptrA;

/* 0x0058A8B0 (thiscall, no arguments; ret 0): stores the vptr 0x00604CD4 at +0x00 and nothing else */
void CUnnamedVptrA::SetVtableOnly()
{
    StoreVtable<0x00604cd4u>(this);
}

void CC_THISCALL S4R_CUnnamedVptrA_SetVtableOnly(CUnnamedVptrA *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
