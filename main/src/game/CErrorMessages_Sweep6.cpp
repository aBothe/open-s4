/* game/CErrorMessages_Sweep6.cpp - CErrorMessages::CopyCode (0x4E3AD0), see game/CErrorMessages.hpp */
#include "msvc6.h"
#include "game/CErrorMessages.hpp"

/* 0x4E3AD0 (thiscall: ecx = the code cell; one stack argument (a pointer to the code); ret 4; eax = the cell) */
uint32_t *CErrorMessages::CopyCode(uint32_t *destination, const uint32_t *source)
{
    *destination = *source;
    return destination;
}

/* hook entry of 0x4E3AD0 (global thunk, thiscall) */
uint32_t *CC_THISCALL S4R_CErrorMessages_CopyCode(uint32_t *destination, const uint32_t *source)
{
    CErrorMessages::CopyCode(destination, source);
    S4R_NO_TAIL_JUMP();
    return destination;
}
