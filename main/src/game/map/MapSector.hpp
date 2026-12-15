/* game/map/MapSector.hpp - one sector of the map: the 0x2A-byte records of the table at 0x7DB3A8, 64 x 64 of them, index
   (y << 6) + x (a sector is a 16 x 16 block of cells). The names are by use (darktribe::CAIDarkTribe, CSoundManager, AnimalSpots read them);
   the bytes not listed are not named yet. */
#ifndef S4R_GAME_MAPSECTOR_HPP
#define S4R_GAME_MAPSECTOR_HPP

#include "msvc6.h"

namespace game::map {

struct MapSector {
    uint8_t pad00[0x20];
    uint8_t marked;     /* +0x20: nonzero when the sector is marked (the dark tribe's visit tests it) */
    uint8_t weight[3];  /* +0x21..+0x23: three counters; their sum and "any nonzero" are tested by the dark tribe */
    uint8_t pad24[3];   /* +0x24 */
    uint8_t flags;      /* +0x27: bit 0 (with a nonzero weight) is the dark tribe's "flagged" test; CSoundManager reads the ambient flags here */
    uint8_t pad28[2];   /* +0x28 */

    static constexpr unsigned kWidth = 64; /* the table's row length (index = (y << 6) + x) */

    /* the table (0x7DB3A8) */
    static MapSector *Table() { return reinterpret_cast<MapSector *>(0x007DB3A8); }

    /* the sector at (x, y); the index wraps in 32 bits as in the binary */
    static MapSector *At(uint32_t x, uint32_t y) { return Table() + ((y << 6) + x); }
};

static_assert(sizeof(MapSector) == 0x2A, "MapSector is 0x2A bytes");
static_assert(offsetof(MapSector, marked) == 0x20, "MapSector layout");
static_assert(offsetof(MapSector, weight) == 0x21, "MapSector layout");
static_assert(offsetof(MapSector, flags) == 0x27, "MapSector layout");

} /* namespace game::map */

#endif
