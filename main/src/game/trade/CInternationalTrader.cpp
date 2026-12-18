/**
 * @file CInternationalTrader.cpp
 * @brief CInternationalTrader (namespace game::trade): the base-part vptr store (0x4B1180, vtable 0x5D76E8).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/trade/CInternationalTrader.hpp"

using game::trade::CInternationalTrader;

/* 0x4B1180 (thiscall, no arguments; ret 0): stores the vptr 0x5D76E8 at +0x00 and nothing else */
void CInternationalTrader::SetVtableOnly()
{
    StoreVtable<kVtable>(this);
}

void CC_THISCALL S4R_CInternationalTrader_SetVtableOnly(CInternationalTrader *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
