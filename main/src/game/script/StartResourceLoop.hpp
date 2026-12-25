/*
 * StartResourceLoop.hpp - the start resource loop of 0x4B2800 (the owning class is not named)
 */
#ifndef S4R_STARTRESOURCELOOP_HPP
#define S4R_STARTRESOURCELOOP_HPP

#include "msvc6.h"

/* 0x4B2800 (stdcall, one argument: the object; ret 4): when the object's state dword (+0x24) is 1, for each index below the count
   (+0x58) the value at +0x5C + 4 * i (0 skips, 1 gives 0, n gives n - 1) starts the resources of CGameScriptManager with the
   level (+0x28), the numbers at +0xEC + 4 * i and +0x110 + 4 * i, the index + 1 and that value. Hook entry point. */
void CC_STDCALL S4R_StartResourceLoop_4B2800(void *self);

#endif
