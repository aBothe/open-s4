/* game/map/MapSector.hpp - one sector of the map: the 0x2A-byte records of the table at 0x7DB3A8, 64 x 64 of them, index
   (y << 6) + x (a sector is a 16 x 16 block of cells). The names are by use (darktribe::CAIDarkTribe, CSoundManager, the animal code read them);
   the bytes not listed are not named yet. */
#ifndef S4R_GAME_MAPSECTOR_HPP
#define S4R_GAME_MAPSECTOR_HPP

#include "game/ai/CAIResourceMap.hpp"
#include <stdint.h>
#include <stddef.h>

namespace game::map {

struct MapSector {
    union {
        uint16_t words[16]; /* +0x00: the eight histogram words of CAIResourceMap::Block, then the eight neighbourhood sums */
        struct {
            uint16_t word0;     /* +0x00: the first word (the animal manager's view tests it for zero) */
            uint8_t pad02[0x0C]; /* +0x02 */
            uint16_t value;     /* +0x0E: the value the animal placement compares with its thresholds and kind ranges (the tree count of the sector) */
            uint16_t neighbourSums10[8]; /* +0x10: the eight sums of the 3 by 3 neighbourhood (CAIResourceMap::SumNeighbours, words 8..15) */
        };
    };
    union {
        uint8_t buckets[7]; /* +0x20: the seven buckets of CAIResourceMap::MarkBlock */
        struct {
            uint8_t level;      /* +0x20: a level; the animal code compares it with 100 and 0x78, the dark tribe's visit tests it for nonzero ("marked") */
            uint8_t weight[3];  /* +0x21..+0x23: three counters; their sum and "any nonzero" are tested by the dark tribe */
            uint8_t pad24[3];   /* +0x24 */
        };
    };
    uint8_t flags;      /* +0x27: bit 0 (with a nonzero weight) is the dark tribe's "flagged" test; CSoundManager reads the ambient flags here */
    uint8_t neighbourFlags28; /* +0x28: the OR of the neighbours' flags (CAIResourceMap::SumNeighbours) */
    uint8_t pad29;      /* +0x29 */

    static constexpr unsigned kWidth = 64; /* the table's row length (index = (y << 6) + x) */

    /* the table (0x7DB3A8) */
    static MapSector *Table() { return reinterpret_cast<MapSector *>(::game::ai::CAIResourceMap::State().sectorRecords); }

    /* the sector at (x, y); the index wraps in 32 bits as in the binary */
    static MapSector *At(uint32_t x, uint32_t y) { return Table() + ((y << 6) + x); }

    /* the record of the cell with the index (y << 6) + x (no range check, as the original; the index wraps in 32 bits) */
    static MapSector &Record(uint32_t index) { return Table()[index]; }

    /* the word i of the record (i = 0 to 7 the histogram words, 8 to 15 the neighbourhood sums; no check) */
    uint16_t &Word(unsigned i) { return words[i]; }

    /* bucket i (i = 0 to 6; level is bucket 0; no check) */
    uint8_t &Bucket(unsigned i) { return buckets[i]; }
    const uint8_t &Bucket(unsigned i) const { return buckets[i]; }
};

static_assert(sizeof(MapSector) == 0x2A, "MapSector is 0x2A bytes");
static_assert(offsetof(MapSector, word0) == 0x00, "MapSector layout");
static_assert(offsetof(MapSector, value) == 0x0E, "MapSector layout");
static_assert(offsetof(MapSector, words) == 0x00, "MapSector layout");
static_assert(offsetof(MapSector, buckets) == 0x20, "MapSector layout");
static_assert(offsetof(MapSector, level) == 0x20, "MapSector layout");
static_assert(offsetof(MapSector, weight) == 0x21, "MapSector layout");
static_assert(offsetof(MapSector, neighbourSums10) == 0x10, "MapSector layout");
static_assert(offsetof(MapSector, flags) == 0x27, "MapSector layout");
static_assert(offsetof(MapSector, neighbourFlags28) == 0x28, "MapSector layout");

} /* namespace game::map */

#endif
