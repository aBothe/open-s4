/*
 * EcoCodeSet.cpp - the predicate of EconomyAI.dll (0x1980E1D0, see EcoCodeSet.hpp). The listing is a switch: codes 7 to 36 index a byte
 * table at 0x1980E200 (0 selects the true target 0x1980E1EB, 1 the false target 0x1980E1F0); codes outside that range are false.
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoCodeSet.hpp"

namespace engine::economyai {

/* 0x1980E1D0 (stdcall, one argument: the code; ret 4; bool in al) */
bool IsListedCode(int32_t code)
{
    switch (code) {
    case 7:
    case 9:
    case 10:
    case 11:
    case 16:
    case 20:
    case 24:
    case 36:
        return true;
    default:
        return false;
    }
}

/* hook thunk: the calling convention and the stack cleanup of the original; S4R_NO_TAIL_JUMP keeps the ret visible */
bool CC_STDCALL S4R_IsListedCode(int32_t code)
{
    const bool result = IsListedCode(code);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
