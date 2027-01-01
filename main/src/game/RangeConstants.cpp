/* game/RangeConstants.cpp - 0x454900 (jmp to 0x454910) with the body of 0x454910, cdecl, ret 0.
 * Listing of the body: mov dword [0x731D70],0x8CCC; mov dword [0x731D74],0xA666; mov dword [0x731D78],0xC000; ret.
 * The globals are unnamed; their meaning is unknown (no reader checked yet). */
#include "msvc6.h"
#include "game/RangeConstants.hpp"
#include "game/roles/SettlerTables.hpp"

void CC_CDECL S4R_StoreRangeConstants_454900(void)
{
    game::roles::SettlerTables::Instance().scaledPercents[0] = 0x00008CCCu;
    game::roles::SettlerTables::Instance().scaledPercents[1] = 0x0000A666u;
    game::roles::SettlerTables::Instance().scaledPercents[2] = 0x0000C000u;
}
