/**
 * @file CNetInputProcessor.cpp
 * @brief CNetInputProcessor: the base-part vptr store of the global object (0x004B87D0, vtable 0x005D7B6C).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CNetInputProcessor.hpp"

/* 0x4B87D0 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CNetInputProcessor::SetVtableOnly()
{
    StoreVtable<kVtable>(reinterpret_cast<void *>(kInstance));
}

void CC_CDECL S4R_CNetInputProcessor_SetVtableOnly()
{
    CNetInputProcessor::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
