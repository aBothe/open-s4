/**
 * @file CTutorial.cpp
 * @brief CTutorial: the base-part vptr store of the global object (0x004BBE20, vtable 0x005D7FBC).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CTutorial.hpp"

/* 0x004BBE20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CTutorial::SetVtableOnly()
{
    StoreVtable<kVtable>(reinterpret_cast<void *>(kInstance));
}

void CC_CDECL S4R_CTutorial_SetVtableOnly()
{
    CTutorial::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
