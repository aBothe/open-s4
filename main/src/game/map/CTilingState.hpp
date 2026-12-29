/* game/map/CTilingState.hpp - CTilingState (name is a guess): the variables of CTiling, 0x904060 to 0x9A4148 in the exe, all
   zero at the start. The layout is the exe's: the CTiling object starts at vtable, and the head index, the end sentinel and
   two free list words lie inside the record table (CTiling's accessors). A variable of the rebuild now
   (engine/MovedGlobals.cpp). */
#ifndef S4R_GAME_MAP_CTILINGSTATE_HPP
#define S4R_GAME_MAP_CTILINGSTATE_HPP

#include "msvc6.h"

namespace game::map {

struct CTilingState {
    static CTilingState &Instance() { return s_instance; }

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
    const void *vtable;              /* the CTiling object starts here (CTiling::Current()) */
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

static_assert(offsetof(CTilingState, recordList) == 0x18, "CTilingState::recordList");
static_assert(offsetof(CTilingState, vtable) == 0x90, "CTilingState::vtable");
static_assert(offsetof(CTilingState, records) == 0x98, "CTilingState::records");
static_assert(offsetof(CTilingState, lastFreeTile) == 0xA0088, "CTilingState::lastFreeTile");
static_assert(offsetof(CTilingState, gridWidth) == 0xA00D4, "CTilingState::gridWidth");
static_assert(sizeof(CTilingState) == 0xA00E8, "CTilingState");

} // namespace game::map

#endif
