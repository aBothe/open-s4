/* game/movement/ship/CShipSearch.hpp - the ship's path search and its checks (see CShipSearch.cpp) */
#ifndef S4R_GAME_MOVEMENT_SHIP_CSHIPSEARCH_HPP
#define S4R_GAME_MOVEMENT_SHIP_CSHIPSEARCH_HPP

#include "msvc6.h"
#include "game/movement/CWalking.hpp"

namespace game {
namespace movement {
namespace ship {

class CShipSearch {
public:
    /* 0x526D90 (cdecl; returns 1 when the cell was removed and its coast recomputed) */
    static int RemoveAndRecompute(game::map::MapPosition cell);
    /* 0x526CF0 (cdecl; returns 1 when the cell was registered and marked) */
    static int RegisterAndMark(game::map::MapPosition cell);
    /* 0x526D40 (cdecl, one argument: the cell; returns 1 or 0): the two tests RegisterAndMark makes before it registers the cell,
       the ship word of the cell with (word & 0xCB00) == 0xC000 and a free slot in the registry (CShipRegistryLeaves::FindFreeSlot).
       The name is a guess from that use; the original does not call RegisterAndMark. */
    static int CanRegister(game::map::MapPosition cell);
    /* 0x525490 (the search; returns 1 when a path is found) */
    static int Search(game::map::MapPosition start, game::map::MapPosition goal, uint8_t *out);
    /* 0x526DC0 (cdecl, two arguments: to, from): the ship moves from one cell to another. RemoveAndRecompute(from), then
       RegisterAndMark(to); when that fails and the removal succeeded, RegisterAndMark(from) restores the old cell. The name is a guess. */
    static bool RemoveAndRegister(game::map::MapPosition to, game::map::MapPosition from);
    /* 0x526E00 (cdecl, one argument: the packed position (y << 16) + x; plain ret; returns eax): RegisterAndMark(position) when the
       cell's word in CellWords() is nonzero, else the argument with its low byte cleared (the original's xor al, al).
       Defined in CShipSearch_WordGate_Sweep11.cpp. */
    static uint32_t RegisterAndMarkWhenWordSet(uint32_t position);
    /* 0x526E40 (the same argument and return; RemoveAndRecompute in the nonzero case) */
    static uint32_t RemoveAndRecomputeWhenWordSet(uint32_t position);
};

}
}
}

int CC_CDECL S4R_ShipSearch_RemoveAndRecompute(uint32_t cell);
int CC_CDECL S4R_ShipSearch_RegisterAndMark(uint32_t cell);
int CC_CDECL S4R_ShipSearch_CanRegister(uint32_t cell); /* 0x526D40 */
int CC_CDECL S4R_ShipSearch_RemoveAndRegister(uint32_t to, uint32_t from);
uint32_t CC_CDECL S4R_ShipSearch_RegisterAndMarkWhenWordSet(uint32_t position); /* 0x526E00 */
uint32_t CC_CDECL S4R_ShipSearch_RemoveAndRecomputeWhenWordSet(uint32_t position); /* 0x526E40 */
int CC_THISCALL S4R_CWalkingShip_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out);

#endif
