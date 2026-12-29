/* game/movement/ship/CShipRegistryLeaves.hpp - the leaf routines of the ship registry (see CShipRegistryLeaves.cpp) */
#ifndef S4R_GAME_MOVEMENT_SHIP_CSHIPREGISTRYLEAVES_HPP
#define S4R_GAME_MOVEMENT_SHIP_CSHIPREGISTRYLEAVES_HPP

#include "game/movement/ship/ShipBucketTable.hpp"
#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "game/movement/ship/ShipCellBucket.hpp"

namespace game {
namespace movement {
namespace ship {

class CShipRegistryLeaves {
public:
    /* table A at 0x9F90B4: one ShipCellBucket per bucket index ((y >> 4) << 6) + (x >> 4) */
    static ShipCellBucket *TableA() { return ShipBucketTable::Instance().buckets; }

    /* 0x5265A0 (cdecl; returns the free slot's address or 0) */
    static uint32_t *FindFreeSlot(game::map::MapPosition pos);
    /* 0x526660 (cdecl; returns 1 when the cell was removed) */
    static int RemoveCell(game::map::MapPosition cell);
    /* 0x526580 (cdecl; returns 1 when the cell was registered) */
    static int RegisterCell(game::map::MapPosition cell);
    /* 0x5264B0 (thiscall, one argument; ret 4): appends to the list (count at +0, items from +4) */
    static void ListAppend(uint32_t *list, uint32_t value);
    /* 0x5264D0 (thiscall, three arguments; ret 0xC): collects the near occupied slots; returns the slots passed */
    static int CollectNear(uint32_t *list, uint32_t x, uint32_t y, uint32_t target);
    /* 0x5261B0 (thiscall, one argument; ret 4): 10 minus the second smallest distance below 10 (10 for the empty list) */
    static int MinDistanceCode(uint32_t *list, uint32_t target);
    /* 0x526260 (thiscall, one argument; ret 4): collects the cells within 18 of the position from the buckets around it */
    static int CollectAround(uint32_t *list, uint32_t p);
    /* 0x526480 (cdecl, two arguments: the packed cells a, b; ret 0, the caller pops): the hex distance of the two cells. The
       packed cell has x in the low word and y in the high word; dx = x(b) - x(a) (unsigned low words), dy = y(b) - y(a)
       (signed high words, sar 16), then game::map::HexDistance(dx, dy) (0x51BCA0). */
    static int PackedDistance(uint32_t a, uint32_t b);
};

}
}
}

uint32_t CC_CDECL S4R_ShipRegistry_FindFreeSlot(uint32_t pos);
int CC_CDECL S4R_ShipRegistry_RemoveCell(uint32_t cell);
int CC_CDECL S4R_ShipRegistry_RegisterCell(uint32_t cell);
void CC_THISCALL S4R_ShipRegistry_ListAppend(uint32_t *list, uint32_t value);
int CC_THISCALL S4R_ShipRegistry_CollectNear(uint32_t *list, uint32_t x, uint32_t y, uint32_t target);
int CC_THISCALL S4R_ShipRegistry_MinDistanceCode(uint32_t *list, uint32_t target);
int CC_THISCALL S4R_ShipRegistry_CollectAround(uint32_t *list, uint32_t p);
int CC_CDECL S4R_ShipRegistry_PackedDistance(uint32_t a, uint32_t b); /* 0x526480 */

#endif
