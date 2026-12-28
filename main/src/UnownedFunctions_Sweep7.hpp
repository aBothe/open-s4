/* UnownedFunctions_Sweep7.hpp - game functions of S4_Main.exe that no class owns in the listing (sweep slice 7). Two trace
 * switches for the BB_Support trace level 0xBE, a counter that is incremented and returned (its global has no name yet), and
 * a dword read at +0x10 of a block passed as this (the block's class is not known). Free functions, not members, for that reason.
 */
#ifndef S4R_UNOWNEDFUNCTIONS_SWEEP7_HPP
#define S4R_UNOWNEDFUNCTIONS_SWEEP7_HPP

#include "msvc6.h"

/* 0x508FE0 (cdecl, no arguments; ret 0): enables the BB_Support trace level 0xBE. */
void CC_CDECL S4R_EnableTraceLevel0xBE_Sweep7(void);

/* 0x509010 (cdecl, no arguments; ret 0): disables the BB_Support trace level 0xBE. */
void CC_CDECL S4R_DisableTraceLevel0xBE_Sweep7(void);

/* 0x4FAED0 (cdecl, no arguments; ret 0): increments the dword at 0x7D2804 and returns the new value in eax. */
uint32_t CC_CDECL S4R_NextCounter_Sweep7(void);

/* 0x4FDB70 (thiscall, one stack argument: the index; ret 4; returns eax): the dword at index of the array that starts at +0x10
 * of this. The owning class is not known, so self is void *. */
uint32_t CC_THISCALL S4R_IndexedDwordAt10_Sweep7(void *self, uint32_t index);

#endif /* S4R_UNOWNEDFUNCTIONS_SWEEP7_HPP */
