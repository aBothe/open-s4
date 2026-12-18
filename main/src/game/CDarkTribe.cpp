/**
 * @file CDarkTribe.cpp
 * @brief CDarkTribe: the base-part vptr store of the global object (0x0048FB20, vtable 0x005D69E0).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CDarkTribe.hpp"

/* 0x0048FB20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CDarkTribe::SetVtableOnly()
{
    StoreVtable<kVtable>(reinterpret_cast<void *>(kInstance));
}

void CC_CDECL S4R_CDarkTribe_SetVtableOnly()
{
    CDarkTribe::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
