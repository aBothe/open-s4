/* game/RangeConstants.cpp - 0x454900 (jmp to 0x454910) with the body of 0x454910, cdecl, ret 0.
 * Listing of the body: mov dword [0x731D70],0x8CCC; mov dword [0x731D74],0xA666; mov dword [0x731D78],0xC000; ret.
 * The globals are unnamed; their meaning is unknown (no reader checked yet). */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/RangeConstants.hpp"

namespace {

const uintptr_t kConstantA = EXE_ADDRESS(0x00731D70u); /* dword, 0x8CCC */
const uintptr_t kConstantB = EXE_ADDRESS(0x00731D74u); /* dword, 0xA666 */
const uintptr_t kConstantC = EXE_ADDRESS(0x00731D78u); /* dword, 0xC000 */

/* the dword at an address of the range constants (the three above) */
uint32_t &Uint32At(uintptr_t address)
{
    return GAME_VAR(uint32_t, address);
}

} /* namespace */

void CC_CDECL S4R_StoreRangeConstants_454900(void)
{
    Uint32At(kConstantA) = 0x00008CCCu;
    Uint32At(kConstantB) = 0x0000A666u;
    Uint32At(kConstantC) = 0x0000C000u;
}
