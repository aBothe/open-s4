/**
 * @file CStdCargoCounter.cpp
 * @brief CStdCargoCounter (reset 0x46AC80)
 */

#include "s4.h"
#include "util/CStdCargoCounter.hpp"

/* 0x46AC80 (thiscall, no arguments; ret): the pointer at +4 is passed to 0x5AFEF6 (cdecl, one argument), then +4, +8 and +0xC are
   zeroed. */
void CStdCargoCounter::Reset()
{
    ((void (CC_CDECL *)(void *))0x005AFEF6)(buffer);
    buffer = nullptr;
    count8 = 0;
    countC = 0;
}

void CC_THISCALL S4R_CStdCargoCounter_Reset(CStdCargoCounter *self)
{
    self->Reset();
    S4R_NO_TAIL_JUMP();
}
