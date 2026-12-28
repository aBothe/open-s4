/* game/map/CTiling.hpp - the game's tiling object, the pointer at 0x5F916C (named CTiling in the notes of CGameRun and the
   dark tribe; no RTTI check yet, the name is a guess). Its vtable slots used so far are named by use below (guesses). */
#ifndef S4R_GAME_CTILING_HPP
#define S4R_GAME_CTILING_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "WrapperTrace.hpp"

bool CC_STDCALL S4R_RowMaskConflict523020(int32_t x, int32_t y, uint32_t count, const uint32_t *rows, uint32_t mask); /* 0x523020 */

/* hook thunk of game::map::CTiling::SetVtableOnly (0x0051F3F0) */
void CC_CDECL S4R_CTiling_SetVtableOnly();

namespace game::map {

class CTiling {
public:
    static inline const uint32_t kVtable = EXE_ADDRESS(0x005F9210); /* stored at +0x00 of the object */
    static inline const uint32_t kInstance = EXE_ADDRESS(0x009040F0); /* the global object (the store at 0x0051F3F0 writes its vptr) */

    /* 0x0051F3F0 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
    /* 0x6606E0 (a string): the source path "...\Pathing\TilesAndLinks.cpp", the file argument of the debug reports of the tile
       pool (CTiling.cpp and TileLinks.cpp, BBSupportDbgReport) */
    static const char *SourceFile() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x006606E0)); }
    /* The game's tiling globals, by their addresses. Each name comes from its uses in this class (the readers and writers
       are named in the comment); the original's own names are not known. */

    /* 0x9A4134 (dword): the map width in cells. Setup stores it; Init, the cell loops and the block tables read it. */
    static inline const uintptr_t kGridWidth = EXE_ADDRESS(0x009A4134);
    /* 0x9A4138 (dword): width * width, the cell count. Setup stores it; ReturnGlobalAtLeastOne reads it. */
    static inline const uintptr_t kGridCellCount = EXE_ADDRESS(0x009A4138);
    /* 0x9A413C: the cell records, 4 bytes per cell. Setup stores the pointer; byte +1 is the kind (Init compares it with 8),
       byte +3 holds the edge flag 0x80 (UpdateEdgeFlag). */
    static inline const uintptr_t kCellRecords = EXE_ADDRESS(0x009A413C);
    /* 0x9A4140: one flag byte per cell; bit 0 marks a cell that is excluded (SetBorderFlags, Init, BuildFlagged). */
    static inline const uintptr_t kCellFlags = EXE_ADDRESS(0x009A4140);
    /* 0x9A4144: the extra pointer of Setup; Init hands it to the fog object together with the cells. */
    static inline const uintptr_t kCellExtra = EXE_ADDRESS(0x009A4144);
    /* 0x9A4124: two grid pointers, one per pass (pass 0 at 0x9A4124, pass 1 at 0x9A4128): a uint16 per cell with the tile
       record index of the cell. Init stores table124 and table128; Publish and FindNeighbour index them by the pass. */
    static inline const uintptr_t kTileIdGrids = EXE_ADDRESS(0x009A4124);
    /* 0x9A40F8 (dword): set to 1 at the end of Init and cleared by ResetTables; Tick runs its work only while it is set. The
       name is a guess from those uses. */
    static inline const uintptr_t kIsActive = EXE_ADDRESS(0x009A40F8);
    /* 0x9A4130 (dword): set by Setup, cleared with the four words 0x9A4134..0x9A4140 by ClearGlobalWords. */
    static inline const uintptr_t kGeometrySet = EXE_ADDRESS(0x009A4130);
    /* 0x9A40FC (dword): the sum of the entry counts of the blocks (BuildBlocks adds one count per block). The name is a guess
       from that use; LandTotal subtracts it from the cell count. */
    static inline const uintptr_t kBlockEntryTotal = EXE_ADDRESS(0x009A40FC);
    /* 0x9A4100 (nine dwords, by owner 0..8): the tiles with bit 28 in their flags, counted per owner (low nibble) by BuildBlocks. */
    static inline const uintptr_t kFlaggedTilesByOwner = EXE_ADDRESS(0x009A4100);
    /* 0x9A40E8 (dword): the last record of the free list (RebuildFreeList); InitRecords sets 0x7FFE. */
    static inline const uintptr_t kLastFreeTile = EXE_ADDRESS(0x009A40E8);

    /* 0x869D3C (dword): the tile count, the highest record in use (AllocRecord raises it, RebuildFreeList and ReserveTiles
       move it; Publish takes the count plus one as the base of the new records). */
    static inline const uintptr_t kTileCount = EXE_ADDRESS(0x00869D3C);
    /* 0x904060 (dword): the number of records in use (RebuildFreeList sets it, AllocRecord and FreeRecord move it). */
    static inline const uintptr_t kUsedTileCount = EXE_ADDRESS(0x00904060);
    /* 0x9041B4 (dword): the next record to hand out (the pending index of AllocRecord). It lies inside record 9's position
       field, as the original does. */
    static inline const uintptr_t kNextFreeTile = EXE_ADDRESS(0x009041B4);
    /* 0x9040D8: the six neighbour offsets of UpdateEdgeFlag (dwords: -1 - W, -W, -1, 1, W, W + 1); Setup writes them. */
    static inline const uintptr_t kEdgeNeighbourOffsets = EXE_ADDRESS(0x009040D8);
    /* 0x83DADC: 19 dwords, dy * W + dx of the byte pairs at 0x66E6EC; Setup writes them, CTilingBlock::BuildFlagged reads them. */
    static inline const uintptr_t kNeighbourOffsets19 = EXE_ADDRESS(0x0083DADC);
    /* 0x832828: one byte of owner bits per 16 x 16 block (2 bytes per block, 0x80 per row of blocks); MarkOwnerBits sets them,
       BlockOwners and RebuildBlockTables fill them. */
    static inline const uintptr_t kBlockOwnerBits = EXE_ADDRESS(0x00832828);
    /* 0x83DC2C: the head and tail record of the tile chain of each block (a word each, 4 bytes per block), used by LinkTile,
       UnlinkTile, BlockOwners and ClearOwnerBits. */
    static inline const uintptr_t kBlockTileChains = EXE_ADDRESS(0x0083DC2C);

    /* 0x904068 (dword, signed): the count n of the record list at 0x904078; the list holds n + 1 entries. ReleaseEcoSectorIfUnused
       and the cell owner change read it. */
    static inline const uintptr_t kRecordCount = EXE_ADDRESS(0x00904068);
    /* 0x90406C (dword): the current tile record index (ReleaseEcoSectorIfUnused, AdjustCurrentRecordPos, the owner change). */
    static inline const uintptr_t kCurrentRecord = EXE_ADDRESS(0x0090406C);
    /* 0x904078 (dwords): the tile record indices of the list; kRecordCount + 1 entries. */
    static inline const uintptr_t kRecordList = EXE_ADDRESS(0x00904078);
    /* 0x904064 (dword): the table index (pass) of the last GatherNeighbourhood call. The name is a guess from that use. */
    static inline const uintptr_t kProbeIndex = EXE_ADDRESS(0x00904064);
    /* 0x904094 (dword): the cell (W * y + x) of the last GatherNeighbourhood call. */
    static inline const uintptr_t kProbeCell = EXE_ADDRESS(0x00904094);
    /* 0x9040B8 (dword): the packed position (y << 16) + x of the last GatherNeighbourhood call; AdjustCurrentRecordPos compares
       the record's position with it. */
    static inline const uintptr_t kProbePos = EXE_ADDRESS(0x009040B8);
    /* 0x9040BC (six dwords): the values GatherNeighbourhood reads from the six neighbours (0 when out of the 0x7FF4 range). */
    static inline const uintptr_t kProbeValues = EXE_ADDRESS(0x009040BC);
    /* 0x904074 (dword): the slot that AdjustCurrentRecordPos reads (the name is a guess). */
    static inline const uintptr_t kDeltaSlot = EXE_ADDRESS(0x00904074);
    /* 0x904090 (dword): the owner that ScanRecordList stores (the name is a guess). */
    static inline const uintptr_t kScanOwner = EXE_ADDRESS(0x00904090);
    /* 0x904098 (dword): the match count of ScanRecordList: 0 when the tile is not in the record list, else 1 plus the number of
       entries after its first match that equal it. ChangeCellOwner and UnlinkRecordsFromCurrent read it. */
    static inline const uintptr_t kScanMatches = EXE_ADDRESS(0x00904098);
    /* 0x90409C (dword): the pending record index that MergePendingRecord joins with the record list. */
    static inline const uintptr_t kPendingRecord = EXE_ADDRESS(0x0090409C);
    /* 0x904070 (dword): the flags of the pending record, stored by SetPendingRecord (the name is a guess). */
    static inline const uintptr_t kPendingFlags = EXE_ADDRESS(0x00904070);
    /* 0x9040D4 (dword): the flag of the pending record, stored as flag & 0xFF by SetPendingRecord; the original's callers of
       PlaceFlaggedTile read it after the call. The name is a guess. */
    static inline const uintptr_t kPendingFlag = EXE_ADDRESS(0x009040D4);
    /* 0x869D48 (0x400 dwords, one bit per record index): the visit marks of FloodEcoSectorCells. The callers clear them (0x521BA0 does, with
       rep stosd of 0x400 dwords). */
    static inline const uintptr_t kVisitBits = EXE_ADDRESS(0x00869D48);
    /* 0x869D38 (dword, signed): the first-free mark of the word pool 0x873E04 (TileLinks::FirstFreeMark). CompactWordPool moves it. */
    static inline const uintptr_t kWordPoolFirstFree = EXE_ADDRESS(0x00869D38);
    /* 0x86BDFC (dword, signed): the top mark of the word pool 0x873E04 (TileLinks::TopMark). CompactWordPool moves it. */
    static inline const uintptr_t kWordPoolTop = EXE_ADDRESS(0x0086BDFC);
    /* 0x9040A0 (dwords, by slot): the index into kDeltaTable for each slot. */
    static inline const uintptr_t kDeltaIndexOfSlot = EXE_ADDRESS(0x009040A0);
    /* 0x5F7FC8 (dwords, by index): the position deltas that AdjustCurrentRecordPos adds to a record's position. */
    static inline const uintptr_t kDeltaTable = EXE_ADDRESS(0x005F7FC8);
    /* 0x86AD48 (six dwords): the offsets of the six neighbours of a cell in the grid (set by Setup, see the header of Setup). */
    static inline const uintptr_t kNeighbourOffsets6 = EXE_ADDRESS(0x0086AD48);
    /* 0x8F3E08 (dword): the flag of FlushPendingRecord, see FlushPendingFlag() */
    static inline const uintptr_t kFlushPendingFlag = EXE_ADDRESS(0x008F3E08);
    /* 0x841D30: the sector slot block (AllocateSlot, FreeSlot, ResetBlockTable), see SectorSlots() */
    static inline const uintptr_t kSectorSlots = EXE_ADDRESS(0x00841D30);
    /* 0x86AD60 (six dwords): a second copy of the neighbour offsets (kNeighbourOffsets6), written by Setup from the same values
       (dx + dy * W). No reader is found in this class; the name is by use. */
    static inline const uintptr_t kNeighbourOffsetCopy = EXE_ADDRESS(0x0086AD60);
    /* 0x86AD7C (0x420 dwords): the block counters that BuildBlocks clears (name by use). The byte grid kBlockLevels starts 0x40 further. */
    static inline const uintptr_t kBlockCounters = EXE_ADDRESS(0x0086AD7C);
    /* 0x86ADBC (one byte per block, 0x40 per block row): the block level bytes that BuildBlocks adds to. CAnimalManager::MapLevel
       is the same address under another name (a guess from its use there). */
    static inline const uintptr_t kBlockLevels = EXE_ADDRESS(0x0086ADBC);
    /* 0x8327A8 (0x840 dwords): cleared by RebuildBlockTables; it is the row above the owner bytes (kBlockOwnerBits - 0x80). */
    static inline const uintptr_t kBlockScratch = EXE_ADDRESS(0x008327A8);
    /* 0x5F8134 (byte pairs, stride 4 per step): the signed dx (at 0x5F8134) and dy (at 0x5F8135) of the 720 probe steps of FindNeighbour */
    static inline const uintptr_t kProbeSteps = EXE_ADDRESS(0x005F8134);
    /* 0x5F91B4 (six dwords): the six neighbour deltas of the walk queue (TileWalkQueue reads the same address as kMarkOffsets). */
    static inline const uintptr_t kWalkDeltas = EXE_ADDRESS(0x005F91B4);
    /* 0x8348C8 (dword): the entry count that CTilingBlock::Publish leaves for each block (BuildBlocks reads it after Publish). Name by use. */
    static inline const uintptr_t kLastBlockEntries = EXE_ADDRESS(0x008348C8);
    /* 0x9A40F4 (dword): the tag that InitRecords stores (its argument). Name by use. */
    static inline const uintptr_t kInitTag = EXE_ADDRESS(0x009A40F4);
    /* 0x8F3E04 and 0x83DB28 (dwords): cleared by InitRecords; no other use is found in the rebuild. Names by use. */
    static inline const uintptr_t kInitWordA = EXE_ADDRESS(0x008F3E04);
    static inline const uintptr_t kInitWordB = EXE_ADDRESS(0x0083DB28);
    /* 0x9041C4 (dword): set to 9 by InitRecords (the head record id). 0x9A40D8 (dword): set to 0x7FFF by InitRecords (the end sentinel). */
    static inline const uintptr_t kInitHeadIndex = EXE_ADDRESS(0x009041C4);
    static inline const uintptr_t kInitEndSentinel = EXE_ADDRESS(0x009A40D8);
    /* 0x9041B0 and 0x9A40EC (dwords): cleared by RebuildFreeList; no other use is found in the rebuild. Names by use. */
    static inline const uintptr_t kFreeListSpareA = EXE_ADDRESS(0x009041B0);
    static inline const uintptr_t kFreeListSpareB = EXE_ADDRESS(0x009A40EC);

    /* 0x849D34 (dword per sector id): the number of cells of each sector. CountSectors adds one per cell with that sector. */
    static inline const uintptr_t kSectorCells = EXE_ADDRESS(0x00849D34);
    /* 0x8F3E0C (the cell count of each eco sector) is EcoSectorCells in EcoSectorCells.hpp. */
    /* 0x8348B8 (dword): the last eco sector id handed out when no eco sector manager is used (RebuildSectors). */
    static inline const uintptr_t kNextEcoSectorId = EXE_ADDRESS(0x008348B8);
    /* 0x86BE00 (the search cursor) and 0x86BE04 (the record index per eco sector id) are EcoSectorRecordCache in EcoSectorRecordCache.hpp. */

    /* the object the pointer at 0x5F916C holds (read on every call; a test may replace it) */
    static CTiling *Current() { return *reinterpret_cast<CTiling *const *>(EXE_ADDRESS(0x005F916C)); }

    /* Accessors of the globals above, typed as the readers of the original use them (a use with another type stays raw). */
    static int32_t &GridWidth() { return GAME_VAR(int32_t, kGridWidth); } /* 0x9A4134 */
    static int32_t &GridCellCount() { return GAME_VAR(int32_t, kGridCellCount); } /* 0x9A4138 */
    static int32_t &BlockEntryTotal() { return GAME_VAR(int32_t, kBlockEntryTotal); } /* 0x9A40FC */
    static uint32_t &IsActive() { return GAME_VAR(uint32_t, kIsActive); } /* 0x9A40F8 */
    static uint32_t &GeometrySet() { return GAME_VAR(uint32_t, kGeometrySet); } /* 0x9A4130 */
    static uint32_t &LastFreeTile() { return GAME_VAR(uint32_t, kLastFreeTile); } /* 0x9A40E8 */
    static uint32_t &TileCount() { return GAME_VAR(uint32_t, kTileCount); } /* 0x869D3C */
    static int32_t &UsedTileCount() { return GAME_VAR(int32_t, kUsedTileCount); } /* 0x904060 */
    static uint32_t &NextFreeTile() { return GAME_VAR(uint32_t, kNextFreeTile); } /* 0x9041B4 */
    static int32_t &RecordCount() { return GAME_VAR(int32_t, kRecordCount); } /* 0x904068 */
    static uint32_t &CurrentRecord() { return GAME_VAR(uint32_t, kCurrentRecord); } /* 0x90406C */
    static uint32_t &ProbeIndex() { return GAME_VAR(uint32_t, kProbeIndex); } /* 0x904064 */
    static uint32_t &ProbeCell() { return GAME_VAR(uint32_t, kProbeCell); } /* 0x904094 */
    static uint32_t &ProbePos() { return GAME_VAR(uint32_t, kProbePos); } /* 0x9040B8 */
    static uint32_t &DeltaSlot() { return GAME_VAR(uint32_t, kDeltaSlot); } /* 0x904074 */
    static uint32_t &ScanOwner() { return GAME_VAR(uint32_t, kScanOwner); } /* 0x904090 */
    static uint32_t &ScanMatches() { return GAME_VAR(uint32_t, kScanMatches); } /* 0x904098 */
    static uint32_t &PendingRecord() { return GAME_VAR(uint32_t, kPendingRecord); } /* 0x90409C */
    static uint32_t &PendingFlag() { return GAME_VAR(uint32_t, kPendingFlag); } /* 0x9040D4 */
    static uint32_t &NextEcoSectorId() { return GAME_VAR(uint32_t, kNextEcoSectorId); } /* 0x8348B8 */
    static int32_t &WordPoolFirstFree() { return GAME_VAR(int32_t, kWordPoolFirstFree); } /* 0x869D38 */
    static int32_t &WordPoolTop() { return GAME_VAR(int32_t, kWordPoolTop); } /* 0x86BDFC */
    /* the pointers of the cell tables: the pass grids of the tile ids (0x9A4124 + 4 * pass) and the cell tables */
    static uint16_t *&TileIdGrid(uint32_t pass) { return GAME_VAR(uint16_t *, kTileIdGrids + 4u * pass); }
    static uint8_t *&CellFlagTable() { return GAME_VAR(uint8_t *, kCellFlags); } /* 0x9A4140 */
    static uint8_t *&CellRecordTable() { return GAME_VAR(uint8_t *, kCellRecords); } /* 0x9A413C */
    /* the owner byte at 0x832828 + offset (kBlockOwnerBits; the offset is 128 per block row, 2 per block) */
    static uint8_t &BlockOwnerByte(uint32_t offset) { return GAME_VAR(uint8_t, kBlockOwnerBits + offset); }
    /* the flag byte of the block at 0x832829 + offset (the second byte of each block's pair; 2 bytes per block, 0x80 per row) */
    static uint8_t &BlockFlagByte(uint32_t offset) { return GAME_VAR(uint8_t, kBlockOwnerBits + 1u + offset); }
    /* the head word of the tile chain of a block (0x83DC2C + 4 * block, low word; the tail is the high word) */
    static uint16_t &BlockTileHead(uint32_t block) { return GAME_VAR(uint16_t, kBlockTileChains + 4u * block); }
    /* the offset of neighbour k (0 to 5) of a cell in the grid (0x86AD48; set by Setup) */
    static int32_t &NeighbourOffset(uint32_t k) { return GAME_VAR(int32_t, kNeighbourOffsets6 + 4u * k); }
    /* the flag at 0x8F3E08: set by InitRecords, tested and cleared by FlushPendingRecord (the name is a guess from those uses) */
    static uint32_t &FlushPendingFlag() { return GAME_VAR(uint32_t, kFlushPendingFlag); }
    /* the sector slot block at 0x841D30 that AllocateSlot, FreeSlot and ResetBlockTable take (the name is a guess) */
    static void *SectorSlots() { return reinterpret_cast<void *>(static_cast<uintptr_t>(kSectorSlots)); }
    /* the tile record index in entry i of the record list (count RecordCount(), entries from 0x904078; n + 1 entries) */
    static uint32_t &RecordListAt(uintptr_t i) { return GAME_VAR(uint32_t, kRecordList + 4u * i); }
    /* the copy of the neighbour offsets at 0x86AD60 (kNeighbourOffsetCopy), k = 0 .. 5; Setup writes it (name by use) */
    static int32_t &NeighbourOffsetCopy(uint32_t k) { return GAME_VAR(int32_t, kNeighbourOffsetCopy + 4u * k); }
    /* the six neighbour offsets of UpdateEdgeFlag (0x9040D8 + 4k): k = 0 is -1 - W, 1 is -W, 2 is -1, 3 is 1, 4 is W, 5 is W + 1 */
    static int32_t &EdgeNeighbourOffset(uint32_t k) { return GAME_VAR(int32_t, kEdgeNeighbourOffsets + 4u * k); }
    /* the block counter i (0x86AD7C + 4i, i below 0x420), cleared by BuildBlocks (name by use) */
    static int32_t &BlockCounter(uint32_t i) { return GAME_VAR(int32_t, kBlockCounters + 4u * i); }
    /* the block level byte at 0x86ADBC + offset (offset = 0x40 per block row + one per block; name by use) */
    static uint8_t &BlockLevelByte(uint32_t offset) { return GAME_VAR(uint8_t, kBlockLevels + offset); }
    /* the scratch dword i at 0x8327A8 + 4i (i below 0x840), cleared by RebuildBlockTables */
    static uint32_t &BlockScratch(uint32_t i) { return GAME_VAR(uint32_t, kBlockScratch + 4u * i); }
    /* the signed dx and dy of probe step i (0x5F8134 + 4i and 0x5F8135 + 4i), read by FindNeighbour */
    static uint8_t &ProbeStepDx(uint32_t i) { return GAME_VAR(uint8_t, kProbeSteps + 4u * i); }
    static uint8_t &ProbeStepDy(uint32_t i) { return GAME_VAR(uint8_t, kProbeSteps + 1u + 4u * i); }
    /* the delta k (0x5F91B4 + 4k) of the six walk neighbours (read only) */
    static int32_t WalkDelta(uint32_t k) { return GAME_VAR(int32_t, kWalkDeltas + 4u * k); }
    /* the position delta i (0x5F7FC8 + 4i, see kDeltaTable) (read only) */
    static uint32_t DeltaAt(uint32_t i) { return GAME_VAR(uint32_t, kDeltaTable + 4u * i); }
    /* the entry count left by Publish for the last block (0x8348C8); BuildBlocks adds it to the block total */
    static int32_t &LastBlockEntries() { return GAME_VAR(int32_t, kLastBlockEntries); }
    /* the tag InitRecords stores (0x9A40F4) */
    static uint32_t &InitTag() { return GAME_VAR(uint32_t, kInitTag); }
    /* the words InitRecords clears (0x8F3E04, 0x83DB28; names by use) */
    static uint32_t &InitWordA() { return GAME_VAR(uint32_t, kInitWordA); }
    static uint32_t &InitWordB() { return GAME_VAR(uint32_t, kInitWordB); }
    /* the head index 9 (0x9041C4) and the end sentinel 0x7FFF (0x9A40D8) that InitRecords stores */
    static uint32_t &InitHeadIndex() { return GAME_VAR(uint32_t, kInitHeadIndex); }
    static uint32_t &InitEndSentinel() { return GAME_VAR(uint32_t, kInitEndSentinel); }
    /* the two words RebuildFreeList clears (0x9041B0, 0x9A40EC; names by use) */
    static uint32_t &FreeListSpareA() { return GAME_VAR(uint32_t, kFreeListSpareA); }
    static uint32_t &FreeListSpareB() { return GAME_VAR(uint32_t, kFreeListSpareB); }
    /* the sector cell count of sector i (0x849D34 + 4i; CountSectors, RelabelSector users; name by use) */
    static int32_t &SectorCells(uintptr_t sector) { return GAME_VAR(int32_t, kSectorCells + 4u * sector); }
    /* the flagged tile count of owner i (0x9A4100 + 4i, i below 9; BuildBlocks counts, the owner change moves it; name by use) */
    static uint32_t &FlaggedTilesByOwner(uintptr_t owner) { return GAME_VAR(uint32_t, kFlaggedTilesByOwner + 4u * owner); }
    /* the delta index of slot i (0x9040A0 + 4i; BuildRecordList and GatherNeighbourhood users; name by use) */
    static uint32_t &DeltaIndexOfSlot(uintptr_t slot) { return GAME_VAR(uint32_t, kDeltaIndexOfSlot + 4u * slot); }
    /* the probe value k (0x9040BC + 4k, k below 6; GatherNeighbourhood fills them, BuildRecordList reads them; name by use) */
    static uint32_t &ProbeValue(uintptr_t k) { return GAME_VAR(uint32_t, kProbeValues + 4u * k); }
    /* the visit word i (0x869D48 + 4i; one bit per record index; FloodFlagClass and FloodEcoSectorCells mark it; name by use) */
    static uint32_t &VisitWord(uintptr_t i) { return GAME_VAR(uint32_t, kVisitBits + 4u * i); }
    /* the flags of the pending record (0x904070; SetPendingRecord stores them; the name is a guess, see kPendingFlags) */
    static uint32_t &PendingFlags() { return GAME_VAR(uint32_t, kPendingFlags); }
    /* the extra pointer of Setup (0x9A4144; Init hands it to the fog object with the cells; name by use) */
    static void *&CellExtra() { return GAME_VAR(void *, kCellExtra); }
    /* the offset-table entry at byte offset k (0x83DADC + k, k = 0, 4, .., 0x48; Setup writes it, BuildFlagged reads it through
       kNeighbourOffsets19; the name is by use) */
    static int32_t &NeighbourOffset19(uintptr_t byteOffset) { return GAME_VAR(int32_t, kNeighbourOffsets19 + byteOffset); }
    /* five dwords at 0x5F91A0 (below kWalkDeltas): each one is an index k, and the 19-entry offset table is read at 4k
       (CTilingBlock::BuildFlagged walks them; the name is by use) */
    static inline const uintptr_t kNeighbourSlotIndices = EXE_ADDRESS(0x005F91A0);
    static uint32_t &NeighbourSlotIndex(uintptr_t byteOffset) { return GAME_VAR(uint32_t, kNeighbourSlotIndices + byteOffset); }

    /* 0x522DA0 (thiscall, one argument, ret 4; vtable slot 9): the int32 at the table 0x849D34 indexed by the argument,
       not below 0 (the table is not named yet) */
    int32_t ClampedTable849D34(int32_t index);

    /* 0x522DC0 (thiscall, one argument, ret 4; vtable slot 10): the int32 at the table 0x8F3E0C indexed by the argument when
       the argument is below 0x4000 (as unsigned), returned when it is negative, else 0; 0 for an argument of 0x4000 or more */
    int32_t NegativeOrZeroTable8F3E0C(int32_t index);

    /* 0x522DF0 (thiscall, one argument, ret 4; vtable slot 11): the packed position (dword +8) of the tile whose eco sector (word
       +6) is the argument, 0 when there is none. The argument must be 1 to 0x4000 and its entry in the table 0x8F3E0C positive.
       A word cache at 0x86BE04 (by eco sector) and the cursor at 0x86BE00 narrow the search: the cached record is tried first,
       then the records from the cursor up to the count at 0x869D3C, then the records 10 to the cursor; the cursor moves to the
       record found (and to 10 when none is found). */
    uint32_t PositionOfEcoSector(int32_t ecoSector);
    /* 0x509840 (cdecl: the eco sector, then the two out pointers x and y; ret 0): through the tiling object (the global at 0x5F916C),
       PositionOfEcoSector gives the packed position; when it is positive, x gets its low word and y its high word (signed), and
       the result is true. Otherwise x and y are 0 and the result is false. */
    static bool PositionOfEcoSectorXY(int32_t ecoSector, int32_t *x, int32_t *y);
    /* 0x509890 (cdecl: the eco sector; ret 0): the sector id (low word of the tile record's +4) of the tile at the eco sector's
       position (x + y * width, the cell word of 0x681DFC); 0 when the eco sector has no position. */
    static uint32_t SectorOfEcoSector(int32_t ecoSector);

    /* 0x522F20 (thiscall, no arguments; ret 0; virtual slot 14): returns the global at 0x009A40FC (not named yet) */
    int32_t ReturnGlobal9A40FC();

    /* 0x523170 (thiscall, one argument; ret 4; virtual slot 18): returns the constant 0 */
    int32_t ReturnZero(int32_t unused);

    /* 0x520270 (cdecl, no arguments; ret 0): sets bit 0 of the flag bytes at the grid 0x9A4140 (width W = the dword at 0x9A4134)
       on its border: row 0, row W-1, column 0 and column W-1 */
    static void SetBorderFlags();

    /* 0x51F520 (cdecl, two arguments (x, y); ret 0): the flag 0x80 (byte +3 of the 4-byte cell at 0x9A413C) of the cell
       (x, y), set when an inner cell has a neighbour (six offsets at 0x9040D8..0x9040EC) of another object type whose
       byte +1 is above 8; cleared otherwise and for a cell of type 0 */
    static void UpdateEdgeFlag(int32_t x, int32_t y);

    /* 0x51F620 (cdecl, no arguments; ret 0): for each 16x16 block (row, col) of the W x W map (N = W >> 4 blocks a side) whose
       table byte at 0x832828 + 0x80 * row + 2 * col is not zero, UpdateEdgeFlag for every cell of the block */
    static void UpdateEdgeFlagsForBlocks();

    /* 0x51F420 (cdecl, four arguments (width, cells, flags, extra); ret 0): ClearGlobalWords, then the width W, W * W, the
       three pointers (0x9A413C, 0x9A4140, 0x9A4144), two arrays of six values at 0x86AD48 and 0x86AD60 (base + stride * W of the
       table at 0x5F7F68), the six neighbour offsets at 0x9040D8..0x9040EC (-1-W, -W, -1, 1, W, W+1), 19 values at 0x83DADC
       (dy * W + dx of the byte pairs at 0x66E6EC) and 1 at 0x9A4130 */
    static void Setup(int32_t width, void *cells, void *flags, void *extra);

    /* 0x523220 (thiscall: the block in ecx, one byte argument, ret 4; returns the slot): increments the dword at +0, then
       advances the cursor at +0x28004 (mod 0x8000) past the slots whose flag byte at +4 is set, marks the slot's flag byte
       with the argument | 1, clears the dword at +0x8004 + 4 * slot and returns the slot */
    static uint32_t AllocateSlot(void *block, uint8_t flag);

    /* 0x523280 (thiscall: the block in ecx, one stack argument, ret 4): when the count at +0 and the slot are both positive
       (signed), the count drops by one, the slot's flag byte at +4 is cleared and the dword at +0x8004 + 4 * slot becomes -1.
       Returns 1 when it did so, else 0. */
    static uint32_t FreeSlot(void *block, int32_t slot);

    /* 0x5210F0 (cdecl: the tile, then the new sector id; ret 0; the frame of the original is 0x20008 bytes): the tile and the tiles
       linked to it, reached through tiles of the same sector that share a flag with the tile (mask 0x3C000000 of its flags),
       take the new sector (the word at + 4 of the record). The worklist holds the tiles to visit, the tile itself first. */
    static void RelabelSector(int32_t tile, uint32_t sector);

    /* 0x521640 (cdecl: the tile, then the new eco sector id; ret 0; the frame of the original is 0x20008 bytes): the same walk as
       RelabelSector, with the owner (low nibble of the flags) in place of the flag mask and the eco sector (the word at + 6 of the
       record) in place of the sector. */
    static void RelabelEcoSector(int32_t tile, uint32_t ecoSector);

    /* 0x520B30 (cdecl, one byte argument (useManager), ret 0): resets the block at 0x841D30 (ResetBlockTable), sets the table
       0x8F3E0C to -1 (0x4000 dwords), the counter at 0x8348B8 and the dword at 0x86BE00 to 0, and the table at 0x86BE04 to 0. For
       the records 10 .. count (count at 0x869D3C): a record with a sector of 0 and no bit 26 in its flags takes a new slot from
       AllocateSlot (flag 8 when bit 27 is set, else 2) and RelabelSector. Then each record with an eco sector of 0 and an owner
       (low nibble) takes a new eco sector id: from the AddSector wrapper of the eco sector manager when useManager is set, else
       from the counter 0x8348B8; the table entry at the id is cleared and RelabelEcoSector is run. */
    static void RebuildSectors(uint8_t useManager);

    /* 0x520AB0 (cdecl, one byte argument, ret 0): for every cell (width squared cells, the id table at 0x9A4124) with a sector, the
       counter of that sector at 0x849D34 rises by one; a cell with an eco sector too raises the counter at 0x8F3E0C of that eco
       sector, and when the argument is set the eco sector manager's routine 0x4A09E0 runs with the cell index, 0 and the eco sector. */
    static void CountSectors(uint8_t withEcoSectors);

    /* 0x51E710 (cdecl, no arguments, ret 0): rebuilds the free list of the tile records (see TileRecord.hpp). Record 9 is the head
       sentinel. Records 10 .. 32740 (20 bytes each, at 0x9040F8) whose flags are below 0xFFFFFFFD are in use and count, the last
       one used is the count at 0x869D3C; the others are linked: the dword at + 4 holds the previous free record, the dword at + 8
       the next, and the list ends at 0x7FFF. The count of used records goes to 0x904060, the last free record to 0x9A40E8, and
       0x9A40EC is 0. */
    static void RebuildFreeList();

    /* 0x51E5A0 (cdecl, one argument, plain ret): links the tile (the argument) into the chain of its cell. The cell is
       found from the packed position at record + 8 (y in bits 20 and up, x in bits 4 to 15); the cell word pair at
       0x83DC2C + 4 * cell is the head (low word) and the tail (high word). An empty cell gets the tile as head and tail
       with prev and next 0. Otherwise a zero tail becomes the head; when the tile's flags have bit 27 set it is appended
       after the tail, else it is put in front of the head. */
    static void LinkTile(int32_t tile);

    /* 0x51E650 (cdecl, one stack argument, plain ret): removes the record from the list of its cell (the inverse of
       LinkTile). The cell is the one that the packed key at record +8 selects; the links are the words at +0xC (prev)
       and +0xE (next), and 0 ends a list. */
    static void UnlinkTile(int32_t tile);

    /* 0x51E790 (cdecl, no arguments): takes the pending index at 0x9041B4 as a new record (flags 0, count + 1, the next
       free index becomes pending) and returns it. When the count or the free list is full it logs, rebuilds the free list
       and asserts; it then returns 0. */
    static uint32_t AllocRecord();

    /* 0x51C1A0 (cdecl, two stack arguments: the packed position, then the owner 1 to 8; plain ret; name is a guess): owner 0
       does nothing. Otherwise the bit (1 << (owner - 1)) is set in the byte of the block at 0x832828 (two bytes per block, 0x80
       per block row, index (y << 6) + x in blocks), and when that bit was not set yet, in the byte at 0x8327A9, 0x832829 and
       0x8328A9 of the same block; blocks to the left (x > 0) and right (x < 0x3F) also get it in their neighbour bytes. */
    static void MarkOwnerBits(MapPosition pos, uint32_t owner);

    /* 0x51E880 (cdecl, two stack arguments: the flags, then the packed position; returns the index; name is a guess): a new
       tile from AllocRecord: flags and position stored, the link list set to the word pool, the sectors 0, LinkTile, and for
       an owner (the low nibble of the flags) that is not 0 MarkOwnerBits. */
    static uint32_t CreateTile(uint32_t flags, MapPosition pos);

    /* 0x51E8D0 (cdecl, one stack argument: the source index; returns the new index; name is a guess): a new record as a copy
       of the source, its link list set to the word pool and its cell count (flags bits 13 to 21) cleared, then LinkTile. */
    static uint32_t CopyTile(uint32_t source);

    /* 0x51C080 (cdecl, two stack arguments: x, then y; plain ret; name is a guess): the OR of the block byte at 0x832828
       (2 bytes per block) with the bytes at 0x8328A8 (the row below) and 0x8327A8 (the row above), and for x > 0 and x < 0x3F
       the same three bytes of the left and right neighbour blocks. Reads only. */
    static uint8_t BlockFlags(int32_t x, int32_t y);

    /* 0x51C030 (cdecl, two stack arguments: x, then y; plain ret; name is a guess): the OR over the tiles of the block
       (cell list at 0x83DC2C) of (1 << owner) >> 1, the owner bits of the block. Reads only. */
    static uint32_t BlockOwners(int32_t x, int32_t y);

    /* 0x51C100 (cdecl, no arguments, plain ret; name is a guess): rebuilds the block tables. Clears 0x2100 bytes at 0x8327A8,
       then for the blocks x, y below (n = the map size at 0x6829A8 >> 4) writes BlockOwners to 0x832828 and BlockFlags to
       0x832829 (2 bytes per block, 0x80 per row). */
    static void RebuildBlockTables();

    /* 0x51C270 (cdecl, two stack arguments: the packed position, then the owner; plain ret; name is a guess): clears the
       owner's bit of the block (see MarkOwnerBits) unless a tile of the block has the owner's flag (0x10 << owner). */
    static void ClearOwnerBits(MapPosition pos, uint32_t owner);

    /* 0x51E920 (cdecl, one stack argument: the index; plain ret; name is a guess): frees a record (see the .cpp). */
    static void FreeRecord(uint32_t index);

    /* 0x51E6D0 (cdecl, no arguments, plain ret): clears the 0x1080 dwords at 0x83DB2C (the cell words) and, when the tile
       count at 0x869D3C is 10 or more, links every tile from 10 up to the count whose flags (record + 0) are below
       0xFFFFFFFD with LinkTile. */
    static void RelinkTiles();

    /* 0x51E570 (cdecl, one stack argument, plain ret): adds the argument to the tile count at 0x869D3C and to the word at
       0x904060; returns the count from before the call plus one. */
    static uint32_t ReserveTiles(int32_t delta);

    /* 0x520980 (cdecl, three stack arguments, plain ret): pos packs y << 16 | x. Returns pos when the grid (the pointer at
       0x9A4124 + 4 * index, width at 0x9A4134) already holds value at pos. Otherwise it tries the 720 neighbour offsets from
       the signed byte pairs at 0x5F8134 + 4i (dx) and 0x5F8135 + 4i (dy) in order and returns the first neighbour
       ((y + dy) << 16) + (x + dx) whose cell holds value, else pos. Inside the interior (y - 16 and x - 2 in range) the
       neighbours are read unchecked, as the original does; elsewhere only neighbours inside the grid are used. */
    static uint32_t FindNeighbour(uint32_t pos, int32_t value, uint32_t index);

    /* 0x5202F0 (cdecl, no arguments, plain ret): clears the block counters and the per-block byte grid at 0x86ADBC, builds
       every 16 x 16 block with Build (and BuildFlagged when the block's count is not 256), runs CTilingBlock::LabelComponents (0x51FD80) and
       CTilingBlock::Publish (0x5200B0) for each, then 0x51E510 and the pass that counts the tiles flagged with bit 28 by their low nibble. */
    static void BuildBlocks();

    /* 0x51E510 (cdecl, no arguments, plain ret): when the flag at 0x8F3E08 is set, it either makes record count + 1 the
       pending record (its field at 0x9040FC is set to 9 and 0x9041B4 receives the index) and relinks, or, when the count is
       not 9 above 0x904060, rebuilds the free list and relinks; the flag is then cleared. */
    static void FlushPendingRecord();

    /* 0x51E410 (cdecl, one stack argument, plain ret): resets the 20-byte tile record table at 0x9040F8. Record 0 is the
       fixed head, records 1 to 8 are the initial entries, record 9 is the pending slot, records 10 to 0x7FFE form the
       free list through their +4 and +8 links, and 0x7FFF is the end sentinel. The argument is stored as the +0x10 tag of
       the head, of records 1 to 9 and of 0x7FFF. 0x51EDE0 passes 0x873E04. */
    static void InitRecords(uint32_t tag);

    /* 0x51EDE0 (cdecl, no arguments, plain ret): InitRecords with the tag 0x873E04. */
    static void InitRecordsDefault();

    /* 0x51F6E0 (fastcall: the block pointer in ecx; ret 0): resets the 0x28008-byte table at the block: the dword at +0 and
       at +0x8004 are 0, the dword at +0x28004 is 1, the dwords +4..+0x8000 are 0, the dwords +0x8008..+0x28000 are -1, and
       the byte at +4 is 1 */
    static void ResetBlockTable(void *block);

    /* 0x51F4F0 (cdecl, no arguments; ret 0): when the word at 0x9A4130 is set, clears it and the four words 0x9A4134..0x9A4140 */
    static void ClearGlobalWords();

    /* 0x51EE50 (cdecl, one stack argument: the budget; plain ret; eax is not read by any caller). Compacts the word pool 0x873E04:
       the last link record below the top mark (its marker 0xFD at +1) moves down to the first-free run when that run holds its
       words, else the next used block after the first-free mark moves down to it. Both passes lower or raise the marks at
       0x869D38 and 0x86BDFC as the original stores them. The budget is a counter: the first pass runs for budget, budget - 1, ...
       (a move each time); when it stops for a block that does not fit, the second pass runs counter + 1 times with the counter it
       left. A negative budget does nothing. The original has no EH frame; the callers are the allocator 0x51F030 (budget 0x10 and
       0x7FFFFFFF in 0x51F067, the second one is read as counter, not a limit on words) and Tick (budget 0x10). */
    static void CompactWordPool(int32_t budget);

    /* 0x51ED70 (cdecl, no arguments; plain ret; void, no caller in the exe reads eax): sets the first-free mark (0x869D38) to the
       first word index of the pool 0x873E04 whose head byte is free, scanning bytes 4 apart, and the top mark (0x86BDFC) to the
       last free index before a byte at or above 0xFE, plus 2. Name is a guess from the two marks it stores. */
    static void FindWordPoolMarks();

    /* 0x5226A0 (thiscall, no arguments; ret 0; vtable slot 2): the body behind Update. When the flag at 0x9A40F8 is set it calls
       CompactWordPool (0x51EE50, cdecl, the argument 0x10), then tail-jumps to slot 5 of the fog object (CFogging::Current). */
    static void Tick();

    /* 0x522660 (thiscall, no arguments; ret 0; vtable slot 1): when the flag at 0x9A40F8 is set, clears it, calls slot 3 of the
       fog object (CFogging::Current), CShipRegistry::CleanUp, clears the table pointers at 0x9A4124 and 0x9A4128 and the
       five words at 0x9A4130..0x9A4140 (the tail jump into 0x51F4F0) */
    __attribute__((noinline)) static void ResetTables();

    /* vtable slot 1 (ResetTables; thiscall, no arguments; ret 0) */
    void CallResetTables() /* vtable slot 1: the only body of the slot */
    {
        S4R_COUNT_WRAPPER(CTiling_ResetTables);
        if (S4R_WRAPPER_VIRTUAL(CTiling_ResetTables))
            reinterpret_cast<void (CC_THISCALL *)(void *)>(VFUNC(this, 1))(this);
        else
            ResetTables();
    }

    /* 0x5225B0 (thiscall, seven stack arguments; ret 0x1C; vtable slot 0): calls slot 1 of this (ResetTables), Setup with the
       width, cells, flags and extra; stores table124 at 0x9A4124 and table128 at 0x9A4128 and sets the flag byte of each cell of
       the width x width grid that has the byte at 4*i+1 of 0x9A413C at most 8 (the flag bit 1 at 0x9A4140 + i); SetBorderFlags;
       slot 2 of the fog object with (cells, extra); CShipRegistry::Begin(table128); BuildBlocks; the original 0x520720; the
       sector helpers with sectorFlag; RebuildBlockTables; UpdateEdgeFlagsForBlocks; then sets the flag at 0x9A40F8 to 1 */
    __attribute__((noinline)) void Init(int32_t width, void *cells, void *flags, void *table124, void *table128, void *extra, uint32_t sectorFlag);

    /* vtable slot 0 (Init; thiscall, seven stack arguments; ret 0x1C) */
    void CallInit(int32_t width, void *cells, void *flags, void *table124, void *table128, void *extra, uint32_t sectorFlag)
    {
        S4R_COUNT_WRAPPER(CTiling_Init);
        if (S4R_WRAPPER_VIRTUAL(CTiling_Init))
            reinterpret_cast<void (CC_THISCALL *)(void *, int32_t, void *, void *, void *, void *, void *, uint32_t)>(VFUNC(this, 0))(this, width, cells, flags, table124, table128, extra, sectorFlag);
        else
            Init(width, cells, flags, table124, table128, extra, sectorFlag);
    }

    /* vtable slot 16 (0x523020; stdcall, five stack arguments, the object is not read; ret 0x14; returns al). The object is
       Current(): the pointer at 0x5F916C starts as 0x9040F0 and nothing writes it, and the vtable 0x5F9210 is stored only by the
       constructor 0x51F3F0. Slot 16 has one body in that vtable (vtcmp: DIRECT). */
    static bool CallRowMaskConflict(int32_t x, int32_t y, uint32_t count, const uint32_t *rows, uint32_t mask)
    {
        S4R_COUNT_WRAPPER(CTiling_RowMaskConflict);
        if (S4R_WRAPPER_VIRTUAL(CTiling_RowMaskConflict))
            return reinterpret_cast<uint8_t (CC_THISCALL *)(void *, int32_t, int32_t, uint32_t, const uint32_t *, uint32_t)>(VFUNC(Current(), 16))(Current(), x, y, count, rows, mask) != 0;
        return S4R_RowMaskConflict523020(x, y, count, rows, mask);
    }

    /* 0x522F10 (virtual slot 13; no arguments): the global at 0x9A4138 minus the global at 0x9A40FC. The statistic divides by it and
       the animal manager scales its animal cap with it, hence the name (a guess from those two uses) */
    int32_t LandTotal();

    /* 0x522F00 (virtual slot 12; no arguments): the global at 0x9A4138, or 1 when that is not positive */
    int32_t ReturnGlobalAtLeastOne();

    /* 0x523160 (virtual slot 17; one stack argument, ret 4): does nothing; the argument is unused */
    void DoNothing(int32_t unused);

    /* 0x522F30 (virtual slot 15; one stack argument, ret 4): the dword at 0x9A4100 + 4 * index when index is below 9, else 0: that player's land count
       (CStatistic::UpdateLand; a guess from that use) */
    int32_t PlayerLand(int32_t index);

    /* 0x51F600 (cdecl, no arguments, ret 0): clears the 0x80 bit of byte 3 of every cell of the 0x9A4134 x 0x9A4134 grid at
       0x9A413C */
    static void ClearEdgeFlagsOnGrid();

    /* 0x51FD20 (cdecl, no arguments, ret 0): every cell of the W x W grid of pass 0 (0x9A4124) takes the owner (low nibble of
       the flags of its tile record); then 2 * W bytes at the grid of pass 1 (0x9A4128) are zeroed (the original's count is 2 * W,
       not W * W, and that is kept: a bug of the original), and ClearEdgeFlagsOnGrid runs. */
    static void ResetOwnerGrid();

    /* 0x522260 (cdecl, no arguments, ret 0): the eco sector of the current record (high word of its +4) is 0: nothing. Otherwise,
       when no record of the list at 0x904078 (count 0x904068, signed, n + 1 entries) has that eco sector, the eco sector's entry
       at 0x8F3E0C becomes -1 and the eco sector manager removes the sector (CEcoSectorManager::RemoveSector, 0x4A0D10; the
       forward 0x4A0C70 is the same call). */
    static void ReleaseEcoSectorIfUnused();

    /* 0x5221B0 (cdecl, no arguments, ret 0): the current record's sector (low word of +4) is freed (FreeSlot on 0x841D30) when no
       record of the list has it, and its eco sector (high word) is released (0x8F3E0C entry -1 and RemoveSector) when kScanOwner is
       not 0 and no record of the list has it. */
    static void ReleaseCurrentSector();

    /* 0x522490 (cdecl, no arguments; returns eax): gives the pending record (kPendingRecord) a sector. The first non-zero record of the
       list with a sector gives its sector and 0x521ED0 runs with it (its eax is returned); otherwise AllocateSlot (0x841D30, flag 2) gives
       a new one, and that slot is returned. */
    static uint32_t AssignPendingSector();

    /* 0x521ED0 (cdecl, one stack argument: the sector; plain ret; eax = the record count): walks the record list at 0x904078 (count
       0x904068, signed, n + 1 entries; zero entries are skipped). A record whose sector (low word of +4) differs from the argument
       gets it: RelabelSector(record, sector), then FreeSlot (0x523280) on the block 0x841D30 with the record's old sector. The count
       is re-read at every step. Returns the count (eax), which AssignPendingSector returns as well. */
    static int32_t RelabelListSectors(uint32_t sector);

    /* 0x521B60 (cdecl, no arguments, ret 0): when the position of the current record is the probe position (0x9040B8), the record's
       position takes the delta at 0x5F7FC8 + 4 * index, where index is 0x9040A0 + 4 * slot and slot is the dword at 0x904074. */
    static void AdjustCurrentRecordPos();

    /* 0x521910 (cdecl, three stack arguments: pass, x, y; ret 0): stores the position (y << 16) + x at 0x9040B8, the pass at 0x904064
       and the cell W * y + x at 0x904094. The grid of the pass is the pointer at 0x9A4124 + 4 * pass. Six values (the grid words at
       the six offsets of 0x86AD48 from the cell; kept when (word - 10) is at most 0x7FF4 as unsigned, else 0) go to 0x9040BC.., then
       BuildRecordList (0x521890) runs. */
    static void GatherNeighbourhood(uint32_t pass, int32_t x, int32_t y);
    /* 0x521890 (cdecl, no arguments, plain ret; name a guess): builds the record list from the six probe values at 0x9040BC. The list
       (count at 0x904068, entries at 0x904078) takes the first value and each later value that differs from the one before it, with
       its slot (0x9040A0). When the count is positive and the first value equals the last, the last entry is dropped and the first
       slot takes the delta slot of that entry. The eax left at the ret is not a result; GatherNeighbourhood passes it on and no caller
       reads it. */
    static void BuildRecordList();

    /* 0x51F5C0 (cdecl, two arguments (x, y), ret 0): UpdateEdgeFlag at (x, y), then at (x + dx, y + dy) for the six pairs
       of dwords at 0x5F7F68 (stride 8) */
    static void UpdateEdgeFlagsAround(int32_t x, int32_t y);

    /* 0x520720 (cdecl, no arguments, ret 0): builds, for every tile from 10 up to the tile count, the set of the tiles that
       touch it in the two tile id grids, and writes each set as a neighbour list whose address goes to the record (+0x10).
       The name is a guess. See the .cpp. */
    static void BuildTileNeighbourLists();

    /* 0x5232F0 (cdecl (x, y), ret 0): when the cell (x, y) touches between one and five excluded cells, one of them with a
       kind above 8, the outline around the cells of its kind is walked; when it winds inwards, the cells inside the outline
       take the kind of (x, y) as their tile word. The name is a guess. See the .cpp. */
    static void FillEnclosedArea(int32_t x, int32_t y);

    /* 0x520620 (thiscall, one unused stack argument, ret 4; vtable slot 20): reads only. Its loops write nothing but stack slots
       (a value kept in the frame at esp+0x24 is never read), so the function has no effect; eax at every exit is the width minus 2
       (the loop bound it leaves in eax), which the function returns. */
    int32_t ProbeEdgeCells(int32_t unused);

    /* 0x5226C0 (thiscall, two stack arguments (x, y), ret 8; vtable slot 3): when (x, y) is inside the grid border and the cell's
       flag bit 0 is clear, sets it, calls 0x5227C0 (stdcall; pass 0) for the cell and (pass 1) for each of the 19 neighbours of
       the table at 0x66E6EC, then UpdateEdgeFlagsAround (0x51F5C0) */
    void ExcludeCellRing(int32_t x, int32_t y);

    /* 0x522750 (thiscall, two stack arguments (x, y), ret 8; vtable slot 4): when (x, y) is inside and the cell's word at the
       ship word table 0xA094C8 has (word & 0xC300) == 0xC000, sets bit 9 of the word and calls 0x5227C0 (pass 0) */
    void SetCellBit9(int32_t x, int32_t y);

    /* 0x5228D0 (thiscall, two stack arguments (x, y), ret 8; vtable slot 5): when (x, y) is inside, the cell's kind (byte +1 of its
       record) is above 8 and its flag bit 0 is set, clears the bit and calls 0x522A40 (stdcall; pass 0) for the cell; then for each
       of the 19 neighbours (x + dx, y + dy) (table 0x66E6EC) it calls 0x522A40 (pass 1) unless one of the 19 cells around that
       neighbour, (x + dx + dx', y + dy + dy') with the same table, has bit 0 of the flag grid set; then UpdateEdgeFlagsAround */
    void ClearExcludedCellRing(int32_t x, int32_t y);

    /* 0x5229C0 (thiscall, two stack arguments (x, y), ret 8; vtable slot 6): when (x, y) is inside and the cell's word at 0xA094C8
       is at least 0xC000 with bit 9 set, clears bit 9, and when the stored word & 0xCB00 is 0xC000 calls 0x522A40 (pass 0) */
    void ClearCellBit9(int32_t x, int32_t y);

    /* 0x523180 (thiscall, one unused stack argument, ret 4; vtable slot 19): calls 0x51FD20 (cdecl, no arguments), reads the
       globals 0x9A4124 .. 0x9A4144 (before ResetTables clears some), calls slot 1 (ResetTables), then slot 0 (Init) with the
       saved values and the sector flag 1 */
    void ReinitFromGlobals(int32_t unused);

    /* 0x522B40 (thiscall, three stack arguments (x, y, owner); ret 0xC; vtable slot 7). When the owner (low nibble) of the cell's
       tile record already equals the argument, nothing happens. Otherwise the counters at 0x9A4100 move from the old owner to the
       new one. An excluded cell (bit 0 of 0x9A4140) with kind above 8 gets the owner as its tile word, then UpdateEdgeFlagsAround
       and the fog's slot 7 (CFogging::Stamp) run; an excluded cell with kind 8 or less stops there. Any other cell leaves its tile
       (see the .cpp for the calls and the record and eco sector updates) and then runs UpdateEdgeFlagsAround, 0x5232F0 and the fog's
       slot 7. The caller's ecx is not read: the original overwrites it before its first use. */
    void ChangeCellOwner(int32_t x, int32_t y, uint32_t owner);

    /* 0x5219B0 (cdecl, two stack arguments: the tile, the owner; plain ret; eax result; name a guess): stores the owner and the tile
       as the current record, scans the record list (count at 0x904068, entries from 0x904078) for the tile and sets the match
       count at 0x904098. Returns eax as the original leaves it (see the .cpp). */
    static uint32_t ScanRecordList(uint32_t tile, uint32_t owner);

    /* 0x522010 (cdecl, no arguments, plain ret; name a guess): merges the pending record (0x90409C) with the entries of the record
       list: an entry of the same masked flags is replaced by the pending record, another entry is linked both ways with it. */
    static void MergePendingRecord();

    /* 0x522500 (cdecl, no arguments, plain ret; name a guess): when the match count is 1, for each listed record in the range 10 ..
       0x7FFE other than the current one, for which 0x520EC0 returns 0, unlinks the current record and that record from each other
       (TileLinks::RemoveFromRecord both ways); when the count is above 1, calls 0x521A60 and 0x521980. See the .cpp. */
    static void UnlinkRecordsFromCurrent();

    /* 0x521D60 (cdecl, no arguments, plain ret; name a guess): the record list (count 0x904068, entries at 0x904078) is cut into runs
       of records (entries of the same sector that follow each other, see the .cpp); the first record of each run is kept, and the
       kept records of the sector of the first kept one are flooded (FloodFlagClass, 0x521030) and marked in kVisitBits; every other kept record of that
       sector that is not marked gets a new sector (AllocateSlot on 0x841D30, flag 2) through RelabelSector. Returns nothing: the
       caller 0x5227C0 (CellLeavesTile) reads no eax. */
    static void SplitRecordRuns();

    /* 0x5217D0 (cdecl, two stack arguments: a, then b; plain ret; name a guess): merges the record b into a. When the sectors
       differ, MergeSectors(a, b); when the eco sectors differ, MergeEcoSectors(a, b). Then FloodTileWords (0x521570) runs
       with (b, a), the flood that puts a into the grid words of b. The cell count (bits 13..21) of a becomes the sum of both
       counts, clamped to 0x100; b's count is cleared. Then MergeTileLinks (0x51F2B0) runs with (a, b) and
       TileRecord::Release(b). */
    static void MergeTileRecords(uint32_t a, uint32_t b);
    /* 0x521E90 (cdecl, two stack arguments: a, then b; plain ret; name a guess): RelabelSector(b, the sector of a); then the
       block at 0x841D30 releases the old sector of b (FreeSlot, 0x523280). */
    static void MergeSectors(uint32_t a, uint32_t b);
    /* 0x521F30 (cdecl, two stack arguments: a, then b; returns the surviving eco sector in eax; plain ret; name a guess): the
       eco sector with the smaller cell count (a's own when the counts are equal) loses. The tile of the loser (a or b) goes to
       the survivor (MoveEcoSectorTiles, 0x521700), SetFlag0 runs, CEcoSectorManager::AbsorbSector (0x4A0F30) runs with
       (survivor, loser), the loser's count becomes -1 and CEcoSectorManager::RemoveSector(loser) runs. */
    static uint32_t MergeEcoSectors(uint32_t a, uint32_t b);
    /* 0x520EC0 (cdecl, two stack arguments: pos, then tile; returns bool in al; plain ret; name a guess): a walk from the
       packed position pos over the grid of the pass (bit 27 of the flags of the tile). It starts with Push(x, y) of the walk
       queue and the grid word of that cell as the seed. The walk takes the queued local indexes; a cell whose six neighbours
       hold the tile index returns true at once. Neighbours that hold the seed are queued (their marks are not set yet) and
       their queue entries are dropped again when all six neighbours hold the seed. Returns false when the queue runs out.
       The original's frame (0x914 bytes) is not reproduced: the walk list is a local array. */
    static bool RegionTouchesTile(uint32_t pos, uint32_t tile);
    /* 0x521A60 (cdecl, no arguments; plain ret; name a guess): RebuildTileLinks (0x520CC0) runs with the current record, then
       for the six deltas of 0x5F91B4 the probe's local index (from the probe position and the walk queue key) gives a mark
       flag per neighbour. For each neighbour k whose mark is clear and whose probe value (0x9040BC + 4k) is the current record,
       SplitCellTile (0x520E60) runs with the pass and the probe position plus the delta of 0x5F7FC8 + 4k,
       then the marks are read again and or-ed into the flags. */
    static void MarkProbeNeighbours();
    /* 0x521980 (cdecl, no arguments; plain ret; name a guess): GatherNeighbourhood(pass, x, y) with the pass at 0x904064 and the
       probe position at 0x9040B8 (x the low word, y the high word, signed). */
    static void GatherProbe();
    /* 0x521570 (cdecl, two stack arguments: tile, then newTile; plain ret): a flood over the grid of the tile's pass, from the cell
       of the tile's packed position. A cell whose word is tile takes the low word of newTile; each of its six neighbours (0x86AD48)
       whose word is tile joins the walk. The walk queue is a ring of 256 cell indexes, as in the original's 0x408-byte frame. */
    static void FloodTileWords(uint32_t tile, uint32_t newTile);
    /* 0x51F2B0 (cdecl, two stack arguments: a, then b; plain ret): for each word of the link list of b (count byte at +0, words from
       +4): when the list of a does not hold the word and the word is not a, TileLinks::AddWord(a, word) (0x51F100) runs, then
       ReplaceOrAddLinkWord (0x51F190; index word, value b, replacement a). */
    static void MergeTileLinks(uint32_t a, uint32_t b);
    /* 0x521700 (cdecl, two stack arguments: tile, then survivor; plain ret): a walk from tile over the link lists. A record whose eco
       sector is the eco sector of tile gets the low word of survivor as its eco sector, 0x521420 (cdecl; ReassignEcoCells; record, eco
       sector of tile, survivor) runs, and the entries of its link list whose owner is the owner of tile join the walk. The original's
       frame is 0x20008 bytes: a queue of 0x8000 record indexes, not masked. */
    static void MoveEcoSectorTiles(uint32_t tile, uint32_t survivor);
    /* 0x521420 (cdecl, three stack arguments: record, eco, survivor; plain ret; no callers read eax): a walk from the packed position of
       record over the cells whose grid word is record. Each visited cell is marked, the eco sector's cell count moves (0x8F3E0C: eco
       down, survivor up) and CEcoSectorManager::ReassignSector (0x4A09E0) runs with (cell, eco, survivor). The walk queue is a ring of
       256 local indexes, as the original's 0x40C-byte frame. */
    static void ReassignEcoCells(uint32_t record, uint32_t eco, uint32_t survivor);
    /* 0x520CC0 (cdecl, one stack argument: the tile; plain ret): a 0x100-byte set is reset and filled by TileWalkQueue::FloodFill from
       the tile's pass and packed position. The old link list is released (TileLinks::ReleaseEntries, read after the flood), a new one
       is created from the set (TileLinks::Create), stored at +0x10 and added (TileLinks::AddEntries). */
    static void RebuildTileLinks(uint32_t tile);
    /* 0x520C60 (cdecl, one stack argument: the tile; plain ret; the original's frame is 0x100 bytes): RebuildTileLinks without the
       release of the old list. The set is reset and filled by TileWalkQueue::FloodFill, a new list is created from it (TileLinks::Create),
       stored at +0x10 and its entries are added (TileLinks::AddEntries). The old +0x10 is not read; this is the variant for a new record.
       Callers ignore eax. */
    static void CreateTileLinks(uint32_t tile);
    /* 0x520E60 (cdecl, two stack arguments: pass, then pos; eax = the new index; plain ret): the cell of pos in the grid of pass takes
       a copy of its tile (CopyTile). ReplaceCellTile (0x520D20) runs, the new record's position becomes pos, then CreateTileLinks
       (0x520C60) runs. The callers ignore the result. */
    static uint32_t SplitCellTile(uint32_t pass, uint32_t pos);
    /* 0x520D20 (cdecl, three stack arguments: pass, cell, newTile; plain ret; the original's frame is 0x40C bytes): the cell's word in the
       grid of pass takes the low word of newTile. A flood runs from that cell over the six neighbours (0x86AD48): each neighbour whose word
       was the cell's old word takes the new word and joins the walk. The old record's cell count (flags bits 13..21) drops by the number of
       cells moved and the new record's rises by it, both clamped to 0..0x100 (the old record is stored first). eax at the ret is the new
       record's clamped count shifted by 13; no caller reads it. */
    static void ReplaceCellTile(uint32_t pass, uint32_t cell, uint32_t newTile);
    /* 0x462940 (cdecl, two stack arguments: x, then y; eax = the sector; plain ret): the sector (low word of +4) of the tile of the cell
       (x, y), the cell at W * y + x of the tile word grid 0x681DFC, W the map width at 0x6829A8. */
    static uint32_t SectorOfCell(int32_t x, int32_t y);

    /* 0x51F190 (cdecl, three stack arguments: index, value, replacement; plain ret; name a guess): ReplaceEntry (0x51ED30) looks for
       value in the link list of the record at index and sets the replacement word there; when value is not in the list, AddWord
       (0x51F100) appends replacement to it. The callers ignore eax. */
    static void ReplaceOrAddLinkWord(uint32_t index, uint32_t value, uint32_t replacement);
    /* 0x5222C0 (cdecl, one stack argument: the flags; plain ret; name a guess): finds a record of the list at 0x904078 whose flags,
       without the cell count bits (mask 0xFFC01FFF), equal the argument. When one has a nonzero index, the probe's grid cell takes
       that index and 0x521A30 (flags, index, 0) runs; otherwise CreateTile makes a tile at the probe position, the cell takes it,
       CreateTileLinks runs and 0x521A30 (flags, new index, 1) runs. The callers do not read eax. */
    static void PlaceFlaggedTile(uint32_t flags);
    /* 0x5223B0 (cdecl, one stack argument: the owner; plain ret; name a guess): owner 0 does nothing. Otherwise the eco sector of the
       first record of the list with that owner (or a new eco sector from the eco manager, when there is none) is given to the pending
       record 0x90409C, its cell count is updated, and the eco manager's routine 0x4A09E0 runs for the probe cell. The callers do not
       read eax. */
    static void PendingEcoSectorForOwner(uint32_t owner);
    /* 0x521A30 (cdecl, three stack arguments: flags, index, flag; plain ret; eax = flags at the ret; name a guess): stores the flags at
       0x904070, the index at 0x90409C (the pending record) and flag & 0xFF at 0x9040D4 (a dword each). PlaceFlaggedTile is its caller in
       the rebuild; the original's callers overwrite eax before they return. */
    static uint32_t SetPendingRecord(uint32_t flags, uint32_t index, uint32_t flag);
    /* 0x521FB0 (cdecl, two stack arguments: owner, ecoSector; plain ret; eax result; name a guess): for each entry k = 0 .. count of the
       record list (count at 0x904068, signed; the bound is read again after each entry) whose owner is the argument and whose eco sector
       differs from eax, eax = MergeEcoSectors(pending, entry) runs. eax starts as ecoSector and is the survivor of the last merge
       afterwards (the original compares with that, see the .cpp). The pending index is read once on entry. A negative count is the result. */
    static uint32_t MergeOwnerEcoSectors(uint32_t owner, uint32_t ecoSector);
    /* 0x521330 (cdecl, one stack argument: the seed tile; eax = the sum of the cell counts of the walk; plain ret; name a guess): a queue
       walk from the seed over the link lists (count byte at +0 of the list at record +0x10, words from +4). The seed's eco sector is kept;
       a tile is skipped when its bit in kVisitBits is set, else the bit is set and each linked tile with the seed's eco sector is queued
       (no visit test when queued) and adds its cell count. The queue holds 0x8000 entries and has no bound check, as the original. */
    static uint32_t FloodEcoSectorCells(uint32_t seed);
    /* 0x521030 (cdecl, one stack argument: the seed record; ret 0): the flood over the link lists of the records whose flags share
       a bit of the seed's class (flags & 0x3C000000); marks kVisitBits. The caller (SplitRecordRuns) tests the sectors itself. */
    static void FloodFlagClass(uint32_t seed);
    /* 0x521270 (cdecl, one stack argument: the seed tile; plain ret; no caller in S4_Main.exe): the walk of FloodEcoSectorCells with
       the sector of the seed as the test (the low word of +4): the tiles linked to the seed with the seed's sector are marked in kVisitBits. */
    static void FloodSectorTiles(uint32_t seed);
    /* 0x5211B0 (cdecl, one stack argument: the seed tile; plain ret; void, no caller in the exe): the walk of FloodEcoSectorCells
       without the cell count: the seed's eco sector is the test; the tiles linked to the walk with that eco sector are queued and
       marked in kVisitBits. The queue holds 0x8000 entries and has no bound check, as the original. */
    static void FloodEcoSectorTiles(uint32_t seed);
    /* 0x5227C0 (stdcall, three arguments (pass, x, y), ret 0xC): the cell leaves its tile (see the .cpp) */
    static void CellLeavesTile(uint32_t pass, int32_t x, int32_t y);
    /* 0x522A40 (stdcall, three arguments (pass, x, y), ret 0xC): the cell takes a flagged tile (see the .cpp) */
    static void CellTakesFlaggedTile(uint32_t pass, int32_t x, int32_t y);
    /* 0x521BA0 (cdecl, one stack argument: the owner; ret 0): splits the eco sectors of the owner's record run (see the .cpp) */
    static void SplitOwnerEcoSectors(uint32_t owner);
};

} /* namespace game::map */

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CTiling_ClampedTable849D34(game::map::CTiling *self, int32_t index);
int32_t CC_THISCALL S4R_CTiling_NegativeOrZeroTable8F3E0C(game::map::CTiling *self, int32_t index);
int32_t CC_THISCALL S4R_CTiling_ReturnGlobal9A40FC(game::map::CTiling *self);
int32_t CC_THISCALL S4R_CTiling_ReturnZero(game::map::CTiling *self, int32_t unused);
int32_t CC_THISCALL S4R_CTiling_ReturnGlobalDifference(game::map::CTiling *self);
int32_t CC_THISCALL S4R_CTiling_ReturnGlobalAtLeastOne(game::map::CTiling *self);
void CC_THISCALL S4R_CTiling_DoNothing(game::map::CTiling *self, int32_t unused);
int32_t CC_THISCALL S4R_CTiling_ReadGlobalTable9A4100(game::map::CTiling *self, int32_t index);
void CC_CDECL S4R_CTiling_ClearEdgeFlagsOnGrid();
void CC_CDECL S4R_CTiling_UpdateEdgeFlagsAround(int32_t x, int32_t y);
void CC_THISCALL S4R_CTiling_ResetTables(game::map::CTiling *self);
void CC_THISCALL S4R_CTiling_Init(game::map::CTiling *self, int32_t width, void *cells, void *flags, void *table124, void *table128,
                                  void *extra, uint32_t sectorFlag);
void CC_THISCALL S4R_CTiling_Tick(game::map::CTiling *self);
void CC_CDECL S4R_CTiling_ClearGlobalWords();
void CC_CDECL S4R_CTiling_SetBorderFlags();
void CC_CDECL S4R_CTiling_RelabelSector(int32_t tile, uint32_t sector);
void CC_CDECL S4R_CTiling_RelabelEcoSector(int32_t tile, uint32_t ecoSector);
void CC_CDECL S4R_CTiling_RebuildSectors(uint32_t useManager);
void CC_CDECL S4R_CTiling_CountSectors(uint32_t withEcoSectors);
void CC_CDECL S4R_CTiling_RebuildFreeList();
void CC_CDECL S4R_CTiling_LinkTile(uint32_t tile);
void CC_CDECL S4R_CTiling_UnlinkTile(uint32_t tile);
uint32_t CC_CDECL S4R_CTiling_AllocRecord();
void CC_CDECL S4R_CTiling_MarkOwnerBits(int32_t pos, uint32_t owner);
uint32_t CC_CDECL S4R_CTiling_CreateTile(uint32_t flags, int32_t pos);
uint32_t CC_CDECL S4R_CTiling_CopyTile(uint32_t source);
uint32_t CC_CDECL S4R_CTiling_BlockFlags(int32_t x, int32_t y);
uint32_t CC_CDECL S4R_CTiling_BlockOwners(int32_t x, int32_t y);
void CC_CDECL S4R_CTiling_RebuildBlockTables();
void CC_CDECL S4R_CTiling_ClearOwnerBits(int32_t pos, uint32_t owner);
void CC_CDECL S4R_CTiling_FreeRecord(uint32_t index);
void CC_CDECL S4R_CTiling_RelinkTiles();
uint32_t CC_CDECL S4R_CTiling_ReserveTiles(int32_t delta);
void CC_CDECL S4R_CTiling_ResetOwnerGrid();                     /* 0x51FD20 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_ReleaseEcoSectorIfUnused();           /* 0x522260 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_ReleaseCurrentSector();               /* 0x5221B0 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CTiling_AssignPendingSector();            /* 0x522490 (cdecl; returns eax) */
int32_t CC_CDECL S4R_CTiling_RelabelListSectors(uint32_t sector); /* 0x521ED0 (cdecl, ret 0; eax = the record count) */
void CC_CDECL S4R_CTiling_AdjustCurrentRecordPos();             /* 0x521B60 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_GatherNeighbourhood(uint32_t pass, int32_t x, int32_t y); /* 0x521910 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CTiling_FindNeighbour(uint32_t pos, int32_t value, uint32_t index);
void CC_CDECL S4R_CTiling_BuildBlocks();
void CC_CDECL S4R_CTiling_FlushPendingRecord();
void CC_CDECL S4R_CTiling_InitRecords(uint32_t tag);
void CC_CDECL S4R_CTiling_InitRecordsDefault();
void CC_CDECL S4R_CTiling_UpdateEdgeFlag(int32_t x, int32_t y);
void CC_CDECL S4R_CTiling_UpdateEdgeFlagsForBlocks();
uint32_t CC_THISCALL S4R_CTiling_PositionOfEcoSector(game::map::CTiling *self, int32_t ecoSector);
bool CC_CDECL S4R_CTiling_PositionOfEcoSectorXY(int32_t ecoSector, int32_t *x, int32_t *y); /* 0x509840 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CTiling_SectorOfEcoSector(int32_t ecoSector);                       /* 0x509890 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_Setup(int32_t width, void *cells, void *flags, void *extra);
void CC_FASTCALL S4R_CTiling_ResetBlockTable(void *block);
uint32_t CC_THISCALL S4R_CTiling_AllocateSlot(void *block, uint8_t flag);
uint32_t CC_THISCALL S4R_CTiling_FreeSlot(void *block, int32_t slot);
int32_t CC_THISCALL S4R_CTiling_ProbeEdgeCells(game::map::CTiling *self, int32_t unused);
void CC_THISCALL S4R_CTiling_ExcludeCellRing(game::map::CTiling *self, int32_t x, int32_t y);
void CC_THISCALL S4R_CTiling_SetCellBit9(game::map::CTiling *self, int32_t x, int32_t y);
void CC_THISCALL S4R_CTiling_ClearExcludedCellRing(game::map::CTiling *self, int32_t x, int32_t y);
void CC_THISCALL S4R_CTiling_ClearCellBit9(game::map::CTiling *self, int32_t x, int32_t y);
void CC_THISCALL S4R_CTiling_ReinitFromGlobals(game::map::CTiling *self, int32_t unused);
void CC_THISCALL S4R_CTiling_ChangeCellOwner(game::map::CTiling *self, int32_t x, int32_t y, uint32_t owner); /* 0x522B40 (ret 0xC) */
uint32_t CC_CDECL S4R_CTiling_ScanRecordList(uint32_t tile, uint32_t owner);                /* 0x5219B0 (cdecl, ret 0; eax result) */
void CC_CDECL S4R_CTiling_MergePendingRecord();                                             /* 0x522010 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_UnlinkRecordsFromCurrent();                                       /* 0x522500 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_SplitRecordRuns();                                                /* 0x521D60 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_MergeTileRecords(uint32_t a, uint32_t b);                         /* 0x5217D0 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_MergeSectors(uint32_t a, uint32_t b);                             /* 0x521E90 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CTiling_MergeEcoSectors(uint32_t a, uint32_t b);                      /* 0x521F30 (cdecl, ret 0; eax result) */
bool CC_CDECL S4R_CTiling_RegionTouchesTile(uint32_t pos, uint32_t tile);                   /* 0x520EC0 (cdecl, ret 0; bool in al) */
void CC_CDECL S4R_CTiling_MarkProbeNeighbours();                                            /* 0x521A60 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_GatherProbe();                                                    /* 0x521980 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_FloodTileWords(uint32_t tile, uint32_t newTile);                  /* 0x521570 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_MergeTileLinks(uint32_t a, uint32_t b);                           /* 0x51F2B0 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_MoveEcoSectorTiles(uint32_t tile, uint32_t survivor);             /* 0x521700 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_ReassignEcoCells(uint32_t record, uint32_t eco, uint32_t survivor); /* 0x521420 (cdecl, plain ret) */
void CC_CDECL S4R_CTiling_RebuildTileLinks(uint32_t tile);                                  /* 0x520CC0 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CTiling_SplitCellTile(uint32_t pass, uint32_t pos);                   /* 0x520E60 (cdecl, ret 0; eax result) */
uint32_t CC_CDECL S4R_CTiling_SectorOfCell(int32_t x, int32_t y);                           /* 0x462940 (cdecl, ret 0; eax result) */
void CC_CDECL S4R_CTiling_BuildRecordList();                                                /* 0x521890 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_CreateTileLinks(uint32_t tile);                                   /* 0x520C60 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_ReplaceCellTile(uint32_t pass, uint32_t cell, uint32_t newTile); /* 0x520D20 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_ReplaceOrAddLinkWord(uint32_t index, uint32_t value, uint32_t replacement); /* 0x51F190 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_PlaceFlaggedTile(uint32_t flags);                                          /* 0x5222C0 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_PendingEcoSectorForOwner(uint32_t owner);                                  /* 0x5223B0 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CTiling_SetPendingRecord(uint32_t flags, uint32_t index, uint32_t flag);       /* 0x521A30 (cdecl, ret 0; eax = flags) */
uint32_t CC_CDECL S4R_CTiling_MergeOwnerEcoSectors(uint32_t owner, uint32_t ecoSector);              /* 0x521FB0 (cdecl, ret 0; eax result) */
uint32_t CC_CDECL S4R_CTiling_FloodEcoSectorCells(uint32_t seed);                                    /* 0x521330 (cdecl, ret 0; eax result) */
void CC_CDECL S4R_CTiling_FloodFlagClass(uint32_t seed);                                            /* 0x521030 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_FloodSectorTiles(uint32_t seed);                                           /* 0x521270 (cdecl, ret 0) */
void CC_STDCALL S4R_CTiling_CellLeavesTile(uint32_t pass, int32_t x, int32_t y);                    /* 0x5227C0 (stdcall, ret 0xC) */
void CC_STDCALL S4R_CTiling_CellTakesFlaggedTile(uint32_t pass, int32_t x, int32_t y);              /* 0x522A40 (stdcall, ret 0xC) */
void CC_CDECL S4R_CTiling_BuildTileNeighbourLists();                                              /* 0x520720 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_FillEnclosedArea(int32_t x, int32_t y);                                  /* 0x5232F0 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_SplitOwnerEcoSectors(uint32_t owner);                                     /* 0x521BA0 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_CompactWordPool(int32_t budget);                                          /* 0x51EE50 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_FindWordPoolMarks();                                                     /* 0x51ED70 (cdecl, ret 0) */
void CC_CDECL S4R_CTiling_FloodEcoSectorTiles(uint32_t seed);                                       /* 0x5211B0 (cdecl, ret 0) */

#endif
