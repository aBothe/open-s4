/* game/map/CountSettlersOnSector.hpp - the count of the settlers of the given players and kinds that stand near a position, in a
   given sector (no RTTI and no owner class; the name is a guess from the walk). Namespace game::map.

   Original: 0x51DBE0 (cdecl, seven stack arguments: x, y, radius, the zero-ended player list, the zero-ended kind list, the sector,
   the limit; plain ret). The settlers of each (player, kind) pair are the chain CSettlers::Lookup(player, kind) (the +0x2A links).
   An object counts when its hex distance from (x, y) is at most the radius and the tile under its position (TileIds, of the
   TileRecord) is in the sector. The count stops at the limit. The return value is the count (at the limit) or the count plus one
   (at the end of the lists): the original's two exits differ, and both are kept. */
#ifndef S4R_GAME_MAP_COUNTSETTLERSONSECTOR_HPP
#define S4R_GAME_MAP_COUNTSETTLERSONSECTOR_HPP

#include "msvc6.h"

namespace game::map {

/* 0x51DBE0 (cdecl, seven stack arguments; plain ret; returns eax) */
uint32_t CountSettlersOnSector(int32_t x, int32_t y, int32_t radius, const uint32_t *players, const uint32_t *kinds,
                               uint32_t sector, int32_t limit);

} // namespace game::map

/* the hook entry (cdecl, seven stack arguments) */
uint32_t CC_CDECL S4R_CountSettlersOnSector(int32_t x, int32_t y, int32_t radius, const uint32_t *players, const uint32_t *kinds,
                                            uint32_t sector, int32_t limit); /* 0x51DBE0 (cdecl, plain ret) */

#endif
