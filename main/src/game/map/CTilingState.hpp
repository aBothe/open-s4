/* game/map/CTilingState.hpp - CTilingState (name is a guess): the variables of CTiling and of the tile code around it, 0x8327A4 to
   0x9A4148 in the exe, all zero at the start. The layout is the exe's, as neighbouring tables overrun into each other: the CTiling object starts at tilingObject, and the head index, the end sentinel and
   two free list words lie inside the record table (CTiling's accessors). A variable of the rebuild now
   (engine/MovedGlobals.cpp). */
#ifndef S4R_GAME_MAP_CTILINGSTATE_HPP
#define S4R_GAME_MAP_CTILINGSTATE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::map {

struct CTilingState {
    static CTilingState &Instance() { return s_instance; }

    /* the owner bytes of the 16 x 16 blocks (0x832828), inside blockScratch */
    uint8_t *BlockOwnerBytes() { return reinterpret_cast<uint8_t *>(blockScratch) + 0x80; }
    /* the level bytes of the blocks (0x86ADBC), inside blockCounters */
    uint8_t *BlockLevels() { return reinterpret_cast<uint8_t *>(blockCounters) + 0x40; }

    /* 0x8327A4: CWalkingCells::ResetFlag */
    uint32_t walkingCellsResetFlag;
    /* 0x8327A8 (0x840 dwords): cleared by RebuildBlockTables; it is the row above the owner bytes (kBlockOwnerBits - 0x80). */
    /* 0x832828: one byte of owner bits per 16 x 16 block (2 bytes per block, 0x80 per row of blocks); MarkOwnerBits sets them,
       BlockOwners and RebuildBlockTables fill them. */
    uint32_t blockScratch[0x840];
    uint8_t  staticObjectBytes[0x10]; /* guard bytes of the C++ library's static objects; not used */
    /* 0x8348B8 (dword): the last eco sector id handed out when no eco sector manager is used (RebuildSectors). */
    uint32_t nextEcoSectorId;
    uint32_t unused8BC;
    /* 0x8348C0: the CTilingBlock object */
    /* 0x8348C8 (dword): the entry count that CTilingBlock::Publish leaves for each block (BuildBlocks reads it after Publish). Name by use. */
    uint8_t  blockObject[0x921C];
    /* 0x83DADC: 19 dwords, dy * W + dx of the byte pairs at 0x66E6EC; Setup writes them, CTilingBlock::BuildFlagged reads them. */
    int32_t  neighbourOffsets19[19];
    uint32_t initWordB;
    /* 0x83DB2C: the row above the tile chains and the chains from 0x83DC2C (RelinkTiles clears all of it) */
    /* 0x83DC2C: the head and tail record of the tile chain of each block (a word each, 4 bytes per block), used by LinkTile,
       UnlinkTile, BlockOwners and ClearOwnerBits. */
    uint32_t blockChainWords[0x1080];
    uint32_t unusedD2C;
    /* 0x841D30: the sector slot block (AllocateSlot, FreeSlot, ResetBlockTable), see SectorSlots() */
    uint8_t  sectorSlots[0x8004];
    /* 0x849D34 (dword per sector id): the number of cells of each sector. CountSectors adds one per cell with that sector. */
    int32_t  sectorCells[0x8001];
    /* 0x869D38 (dword, signed): the first-free mark of the word pool 0x873E04 (TileLinks::FirstFreeMark). CompactWordPool moves it. */
    int32_t  wordPoolFirstFree;
    /* 0x869D3C (dword): the tile count, the highest record in use (AllocRecord raises it, RebuildFreeList and ReserveTiles
       move it; Publish takes the count plus one as the base of the new records). */
    uint32_t tileCount;
    uint32_t unusedD40[2];
    /* 0x869D48 (0x400 dwords, one bit per record index): the visit marks of FloodEcoSectorCells. The callers clear them (0x521BA0 does, with
       rep stosd of 0x400 dwords). */
    uint32_t visitWords[0x400];
    /* 0x86AD48 (six dwords): the offsets of the six neighbours of a cell in the grid (set by Setup, see the header of Setup). */
    int32_t  neighbourOffsets6[6];
    /* 0x86AD60 (six dwords): a second copy of the neighbour offsets (kNeighbourOffsets6), written by Setup from the same values
       (dx + dy * W). No reader is found in this class; the name is by use. */
    int32_t  neighbourOffsetCopy[6];
    uint8_t  staticObjectBytes2[4];
    /* 0x86AD7C (0x420 dwords): the block counters that BuildBlocks clears (name by use). The byte grid kBlockLevels starts 0x40 further. */
    /* 0x86ADBC (one byte per block, 0x40 per block row): the block level bytes that BuildBlocks adds to. CAnimalManager::MapLevel
       is the same address under another name (a guess from its use there). */
    int32_t  blockCounters[0x420];
    /* 0x86BDFC (dword, signed): the top mark of the word pool 0x873E04 (TileLinks::TopMark). CompactWordPool moves it. */
    int32_t  wordPoolTop;
    /* 0x86BE00, 0x86BE04: EcoSectorRecordCache */
    int32_t  recordCacheCursor;
    uint16_t recordCache[0x4000];
    /* 0x873E04: the word pool of the tile link lists (TileRecord::WordPool) */
    uint16_t wordPool[0x3FFFE];
    /* 0x8F3E00: the head of the second pool (TileLinks) */
    uint8_t  secondPoolHead[4];
    /* 0x8F3E04 and 0x83DB28 (dwords): cleared by InitRecords; no other use is found in the rebuild. Names by use. */
    uint32_t initWordA;
    /* 0x8F3E08 (dword): the flag of FlushPendingRecord, see FlushPendingFlag() */
    uint32_t flushPendingFlag;
    /* 0x8F3E0C: EcoSectorCells */
    uint32_t ecoSectorCells[0x4001];
    /* 0x903E10: the TileWalkQueue object */
    uint8_t  walkQueue[0x250];
    /* 0x904060 (dword): the number of records in use (RebuildFreeList sets it, AllocRecord and FreeRecord move it). */
    int32_t  usedTileCount;
    /* 0x904064 (dword): the table index (pass) of the last GatherNeighbourhood call. The name is a guess from that use. */
    uint32_t probeIndex;
    /* 0x904068 (dword, signed): the count n of the record list at 0x904078; the list holds n + 1 entries. ReleaseEcoSectorIfUnused
       and the cell owner change read it. */
    int32_t  recordCount;
    /* 0x90406C (dword): the current tile record index (ReleaseEcoSectorIfUnused, AdjustCurrentRecordPos, the owner change). */
    uint32_t currentRecord;
    /* 0x904070 (dword): the flags of the pending record, stored by SetPendingRecord (the name is a guess). */
    uint32_t pendingFlags;
    /* 0x904074 (dword): the slot that AdjustCurrentRecordPos reads (the name is a guess). */
    uint32_t deltaSlot;
    /* 0x904078 (dwords): the tile record indices of the list; kRecordCount + 1 entries. */
    uint32_t recordList[6];
    /* 0x904090 (dword): the owner that ScanRecordList stores (the name is a guess). */
    uint32_t scanOwner;
    /* 0x904094 (dword): the cell (W * y + x) of the last GatherNeighbourhood call. */
    uint32_t probeCell;
    /* 0x904098 (dword): the match count of ScanRecordList: 0 when the tile is not in the record list, else 1 plus the number of
       entries after its first match that equal it. ChangeCellOwner and UnlinkRecordsFromCurrent read it. */
    uint32_t scanMatches;
    /* 0x90409C (dword): the pending record index that MergePendingRecord joins with the record list. */
    uint32_t pendingRecord;
    /* 0x9040A0 (dwords, by slot): the index into kDeltaTable for each slot. */
    uint32_t deltaIndexOfSlot[6];
    /* 0x9040B8 (dword): the packed position (y << 16) + x of the last GatherNeighbourhood call; AdjustCurrentRecordPos compares
       the record's position with it. */
    uint32_t probePos;
    /* 0x9040BC (six dwords): the values GatherNeighbourhood reads from the six neighbours (0 when out of the 0x7FF4 range). */
    uint32_t probeValues[6];
    /* 0x9040D4 (dword): the flag of the pending record, stored as flag & 0xFF by SetPendingRecord; the original's callers of
       PlaceFlaggedTile read it after the call. The name is a guess. */
    uint32_t pendingFlag;
    /* 0x9040D8: the six neighbour offsets of UpdateEdgeFlag (dwords: -1 - W, -W, -1, 1, W, W + 1); Setup writes them. */
    int32_t  edgeNeighbourOffsets[6];
    const void *tilingObject;        /* the CTiling object starts here (CTiling::Current()); its one word is the vptr */
    uint32_t unusedF4;
    uint8_t  records[0x7FFF * 0x14]; /* the TileRecord table (TileRecord::At); some scalars lie inside it */
    uint32_t unusedE4;
    /* 0x9A40E8 (dword): the last record of the free list (RebuildFreeList); InitRecords sets 0x7FFE. */
    uint32_t lastFreeTile;
    uint32_t freeListSpareB;
    uint32_t unusedF0;
    /* 0x9A40F4 (dword): the tag that InitRecords stores (its argument). Name by use. */
    uint32_t initTag;
    /* 0x9A40F8 (dword): set to 1 at the end of Init and cleared by ResetTables; Tick runs its work only while it is set. The
       name is a guess from those uses. */
    uint32_t isActive;
    /* 0x9A40FC (dword): the sum of the entry counts of the blocks (BuildBlocks adds one count per block). The name is a guess
       from that use; LandTotal subtracts it from the cell count. */
    int32_t  blockEntryTotal;
    /* 0x9A4100 (nine dwords, by owner 0..8): the tiles with bit 28 in their flags, counted per owner (low nibble) by BuildBlocks. */
    uint32_t flaggedTilesByOwner[9];
    /* 0x9A4124: two grid pointers, one per pass (pass 0 at 0x9A4124, pass 1 at 0x9A4128): a uint16 per cell with the tile
       record index of the cell. Init stores table124 and table128; Publish and FindNeighbour index them by the pass. */
    uint16_t *tileIdGrids[2];
    uint32_t unused12C;
    /* 0x9A4130 (dword): set by Setup, cleared with the four words 0x9A4134..0x9A4140 by ClearGlobalWords. */
    uint32_t geometrySet;
    /* 0x9A4134 (dword): the map width in cells. Setup stores it; Init, the cell loops and the block tables read it. */
    int32_t  gridWidth;
    /* 0x9A4138 (dword): width * width, the cell count. Setup stores it; ReturnGlobalAtLeastOne reads it. */
    int32_t  gridCellCount;
    /* 0x9A413C: the cell records, 4 bytes per cell. Setup stores the pointer; byte +1 is the kind (Init compares it with 8),
       byte +3 holds the edge flag 0x80 (UpdateEdgeFlag). */
    uint8_t  *cellRecords;
    /* 0x9A4140: one flag byte per cell; bit 0 marks a cell that is excluded (SetBorderFlags, Init, BuildFlagged). */
    uint8_t  *cellFlags;
    /* 0x9A4144: the extra pointer of Setup; Init hands it to the fog object together with the cells. */
    void     *cellExtra;

private:
    static CTilingState s_instance;
};

inline CTilingState CTilingState::s_instance{};

static_assert(offsetof(CTilingState, blockScratch) == 0x4, "CTilingState::blockScratch");
static_assert(offsetof(CTilingState, nextEcoSectorId) == 0x2114, "CTilingState::nextEcoSectorId");
static_assert(offsetof(CTilingState, blockObject) == 0x211C, "CTilingState::blockObject");
static_assert(offsetof(CTilingState, neighbourOffsets19) == 0xB338, "CTilingState::neighbourOffsets19");
static_assert(offsetof(CTilingState, blockChainWords) == 0xB388, "CTilingState::blockChainWords");
static_assert(offsetof(CTilingState, sectorSlots) == 0xF58C, "CTilingState::sectorSlots");
static_assert(offsetof(CTilingState, sectorCells) == 0x17590, "CTilingState::sectorCells");
static_assert(offsetof(CTilingState, wordPoolFirstFree) == 0x37594, "CTilingState::wordPoolFirstFree");
static_assert(offsetof(CTilingState, visitWords) == 0x375A4, "CTilingState::visitWords");
static_assert(offsetof(CTilingState, neighbourOffsets6) == 0x385A4, "CTilingState::neighbourOffsets6");
static_assert(offsetof(CTilingState, blockCounters) == 0x385D8, "CTilingState::blockCounters");
static_assert(offsetof(CTilingState, recordCache) == 0x39660, "CTilingState::recordCache");
static_assert(offsetof(CTilingState, wordPool) == 0x41660, "CTilingState::wordPool");
static_assert(offsetof(CTilingState, ecoSectorCells) == 0xC1668, "CTilingState::ecoSectorCells");
static_assert(offsetof(CTilingState, walkQueue) == 0xD166C, "CTilingState::walkQueue");
static_assert(offsetof(CTilingState, usedTileCount) == 0xD18BC, "CTilingState::usedTileCount");
static_assert(offsetof(CTilingState, recordList) == 0xD18D4, "CTilingState::recordList");
static_assert(offsetof(CTilingState, tilingObject) == 0xD194C, "CTilingState::tilingObject");
static_assert(offsetof(CTilingState, records) == 0xD1954, "CTilingState::records");
static_assert(offsetof(CTilingState, lastFreeTile) == 0x171944, "CTilingState::lastFreeTile");
static_assert(offsetof(CTilingState, gridWidth) == 0x171990, "CTilingState::gridWidth");
static_assert(sizeof(CTilingState) == 0x1719A4, "CTilingState");

} // namespace game::map

#endif
