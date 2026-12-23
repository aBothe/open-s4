/*
 * game/movement/ship/CShipCoast.cpp - CShipCoast::Recompute (0x526BB0, cdecl, one argument: the packed cell; ret 0).
 * Recomputes the coast of a cell of the ship word table (0xA094C8):
 *  - nothing when the cell's kind (byte +1 of the 4-byte cell record at 0x6829A0) is above 8, i.e. not water;
 *  - CollectAround (0x526260) on a local list (no effect outside the call);
 *  - bit 11 of the cell's word is cleared;
 *  - each of the 271 neighbours (offsets at 0x681E58) whose word is at least 0xC000 gets its low byte set to the
 *    MinDistanceCode result of the list at [esp+0x10]. That list's count word is the caller's saved EBP in the original
 *    (a frame misuse: the slot is not the list's count). DECIDED: the list is taken as empty, so the result is 0 (the
 *    code is 10 - 10); the low byte becomes 0. This is a bug of the original, kept as decided (keep the empty-list case).
 */
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/map/MapCell.hpp"
#include "game/movement/ship/CShipCoast.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/movement/ship/CShipRegistryLeaves.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/CellIndex.hpp"
#include "game/map/CellKind.hpp"

namespace game {
namespace movement {
namespace ship {

#define COAST_RING   ((const int *)0x00681E58)    /* 271 neighbour offsets (dwords) */
#define COAST_LIMIT  (*(int *)0x006829AC)         /* the cell count */

void CShipCoast::Recompute(game::map::MapPosition pos)
{
    int W = game::map::Landscape::Get().Size();
    int c = (int)pos.y * W + (int)pos.x;                 /* the unsigned words, as the original's logical shift */
    uint16_t *words = game::map::Landscape::Get().ShipWords();
    if (game::map::IsLandKind(game::map::Landscape::Get().At(game::map::CellIndex((uint32_t)c)).kind))
        return;
    uint32_t local[64];                                  /* the collected list: no effect outside the call */
    local[0] = 0;
    CShipRegistryLeaves::CollectAround(local, pos);
    words[c] &= 0xF7FF;
    for (int k = 0; k < 271; k++) {
        int n = COAST_RING[k] + c;
        if ((unsigned)n >= (unsigned)COAST_LIMIT)
            continue;
        uint32_t w = words[n];
        if (w < 0xC000)
            continue;
        words[n] = (uint16_t)(w & 0xFF00);               /* the empty-list result 0 in the low byte (decided) */
    }
}

}
}
}

void CC_CDECL S4R_ShipCoast_Recompute(uint32_t pos)
{
    game::movement::ship::CShipCoast::Recompute(game::map::MapPosition(pos));
}
