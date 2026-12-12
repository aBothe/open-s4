/*
 * game/movement/ShipCoastMap.cpp - the border routines of the ship coast map (CShipCoastMap, see ShipCoastMap.hpp):
 * 0x526710 (cdecl: buffer, row; ret 0) and 0x526750 (cdecl: buffer, start; ret 0). Both work on the temporary byte
 * buffer of the map initializer 0x526790 (not yet rebuilt), with the row length s = W + 4 (W = the row width at 0x6829A8).
 *
 * Each byte they visit becomes 0xC5 when its low bit is set and 0xC2 otherwise (the listing: 0xC2 + 3 when the bit is set).
 * 0x526710 visits the s cells of one row (start index row * s); 0x526750 visits the s cells of one column (start, then
 * step s, s cells). Argument order checked against the call sites in 0x526790: "push 2; push esi" gives (buffer, row 2),
 * "push edi; push esi" gives (buffer, start edi).
 */
#include "s4.h"
#include "game/movement/ShipCoastMap.hpp"
#include "game/movement/WalkTables.hpp"

namespace game {
namespace movement {

/* the byte of one visited cell: 0xC5 when its low bit is set, else 0xC2 (0x526720 / 0x52676E) */
static uint8_t CoastByte(uint8_t old)
{
    return (uint8_t)(0xC2 + ((old & 1) ? 3 : 0));
}

/* 0x526710 (cdecl, buffer and row; ret 0): the s cells of the row (row * s) */
void CShipCoastMap::FillRow(uint8_t *buffer, int row)
{
    int s = WALK_ROW_WIDTH + 4;
    int first = s * row;
    int last = first + s - 1;
    for (int c = first; c <= last; c++)
        buffer[c] = CoastByte(buffer[c]);
}

/* 0x526750 (cdecl, buffer and start; ret 0): the s cells of a column, from start with step s */
void CShipCoastMap::FillColumn(uint8_t *buffer, int start)
{
    int s = WALK_ROW_WIDTH + 4;
    int last = start + (s - 1) * s;
    for (int c = start; c <= last; c += s)
        buffer[c] = CoastByte(buffer[c]);
}

}
}

void CC_CDECL S4R_ShipCoastMap_FillRow(uint8_t *buffer, int row) { game::movement::CShipCoastMap::FillRow(buffer, row); }
void CC_CDECL S4R_ShipCoastMap_FillColumn(uint8_t *buffer, int start) { game::movement::CShipCoastMap::FillColumn(buffer, start); }
