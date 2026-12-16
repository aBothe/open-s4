/* game/map/TileRecord.hpp - TileRecord (no RTTI, the name is a guess): one entry of the table of 20-byte records at 0x9040F8,
   a tile of the original's pathing. A cell reaches its tile through a word per cell that holds the record's index (the pointers
   at 0x681DFC and 0x9A4124); the tiles of a 16x16 block form doubly linked chains (heads at 0x83DC2C). The names owner, sector
   and ecoSector are the ones of the game's trace text in CWalking::GoalCheck (0x523C90). Namespace game::map.

   Only CTiles (TilesAndLinks.cpp of the original, not rebuilt) writes the records; the rebuild reads them:
     0x51E710, 0x51E790, 0x51E920  the free list: rebuild it, take a record, free a record (a free record has all flags set and
                                   keeps the ids of its free-list neighbours at +4 and +8)
     0x51E880, 0x51E8D0            a new tile from flags and position; a new tile as a copy of another one
     0x51E5A0, 0x51E650            link a tile into the chain of its block, unlink it
     0x5200B0, 0x520E60            flags, cell count and position while tiles are built and split
     0x5227C0, 0x522B40            flags and cell count when a cell leaves its tile
     0x522490, 0x522B40            the sector
     0x5223B0                      the eco sector
     0x51EDF0, 0x51F100            the pointer to the link list */
#ifndef S4R_GAME_MAP_TILERECORD_HPP
#define S4R_GAME_MAP_TILERECORD_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"

namespace game::map {

class TileRecord {
public:
    static TileRecord &At(uint32_t index) { return reinterpret_cast<TileRecord *>(0x009040F8)[index]; }

    /* all flags of the tile; the low nibble is the owning player */
    uint32_t Flags() const { return flags_; }
    /* the player that owns the tile */
    uint32_t OwningPlayer() const { return flags_ & 0xF; }
    /* the number of cells of the tile, 0 to 256 */
    uint32_t CellCount() const { return (flags_ >> 13) & 0x1FF; }
    /* the sector id */
    uint16_t Sector() const { return sector_; }
    /* the index of the eco sector in the table 0x7798A4; 0 for none */
    uint16_t EcoSector() const { return ecoSector_; }
    /* the position of the tile */
    MapPosition Position() const { return pos_; }
    /* the index of the previous record of the chain; 0 at the head */
    uint16_t PrevId() const { return prevId_; }
    /* the index of the next record of the chain; 0 ends it */
    uint16_t NextId() const { return nextId_; }
    /* the links of the tile: a count byte, and from +4 the indices of the linked tiles */
    uint16_t *Words() const { return words_; }

private:
    uint32_t    flags_;     /* +0x00 */
    uint16_t    sector_;    /* +0x04 */
    uint16_t    ecoSector_; /* +0x06 */
    MapPosition pos_;       /* +0x08 */
    uint16_t    prevId_;    /* +0x0C */
    uint16_t    nextId_;    /* +0x0E */
    uint16_t   *words_;     /* +0x10 */

    static void CheckLayout()
    {
        static_assert(sizeof(TileRecord) == 0x14, "TileRecord size");
        static_assert(offsetof(TileRecord, flags_) == 0x00, "TileRecord::flags_");
        static_assert(offsetof(TileRecord, sector_) == 0x04, "TileRecord::sector_");
        static_assert(offsetof(TileRecord, ecoSector_) == 0x06, "TileRecord::ecoSector_");
        static_assert(offsetof(TileRecord, pos_) == 0x08, "TileRecord::pos_");
        static_assert(offsetof(TileRecord, prevId_) == 0x0C, "TileRecord::prevId_");
        static_assert(offsetof(TileRecord, nextId_) == 0x0E, "TileRecord::nextId_");
        static_assert(offsetof(TileRecord, words_) == 0x10, "TileRecord::words_");
    }
};

} /* namespace game::map */

#endif
