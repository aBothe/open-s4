/*
 * game/movement/ship/CShipMark.cpp - CShipMark::MarkCell (0x526AE0, cdecl, one argument: the packed cell; ret 0). Marks a cell of
 * the ship word table (0xA094C8) with bit 11, then updates the low byte of each neighbour that already has bits 14 and 15
 * set. The neighbours are the 271 offsets of the table at 0x681E58 (dwords); each neighbour gets a code from the byte table
 * at 0x5F8132 (stride 4, entry k) and the low nibble b and the high nibble h of its byte:
 *   a = 10 - code; if a >= b the byte becomes (b << 4) | a;
 *   else if a < h the byte stays; else the byte becomes (a << 4) | b.
 * The cell itself is only marked when its kind (byte +1 of the 4-byte cell record at 0x6829A0) is 8 or below, i.e. water.
 * Names are by use: the kind, the ship word, the code table; verified by reading only.
 */
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/map/MapCell.hpp"
#include "game/movement/ship/CShipMark.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/CellIndex.hpp"
#include "game/map/CellKind.hpp"

namespace game {
namespace movement {
namespace ship {

#define MARK_RING     ((const int *)0x00681E58)          /* 271 neighbour offsets (dwords), entry k at +4k */
#define MARK_CODE     ((const uint8_t *)0x005F8132)      /* the code of entry k at +4k */
#define MARK_LIMIT    (*(int *)0x006829AC)               /* the cell count: a neighbour at or above it is skipped */

void CShipMark::MarkCell(game::map::MapPosition cell)
{
    int W = game::map::Landscape::Get().Size();
    int c = (int)cell.y * W + (int)cell.x;
    uint16_t *words = game::map::Landscape::Get().ShipWords();
    if (game::map::IsLandKind(game::map::Landscape::Get().At(game::map::CellIndex((uint32_t)c)).kind))
        return;
    words[c] |= 0x0800;                                   /* the byte at +1 gets 8: bit 11 */
    for (int k = 0; k < 271; k++) {
        int n = MARK_RING[k] + c;
        if ((unsigned)n >= (unsigned)MARK_LIMIT)
            continue;
        uint32_t w = words[n];
        if (w < 0xC000)
            continue;
        int code = MARK_CODE[4 * k];
        int a = 10 - code;
        int b = (int)(w & 0xF);
        int byte;
        if (a >= b) {
            byte = (b << 4) | a;
        } else {
            int h = (int)((w >> 4) & 0xF);
            if (a < h)
                byte = (int)(w & 0xFF);
            else
                byte = (a << 4) | b;
        }
        words[n] = (uint16_t)((w & 0xFF00) | (uint32_t)byte);
    }
}

}
}
}

void CC_CDECL S4R_ShipMark_MarkCell(uint32_t cell)
{
    game::movement::ship::CShipMark::MarkCell(game::map::MapPosition(cell));
}
