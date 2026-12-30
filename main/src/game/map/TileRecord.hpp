/* game/map/TileRecord.hpp - TileRecord (no RTTI, the name is a guess): one entry of the table of 20-byte records at 0x9040F8,
   a tile of the original's pathing. A cell reaches its tile through a word per cell that holds the record's index (the pointers
   at 0x681DFC and 0x9A4124); the tiles of a 16x16 block form doubly linked chains (heads at 0x83DC2C). The names owner, sector
   and ecoSector are the ones of the game's trace text in CWalking::GoalCheck (0x523C90). Namespace game::map.

   The rebuild reads the records and writes the flags and the position of a record in CTilingBlock::Publish (0x5200B0),
   the only rebuilt writer so far. Other records are written by the original's tiling code at 0x51E500-0x522D30: the start of
   that range is CTiles in TilesAndLinks.cpp (by its trace texts), the source file of the rest is not known. All stores found
   by a scan of the exe for the table address are in that range (a store through a pointer handed to another function
   would not show up). The main ones:
     0x51E710, 0x51E790, 0x51E920  the free list: rebuild it, take a record, free a record (a free record has all flags set and
                                   keeps the ids of its free-list neighbours at +4 and +8)
     0x51E880, 0x51E8D0            a new tile from flags and position; a new tile as a copy of another one
     0x51E5A0, 0x51E650            link a tile into the chain of its block, unlink it
     0x5200B0, 0x520E60            flags, cell count and position while tiles are built and split
     0x5227C0, 0x522B40            flags and cell count when a cell leaves its tile
     0x522490, 0x522B40, 0x521164  the sector
     0x5223B0, 0x5216A9, 0x52176B  the eco sector
     0x51EDF0, 0x51F100, 0x520CA2, 0x520D0B  the pointer to the link list */
#ifndef S4R_GAME_MAP_TILERECORD_HPP
#define S4R_GAME_MAP_TILERECORD_HPP

#include "game/map/CTilingState.hpp"
#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "game/map/TileLinkList.hpp"

namespace game::map {

class TileRecord {
public:
    static TileRecord &At(uint32_t index) { return reinterpret_cast<TileRecord *>(CTilingState::Instance().records)[index]; }

    /* all flags of the tile; the low nibble is the owning player */
    uint32_t Flags() const { return flags_; }
    /* the player that owns the tile */
    uint32_t OwningPlayer() const { return flags_ & 0xF; }
    /* the number of cells of the tile, 0 to 256 */
    uint32_t CellCount() const { return (flags_ >> 13) & 0x1FF; }
    /* sets the cell count (flag bits 13..21), keeps the other flags */
    void SetCellCount(uint32_t count) { flags_ = (flags_ & 0xFFC01FFFu) | ((count & 0x1FFu) << 13); }
    /* the dword at +0x04 as the callers outside game\map read it: the sector in the low half, the eco sector in the high half */
    uint32_t SectorDword() const { return *reinterpret_cast<const uint32_t *>(&sector_); }
    uint32_t SectorKey() const { return sector_; }
    uint32_t EcoSectorIndex() const { return ecoSector_; }
    /* the sector id */
    uint16_t Sector() const { return sector_; }
    void SetSector(uint16_t sector) { sector_ = sector; }
    /* the index of the eco sector in the table 0x7798A4; 0 for none */
    uint16_t EcoSector() const { return ecoSector_; }
    void SetEcoSector(uint16_t ecoSector) { ecoSector_ = ecoSector; }
    /* the position of the tile */
    MapPosition Position() const { return pos_; }
    /* the index of the previous record of the chain; 0 at the head */
    uint16_t PrevId() const { return prevId_; }
    /* the index of the next record of the chain; 0 ends it */
    uint16_t NextId() const { return nextId_; }
    /* the chain links, written when a tile is linked into or out of its block's chain (0x51E5A0, 0x51E650) */
    void SetPrevId(uint16_t id) { prevId_ = id; }
    void SetNextId(uint16_t id) { nextId_ = id; }
    /* the link list of the tile (+0x10, a pointer into the word pool 0x873E04): the indices of the linked tiles. The name is a guess from the readers (0x51F270, 0x522F50, the link walks of CTiling). */
    TileLinkList *Links() const { return links_; }
    /* the same pointer typed as words: kept for the callers outside game\map (AStarTilingFindPath.cpp, CEcoManager.cpp,
       CWalking_Walk.cpp), which read it as words; move them to Links() when those files are next touched */
    uint16_t *Words() const { return reinterpret_cast<uint16_t *>(links_); }
    void SetLinks(TileLinkList *links) { links_ = links; }
    /* the position as the raw dword at +0x08 (the packed (y << 16) + x of MapPosition), for the readers that take it whole */
    uint32_t RawPosition() const { return *reinterpret_cast<const uint32_t *>(&pos_); }
    void SetRawPosition(uint32_t raw) { *reinterpret_cast<uint32_t *>(&pos_) = raw; }
    /* the free-list links of a free record (0x51E710, 0x51E790, 0x51E920): the dword at +4 is the id of the previous free record,
       the dword at +8 the id of the next one (9 and 0x7FFF end the list). They share the storage of the sector and the position. */
    uint32_t FreePrevId() const { return *reinterpret_cast<const uint32_t *>(&sector_); }
    void SetFreePrevId(uint32_t id) { *reinterpret_cast<uint32_t *>(&sector_) = id; }
    uint32_t FreeNextId() const { return RawPosition(); }
    void SetFreeNextId(uint32_t id) { SetRawPosition(id); }
    /* the same two dwords as references, for the list heads that live in records (CTiling) */
    uint32_t &FreePrevIdReference() { return *reinterpret_cast<uint32_t *>(&sector_); }
    uint32_t &FreeNextIdReference() { return *reinterpret_cast<uint32_t *>(&pos_); }

    /* writers used by CTilingBlock::Publish: the flags (+0x00) and the position (+0x08) of the tile */
    void SetFlags(uint32_t flags) { flags_ = flags; }
    void SetPosition(MapPosition pos) { pos_ = pos; }
    /* the sector and the eco sector (+0x04, +0x06) set to 0, as a new tile starts (0x51E880) */
    void ClearSectors() { sector_ = 0; ecoSector_ = 0; }
    /* the word pool the link lists are taken from (the original's address 0x873E04) */
    static uint16_t *WordPool() { return CTilingState::Instance().wordPool; }

    /* 0x51F270 (cdecl, one stack argument: the index; plain ret; name is a guess): when the index is 10 to 0x7FFE (unsigned
       range check) and the record is in use (flags below 0xFFFFFFFD, unsigned), releases the record's link list with
       TileLinks::ReleaseEntries and frees the record with the original 0x51E920. Does nothing otherwise. */
    static void Release(uint32_t index);
    /* 0x51EDF0 (cdecl, two arguments: the word-pool indices dst and src; ret 0, the length in eax): CopyWordBlock. Copies the word
       block at src to dst in dwords, marks the source dwords 0xFF00FF00, then makes the record TileRecord::At(dst[1]) point at dst.
       Returns the block length in words (firstByte + (firstByte & 1) + 2), which the pool compaction (0x51EE50) reads from eax. */
    static uint32_t CopyWordBlock(uint32_t dstIndex, uint32_t srcIndex);

    /* 0x522F50 (stdcall, four stack arguments: x, y, a, b; ret 0x10; bool result; name is a guess): the cell (x, y) has its head
       record in the word at 0x83DC2C + 4 * ((y << 6) + x), and the chain runs through the next id (+0x0E). For each record of the
       chain with flag 0x10000000, each linked record with the same flag is compared: a match has bits 4 to 15 of its dword at +8
       equal to a and bits 20 to 31 (signed shift) equal to b. Note: this reads the dword at +8 as bit fields, not as the x and y
       of MapPosition (the low and high word); the original's layout is not settled yet. */
    static bool FindLinkedMatch(int32_t x, int32_t y, uint32_t a, uint32_t b);

private:
    uint32_t    flags_;     /* +0x00 */
    uint16_t    sector_;    /* +0x04 */
    uint16_t    ecoSector_; /* +0x06 */
    MapPosition pos_;       /* +0x08 */
    uint16_t    prevId_;    /* +0x0C */
    uint16_t    nextId_;    /* +0x0E */
    TileLinkList *links_;   /* +0x10 */

    static void CheckLayout()
    {
        static_assert(sizeof(TileRecord) == 0x14, "TileRecord size");
        static_assert(offsetof(TileRecord, flags_) == 0x00, "TileRecord::flags_");
        static_assert(offsetof(TileRecord, sector_) == 0x04, "TileRecord::sector_");
        static_assert(offsetof(TileRecord, ecoSector_) == 0x06, "TileRecord::ecoSector_");
        static_assert(offsetof(TileRecord, pos_) == 0x08, "TileRecord::pos_");
        static_assert(offsetof(TileRecord, prevId_) == 0x0C, "TileRecord::prevId_");
        static_assert(offsetof(TileRecord, nextId_) == 0x0E, "TileRecord::nextId_");
        static_assert(offsetof(TileRecord, links_) == 0x10, "TileRecord::links_");
    }
};

} /* namespace game::map */

CC_CDECL void S4R_TileRecord_Release(uint32_t index);
CC_CDECL uint32_t S4R_TileRecord_CopyWordBlock(uint32_t dstIndex, uint32_t srcIndex); /* 0x51EDF0 (ret 0, length in eax) */
CC_STDCALL bool S4R_TileRecord_FindLinkedMatch(int32_t x, int32_t y, uint32_t a, uint32_t b);

#endif
