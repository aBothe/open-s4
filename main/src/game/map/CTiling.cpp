/**
 * @file CTiling.cpp
 * @brief CTiling (game/map/CTiling.hpp): the table readers and writers of its vtable (slots 9 and 10), the owner bits and the block tables
 * @details
 *   `MarkOwnerBits` (0x51C1A0, cdecl, two arguments: the position, the owner); `CreateTile` (0x51E880, cdecl, two arguments: flags and
 *   position; returns the index); `CopyTile` (0x51E8D0, cdecl, one argument; returns the new index). Random map hits: CreateTile 51,
 *   CopyTile 22, UnlinkTile 39.
 *   `BlockFlags` (0x51C080, cdecl, two arguments: x, y; reads only; returns the OR of the block's bytes and its neighbours; 1024 hits from
 *   original callers). `ClearOwnerBits` (0x51C270, cdecl: the position and the owner; the neighbour calls of the original are read-only and
 *   their results unused, so they are not made). `FreeRecord` (0x51E920, cdecl, one argument; TileRecord::Release calls it directly).
 *   `BlockOwners` (0x51C030, cdecl, two arguments: x, y; reads only; the owner bits of a block from its tile list).
 *   `RebuildBlockTables` (0x51C100, cdecl, no arguments): clears 0x2100 bytes at 0x8327A8, then writes the owner bytes at 0x832828 and the
 *   flag bytes at 0x832829 for the n by n blocks, n = map size at 0x6829A8 >> 4.
 *   Checked: checkrets 0 mismatches; random map 3198 of 3198 installed, 27 E06D7363 lines; romans1 seed trace with the hook on and skipped:
 *   130 of 131 lines compared, identical.
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/map/CTiling.hpp"

/* 0x0051F3F0 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void game::map::CTiling::SetVtableOnly()
{
    StoreVtable<game::map::CTiling::kVtable>(reinterpret_cast<void *>(game::map::CTiling::kInstance));
}

void CC_CDECL S4R_CTiling_SetVtableOnly()
{
    game::map::CTiling::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
#include "game/map/TileRecord.hpp"
#include "game/map/TileLinks.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/EcoSectorCells.hpp"
#include "game/map/EcoSectorRecordCache.hpp"
#include "game/map/BlockIndex.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/CTilingBlock.hpp"
#include "game/movement/ship/CShipRegistry.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/map/CellKind.hpp"
#include "game/map/TileWalkQueue.hpp"
#include "game/map/TileIdSet.hpp"

namespace game::map {

/* 0x522DA0 (thiscall, one argument, ret 4; vtable slot 9): the int32 at the table 0x849D34 indexed by the argument, not below 0 */
int32_t CTiling::ClampedTable849D34(int32_t index)
{
    const int32_t value = GAME_VAR(int32_t, kSectorCells + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 4);
    return value < 0 ? 0 : value;
}

/* 0x522DC0 (thiscall, one argument, ret 4; vtable slot 10): the table 0x8F3E0C at the argument, when below 0x4000 (unsigned)
   and negative; otherwise 0 */
int32_t CTiling::NegativeOrZeroTable8F3E0C(int32_t index)
{
    if (static_cast<uint32_t>(index) >= 0x4000) {
        return 0;
    }
    const int32_t value = EcoSectorCells::At(static_cast<uint32_t>(index)).CellCount();
    return value < 0 ? value : 0;
}

/* 0x522DF0 (thiscall, one argument, ret 4; vtable slot 11): see the header */
uint32_t CTiling::PositionOfEcoSector(int32_t ecoSector)
{
    const uint32_t id = static_cast<uint32_t>(ecoSector);
    if (id - 1 >= 0x3FFF) {
        return 0;
    }
    if (EcoSectorCells::At(id).CellCount() <= 0) {
        return 0;
    }

    /* the cached record: its index is the EcoSectorRecordCache entry of the id, used when it lies in 10 .. 0x7FFE */
    const uint32_t cached = EcoSectorRecordCache::At(id).Index();
    if (cached - 10 <= 0x7FF4) {
        const TileRecord &record = TileRecord::At(cached);
        if (record.Flags() < 0xFFFFFFFD && record.EcoSector() == id) {
            return static_cast<uint32_t>(static_cast<int>(record.Position()));
        }
    }

    /* the scan: from the cursor (reset to 10 when it is below 10 or above the count), then from 10 to the cursor */
    int32_t cursor = EcoSectorRecordCache::Cursor();
    const int32_t count = GAME_VAR(int32_t, kTileCount);
    if (cursor < 10 || cursor > count) {
        cursor = 10;
        EcoSectorRecordCache::SetCursor(10);
    }

    for (int32_t r = cursor; r <= count; ++r) {
        const TileRecord &record = TileRecord::At(static_cast<uint32_t>(r));
        if (record.Flags() < 0xFFFFFFFD) {
            const uint32_t key = record.EcoSector();
            if (static_cast<int32_t>(key) > 0) {
                EcoSectorRecordCache::At(key).SetIndex(static_cast<uint16_t>(r));
                if (key == id) {
                    EcoSectorRecordCache::SetCursor(r);
                    return static_cast<uint32_t>(static_cast<int>(record.Position()));
                }
            }
        }
    }
    for (int32_t r = 10; r <= cursor; ++r) {
        const TileRecord &record = TileRecord::At(static_cast<uint32_t>(r));
        if (record.Flags() < 0xFFFFFFFD) {
            const uint32_t key = record.EcoSector();
            if (static_cast<int32_t>(key) > 0) {
                EcoSectorRecordCache::At(key).SetIndex(static_cast<uint16_t>(r));
                if (key == id) {
                    EcoSectorRecordCache::SetCursor(r);
                    return static_cast<uint32_t>(static_cast<int>(record.Position()));
                }
            }
        }
    }
    EcoSectorRecordCache::SetCursor(10);
    return 0;
}

} /* namespace game::map */

int32_t CC_THISCALL S4R_CTiling_ClampedTable849D34(game::map::CTiling *self, int32_t index)
{
    const int32_t result = self->ClampedTable849D34(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CTiling_NegativeOrZeroTable8F3E0C(game::map::CTiling *self, int32_t index)
{
    const int32_t result = self->NegativeOrZeroTable8F3E0C(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x509840 (cdecl, the eco sector and the out pointers x and y, ret 0): PositionOfEcoSectorXY. The tiling object's
   PositionOfEcoSector (slot 11, here called directly); a positive packed position gives x (low word) and y (high word, signed). */
bool game::map::CTiling::PositionOfEcoSectorXY(int32_t ecoSector, int32_t *x, int32_t *y)
{
    const uint32_t packed = Current()->PositionOfEcoSector(ecoSector);
    if (static_cast<int32_t>(packed) > 0) {
        *x = static_cast<int32_t>(packed & 0xFFFFu);
        *y = static_cast<int32_t>(packed) >> 16;
        return true;
    }
    *x = 0;
    *y = 0;
    return false;
}

/* 0x509890 (cdecl, the eco sector, ret 0): SectorOfEcoSector. The tile at the position of the eco sector gives its sector (the
   low word of its record's +4); 0 when there is no position. */
uint32_t game::map::CTiling::SectorOfEcoSector(int32_t ecoSector)
{
    int32_t x = 0;
    int32_t y = 0;
    if (!PositionOfEcoSectorXY(ecoSector, &x, &y))
        return 0;
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cellWords = game::map::Landscape::Get().TileIds();
    const uint16_t cellWord = cellWords[y * width + x];
    return TileRecord::At(cellWord).Sector();
}

bool CC_CDECL S4R_CTiling_PositionOfEcoSectorXY(int32_t ecoSector, int32_t *x, int32_t *y)
{
    return game::map::CTiling::PositionOfEcoSectorXY(ecoSector, x, y);
}

uint32_t CC_CDECL S4R_CTiling_SectorOfEcoSector(int32_t ecoSector)
{
    return game::map::CTiling::SectorOfEcoSector(ecoSector);
}

uint32_t CC_THISCALL S4R_CTiling_PositionOfEcoSector(game::map::CTiling *self, int32_t ecoSector)
{
    const uint32_t result = self->PositionOfEcoSector(ecoSector);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x522F20 (thiscall, no arguments; ret 0; virtual slot 14): the global at 0x009A40FC */
int32_t game::map::CTiling::ReturnGlobal9A40FC()
{
    return GAME_VAR(int32_t, kBlockEntryTotal);
}

int32_t CC_THISCALL S4R_CTiling_ReturnGlobal9A40FC(game::map::CTiling *self)
{
    const int32_t result = self->ReturnGlobal9A40FC();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x523170 (thiscall, one argument; ret 4; virtual slot 18): the constant 0 */
int32_t game::map::CTiling::ReturnZero(int32_t unused)
{
    (void)unused;
    return 0;
}

int32_t CC_THISCALL S4R_CTiling_ReturnZero(game::map::CTiling *self, int32_t unused)
{
    const int32_t result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x522F10 (virtual slot 13; no arguments): the global at 0x9A4138 minus the global at 0x9A40FC */
int32_t game::map::CTiling::ReturnGlobalDifference()
{
    return GAME_VAR(int32_t, kGridCellCount) - GAME_VAR(int32_t, kBlockEntryTotal);
}

int32_t CC_THISCALL S4R_CTiling_ReturnGlobalDifference(game::map::CTiling *self)
{
    const int32_t result = self->ReturnGlobalDifference();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x522F00 (virtual slot 12; no arguments): see the header */
int32_t game::map::CTiling::ReturnGlobalAtLeastOne()
{
    const int32_t value = GAME_VAR(int32_t, kGridCellCount);
    return value > 0 ? value : 1;
}

int32_t CC_THISCALL S4R_CTiling_ReturnGlobalAtLeastOne(game::map::CTiling *self)
{
    const int32_t result = self->ReturnGlobalAtLeastOne();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x523160 (virtual slot 17; one stack argument, ret 4): see the header */
void game::map::CTiling::DoNothing(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_CTiling_DoNothing(game::map::CTiling *self, int32_t unused)
{
    self->DoNothing(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x522F30 (virtual slot 15; one stack argument, ret 4): see the header */
int32_t game::map::CTiling::ReadGlobalTable9A4100(int32_t index)
{
    if (static_cast<uint32_t>(index) >= 9)
        return 0;
    return reinterpret_cast<const int32_t *>(static_cast<uintptr_t>(kFlaggedTilesByOwner))[index];
}

int32_t CC_THISCALL S4R_CTiling_ReadGlobalTable9A4100(game::map::CTiling *self, int32_t index)
{
    const int32_t result = self->ReadGlobalTable9A4100(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x51F600 (cdecl, no arguments, ret 0): see the header */
void game::map::CTiling::ClearEdgeFlagsOnGrid()
{
    const int32_t count = GAME_VAR(int32_t, kGridWidth) * GAME_VAR(int32_t, kGridWidth);
    uint8_t *const cells = GAME_VAR(uint8_t *, kCellRecords);
    for (int32_t i = 0; i < count; ++i)
        cells[4 * i + 3] &= 0x7F;
}

void CC_CDECL S4R_CTiling_ClearEdgeFlagsOnGrid()
{
    game::map::CTiling::ClearEdgeFlagsOnGrid();
}

/* 0x51F5C0 (cdecl, two arguments, ret 0): see the header. The six (dx, dy) pairs are at 0x5F7F68, each an int32. */
void game::map::CTiling::UpdateEdgeFlagsAround(int32_t x, int32_t y)
{
    UpdateEdgeFlag(x, y);
    const int32_t *const pairs = reinterpret_cast<const int32_t *>(static_cast<uintptr_t>(0x005F7F68u));
    for (int32_t i = 0; i < 6; ++i)
        UpdateEdgeFlag(x + pairs[2 * i], y + pairs[2 * i + 1]);
}

void CC_CDECL S4R_CTiling_UpdateEdgeFlagsAround(int32_t x, int32_t y)
{
    game::map::CTiling::UpdateEdgeFlagsAround(x, y);
}

/* 0x522660 (thiscall, no arguments, ret 0; vtable slot 1): see the header. The fog object's slot 3 takes no arguments. */
void game::map::CTiling::ResetTables()
{
    if (GAME_VAR(uint32_t, kIsActive) == 0)
        return;
    GAME_VAR(uint32_t, kIsActive) = 0;
    game::map::CFogging *const fog = game::map::CFogging::Current();
    typedef void(CC_THISCALL * Fn)(game::map::CFogging *);
    reinterpret_cast<Fn>(VFUNC(fog, 3))(fog);
    game::movement::ship::CShipRegistry::CleanUp();
    GAME_VAR(uint32_t, kTileIdGrids) = 0;
    GAME_VAR(uint32_t, (kTileIdGrids + 4)) = 0;
    ClearGlobalWords();  /* the tail jump into 0x51F4F0 */
}

void CC_THISCALL S4R_CTiling_ResetTables(game::map::CTiling *self)
{
    (void)self;
    game::map::CTiling::ResetTables();
    S4R_NO_TAIL_JUMP();
}

/* 0x5225B0 (thiscall, seven stack arguments, ret 0x1C; vtable slot 0): see the header. The fog object's slot 2 takes two
   arguments (thiscall, ret 8); the original's argument order is (cells, extra). The table at 0x9A413C holds 4 bytes per cell,
   the flag table at 0x9A4140 one byte per cell. */
void game::map::CTiling::Init(int32_t width, void *cells, void *flags, void *table124, void *table128, void *extra, uint32_t sectorFlag)
{
    typedef void(CC_THISCALL * ResetFn)(game::map::CTiling *);
    reinterpret_cast<ResetFn>(VFUNC(this, 1))(this);
    Setup(width, cells, flags, extra);
    GAME_VAR(void *, kTileIdGrids) = table124;
    GAME_VAR(void *, (kTileIdGrids + 4)) = table128;
    const int32_t count = width * width;
    const uint8_t *const cellTable = GAME_VAR(const uint8_t *, kCellRecords);
    uint8_t *const flagTable = GAME_VAR(uint8_t *, kCellFlags);
    for (int32_t i = 0; i < count; ++i) {
        if (!game::map::IsLandKind(static_cast<game::map::CellKind>(cellTable[4 * i + 1])))
            flagTable[i] |= 1;
    }
    SetBorderFlags();
    game::map::CFogging *const fog = game::map::CFogging::Current();
    typedef void(CC_THISCALL * FogFn)(game::map::CFogging *, void *, void *);
    reinterpret_cast<FogFn>(VFUNC(fog, 2))(fog, cells, extra);
    game::movement::ship::CShipRegistry::Begin(static_cast<uint16_t *>(table128));
    BuildBlocks();
    BuildTileNeighbourLists();
    RebuildSectors(static_cast<uint8_t>(sectorFlag));
    CountSectors(static_cast<uint8_t>(sectorFlag));
    RebuildBlockTables();
    UpdateEdgeFlagsForBlocks();
    GAME_VAR(uint32_t, kIsActive) = 1;
}

void CC_THISCALL S4R_CTiling_Init(game::map::CTiling *self, int32_t width, void *cells, void *flags, void *table124, void *table128,
                                  void *extra, uint32_t sectorFlag)
{
    self->Init(width, cells, flags, table124, table128, extra, sectorFlag);
}

/* 0x5226A0 (thiscall, no arguments, ret 0; vtable slot 2): see the header. The fog object's slot 5 takes no arguments. */
void game::map::CTiling::Tick()
{
    if (GAME_VAR(uint32_t, kIsActive) != 0)
        CompactWordPool(0x10);
    game::map::CFogging *const fog = game::map::CFogging::Current();
    typedef void(CC_THISCALL * Fn)(game::map::CFogging *);
    reinterpret_cast<Fn>(VFUNC(fog, 5))(fog);
}

void CC_THISCALL S4R_CTiling_Tick(game::map::CTiling *self)
{
    (void)self;
    game::map::CTiling::Tick();
}

namespace {

/* the high byte of the pool word at index (the byte at 0x873E05 + 2 * index of the original; the index may be negative) */
uint8_t PoolHigh(int32_t index)
{
    return reinterpret_cast<const uint8_t *>(game::map::TileRecord::WordPool())[2 * index + 1];
}

} /* namespace */

/* 0x51EE50 (cdecl, one stack argument: the budget; plain ret; eax is not read by any caller, so it is void). See the header.
   Two passes over the word pool. Pass 1 (the original's loop at 0x51EE67): trims the top mark while the word below it is free
   (high byte 0xFF), advances the first-free mark while the high byte is below 0xFE, then finds the record start E (high byte 0xFD)
   scanning down from top - 2. When the free words from the first-free mark F, up to F + (top - E), are all 0xFF, the record at E is
   moved to F (CopyWordBlock(F, E), which returns the length in eax); both marks move by that length (the top mark down, the first-free
   mark up) and the counter drops by one. The loop goes on while the counter was not negative before the drop. Pass 2 (0x51EF81):
   the same trims and advance, but the source is the first word from F that is not 0xFF (no bound), and the top mark is not moved.
   Its counter is the first pass's counter, and it runs counter + 1 times, stopping early at the same tests. Each early return of
   the original (the jle/jge exits) leaves the marks as they were stored. The original has no EH frame. */
void game::map::CTiling::CompactWordPool(int32_t budget)
{
    if (budget < 0)
        return;
    int32_t counter = budget - 1;
    for (;;) {
        int32_t top = GAME_VAR(int32_t, kWordPoolTop);
        while (PoolHigh(top - 2) == 0xFF)
            top -= 2;
        GAME_VAR(int32_t, kWordPoolTop) = top;
        if (top <= 2)
            return;
        int32_t first = GAME_VAR(int32_t, kWordPoolFirstFree);
        while (PoolHigh(first) < 0xFE)
            first += 2;
        GAME_VAR(int32_t, kWordPoolFirstFree) = first;
        if (first >= top)
            return;
        int32_t record = top - 2;
        while (PoolHigh(record) != 0xFD)
            record -= 2;
        const int32_t limit = first - record + top;
        int32_t scan = first;
        while (scan < limit && PoolHigh(scan) == 0xFF)
            scan += 2;
        if (scan < limit)
            break; /* the free run at F is too short: pass 2 */
        const int32_t moved = static_cast<int32_t>(
            game::map::TileRecord::CopyWordBlock(static_cast<uint32_t>(first), static_cast<uint32_t>(record)));
        GAME_VAR(int32_t, kWordPoolFirstFree) = GAME_VAR(int32_t, kWordPoolFirstFree) + moved;
        GAME_VAR(int32_t, kWordPoolTop) = GAME_VAR(int32_t, kWordPoolTop) - moved;
        const int32_t current = counter;
        counter = current - 1;
        if (current < 0)
            return;
    }

    /* pass 2: the original enters it with the counter (0x51EF72/0x51EF76); a negative counter exits at once */
    if (counter < 0)
        return;
    int32_t remaining = counter - 1;
    for (;;) {
        int32_t top = GAME_VAR(int32_t, kWordPoolTop);
        while (PoolHigh(top - 2) == 0xFF)
            top -= 2;
        GAME_VAR(int32_t, kWordPoolTop) = top;
        if (top <= 2)
            return;
        int32_t first = GAME_VAR(int32_t, kWordPoolFirstFree);
        while (PoolHigh(first) < 0xFE)
            first += 2;
        GAME_VAR(int32_t, kWordPoolFirstFree) = first;
        if (first >= top)
            return;
        int32_t used = first;
        while (PoolHigh(used) == 0xFF)
            used += 2;
        const uint32_t moved = game::map::TileRecord::CopyWordBlock(static_cast<uint32_t>(first), static_cast<uint32_t>(used));
        GAME_VAR(int32_t, kWordPoolFirstFree) = GAME_VAR(int32_t, kWordPoolFirstFree) + static_cast<int32_t>(moved);
        const int32_t current = remaining;
        remaining = current - 1;
        if (current < 0)
            return;
    }
}

void CC_CDECL S4R_CTiling_CompactWordPool(int32_t budget)
{
    game::map::CTiling::CompactWordPool(budget);
    S4R_NO_TAIL_JUMP();
}

/* 0x51F4F0 (cdecl, no arguments, ret 0): when the word at 0x9A4130 is set, clears it and the four words 0x9A4134..0x9A4140 */
void game::map::CTiling::ClearGlobalWords()
{
    if (GAME_VAR(uint32_t, kGeometrySet) == 0)
        return;
    GAME_VAR(uint32_t, kGeometrySet) = 0;
    GAME_VAR(uint32_t, kGridWidth) = 0;
    GAME_VAR(uint32_t, kGridCellCount) = 0;
    GAME_VAR(uint32_t, kCellRecords) = 0;
    GAME_VAR(uint32_t, kCellFlags) = 0;
}

void CC_CDECL S4R_CTiling_ClearGlobalWords()
{
    game::map::CTiling::ClearGlobalWords();
}

/* 0x520270 (cdecl, no arguments, ret 0): see the header. The width is the dword at 0x9A4134, the grid 0x9A4140 (one byte per cell). */
void game::map::CTiling::SetBorderFlags()
{
    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    uint8_t *const flags = GAME_VAR(uint8_t *, kCellFlags);
    for (int32_t i = 0; i < width; ++i)
        flags[i] |= 1;                                   /* row 0 */
    for (int32_t i = 0; i < width; ++i)
        flags[(width - 1) * width + i] |= 1;             /* row W-1 */
    for (int32_t k = 0; k < width; ++k)
        flags[k * width] |= 1;                           /* column 0 */
    for (int32_t k = 0; k < width; ++k)
        flags[(width - 1) + k * width] |= 1;             /* column W-1 */
}

void CC_CDECL S4R_CTiling_SetBorderFlags()
{
    game::map::CTiling::SetBorderFlags();
}

/* 0x51F520 (cdecl, two arguments (x, y), ret 0): see the header. The type of an object id is the low nibble of the dword at
   0x9040F8 + 20 * id; the cell records at 0x9A413C are 4 bytes each, the id table at 0x9A4124 is one word per cell. */
void game::map::CTiling::UpdateEdgeFlag(int32_t x, int32_t y)
{
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    const int32_t idx = static_cast<int32_t>(width) * y + x;
    uint8_t *const cells = GAME_VAR(uint8_t *, kCellRecords);
    const uint16_t *const ids = GAME_VAR(const uint16_t *, kTileIdGrids);
    const bool inner = static_cast<uint32_t>(x - 1) < width - 2 && static_cast<uint32_t>(y - 1) < width - 2;
    bool set = false;
    if (inner) {
        const uint32_t type = GAME_VAR(uint32_t, kTileRecords + 20u * ids[idx]) & 0xF;
        if (type != 0) {
            for (int32_t k = 0; k < 6 && !set; ++k) {
                const int32_t offset = GAME_VAR(int32_t, kEdgeNeighbourOffsets + 4 * k);
                const int32_t n = idx + offset;
                const uint32_t neighbourType = GAME_VAR(uint32_t, kTileRecords + 20u * ids[n]) & 0xF;
                if (neighbourType == type)
                    continue;
                if (game::map::IsLandKind(static_cast<game::map::CellKind>(cells[n * 4 + 1])))
                    set = true;
            }
        }
    }
    if (set)
        cells[idx * 4 + 3] |= 0x80;
    else
        cells[idx * 4 + 3] &= 0x7F;
}

void CC_CDECL S4R_CTiling_UpdateEdgeFlag(int32_t x, int32_t y)
{
    game::map::CTiling::UpdateEdgeFlag(x, y);
}

/* 0x51F620 (cdecl, no arguments, ret 0): see the header. The block table at 0x832828 has one byte per block, 0x80 bytes per
   row of blocks; a block is visited when its byte is not zero, and UpdateEdgeFlag runs for its 16x16 cells. The original
   pushes the row coordinate first and the column coordinate second, so the column is the first argument (x) and the row
   the second (y). */
void game::map::CTiling::UpdateEdgeFlagsForBlocks()
{
    const int32_t blocks = GAME_VAR(int32_t, kGridWidth) >> 4;
    if (blocks <= 0)
        return;
    const uint8_t *const table = reinterpret_cast<const uint8_t *>(kBlockOwnerBits);
    for (int32_t row = 0; row < blocks; ++row) {
        for (int32_t col = 0; col < blocks; ++col) {
            if (table[0x80 * row + 2 * col] == 0)
                continue;
            for (int32_t k = 0; k < 16; ++k)
                for (int32_t m = 0; m < 16; ++m)
                    UpdateEdgeFlag(col * 16 + m, row * 16 + k);
        }
    }
}

void CC_CDECL S4R_CTiling_UpdateEdgeFlagsForBlocks()
{
    game::map::CTiling::UpdateEdgeFlagsForBlocks();
}

/* 0x51F420 (cdecl, four arguments, ret 0): see the header. */
void game::map::CTiling::Setup(int32_t width, void *cells, void *flags, void *extra)
{
    ClearGlobalWords();
    GAME_VAR(int32_t, kGridWidth) = width;
    GAME_VAR(int32_t, kGridCellCount) = width * width;
    GAME_VAR(void *, kCellRecords) = cells;
    GAME_VAR(void *, kCellFlags) = flags;
    GAME_VAR(void *, kCellExtra) = extra;

    /* six (base, stride) pairs at 0x5F7F68: the value base + stride * W goes to two arrays, at 0x86AD48 and 0x86AD60 */
    for (int32_t i = 0; i < 6; ++i) {
        const int32_t base = GAME_VAR(int32_t, 0x005F7F68 + 8 * i);
        const int32_t stride = GAME_VAR(int32_t, 0x005F7F6C + 8 * i);
        const int32_t value = base + stride * width;
        GAME_VAR(int32_t, 0x0086AD48 + 4 * i) = value;
        GAME_VAR(int32_t, 0x0086AD60 + 4 * i) = value;
    }

    /* the six neighbour offsets of UpdateEdgeFlag */
    GAME_VAR(int32_t, kEdgeNeighbourOffsets) = -1 - width;
    GAME_VAR(int32_t, 0x009040DC) = -width;
    GAME_VAR(int32_t, 0x009040E0) = -1;
    GAME_VAR(int32_t, 0x009040E4) = 1;
    GAME_VAR(int32_t, 0x009040E8) = width;
    GAME_VAR(int32_t, 0x009040EC) = width + 1;

    /* 19 values: dy * W + dx of the signed byte pairs at 0x66E6EC (dx) and 0x66E6ED (dy), one per four bytes */
    for (int32_t k = 0; k < 0x4C; k += 4) {
        const int32_t dx = GAME_VAR(int8_t, 0x0066E6EC + k);
        const int32_t dy = GAME_VAR(int8_t, 0x0066E6ED + k);
        GAME_VAR(int32_t, kNeighbourOffsets19 + k) = dy * width + dx;
    }
    GAME_VAR(int32_t, kGeometrySet) = 1;
}

void CC_CDECL S4R_CTiling_Setup(int32_t width, void *cells, void *flags, void *extra)
{
    game::map::CTiling::Setup(width, cells, flags, extra);
}

/* 0x51F6E0 (fastcall, the block in ecx, ret 0): see the header. The stores run in the original's order. */
void game::map::CTiling::ResetBlockTable(void *block)
{
    uint8_t *const base = static_cast<uint8_t *>(block);
    *reinterpret_cast<uint32_t *>(base) = 0;
    *reinterpret_cast<uint32_t *>(base + 0x28004) = 1;
    uint32_t *const words = reinterpret_cast<uint32_t *>(base);
    for (uint32_t i = 1; i <= 0x2000; ++i)
        words[i] = 0;
    for (uint32_t i = 0x2001; i <= 0xA000; ++i)
        words[i] = 0xFFFFFFFFu;
    base[4] = 1;
    *reinterpret_cast<uint32_t *>(base + 0x8004) = 0;
}

void CC_FASTCALL S4R_CTiling_ResetBlockTable(void *block)
{
    game::map::CTiling::ResetBlockTable(block);
}

/* 0x523220 (thiscall, the block in ecx, one byte argument, ret 4): see the header. */
uint32_t game::map::CTiling::AllocateSlot(void *block, uint8_t flag)
{
    uint8_t *const base = static_cast<uint8_t *>(block);
    ++*reinterpret_cast<uint32_t *>(base);
    uint32_t cursor = *reinterpret_cast<uint32_t *>(base + 0x28004);
    while (base[4 + cursor] != 0)
        cursor = (cursor + 1) & 0x7FFF;
    *reinterpret_cast<uint32_t *>(base + 0x28004) = cursor;
    base[4 + cursor] = static_cast<uint8_t>(flag | 1);
    *reinterpret_cast<uint32_t *>(base + 0x8004 + 4 * cursor) = 0;
    return cursor;
}

uint32_t CC_THISCALL S4R_CTiling_AllocateSlot(void *block, uint8_t flag)
{
    return game::map::CTiling::AllocateSlot(block, flag);
}

/* 0x523280 (see the header) */
uint32_t game::map::CTiling::FreeSlot(void *block, int32_t slot)
{
    uint8_t *const base = static_cast<uint8_t *>(block);
    int32_t &count = *reinterpret_cast<int32_t *>(base);
    if (count <= 0 || slot <= 0)
        return 0;
    --count;
    base[4 + slot] = 0;
    *reinterpret_cast<uint32_t *>(base + 0x8004 + 4 * slot) = 0xFFFFFFFFu;
    return 1;
}

uint32_t CC_THISCALL S4R_CTiling_FreeSlot(void *block, int32_t slot)
{
    return game::map::CTiling::FreeSlot(block, slot);
}

/* 0x5210F0 (see the header) */
void game::map::CTiling::RelabelSector(int32_t tile, uint32_t sector)
{
    static_assert(sizeof(int32_t) == 4, "worklist entries");
    int32_t work[0x8000];
    const uint32_t mask = GAME_VAR(uint32_t, kTileRecords + 20u * static_cast<uint32_t>(tile)) & 0x3C000000u;
    const uint16_t rootSector = GAME_VAR(uint16_t, (kTileRecords + 4) + 20u * static_cast<uint32_t>(tile));
    work[0] = tile;
    uint32_t head = 0;
    uint32_t count = 1;
    while (head != count) {
        const uint32_t idx = static_cast<uint32_t>(work[head]);
        head += 1;
        if (GAME_VAR(uint16_t, (kTileRecords + 4) + 20u * idx) != rootSector) {
            continue;
        }
        GAME_VAR(uint16_t, (kTileRecords + 4) + 20u * idx) = static_cast<uint16_t>(sector);
        const uint8_t *const links = GAME_VAR(const uint8_t *, kTileRecords + 20u * idx + 0x10);
        const uint32_t linkCount = links[0];
        for (uint32_t k = 0; k < linkCount; ++k) {
            const uint32_t linked = *reinterpret_cast<const uint16_t *>(links + 4 + 2 * k);
            if (GAME_VAR(uint32_t, kTileRecords + 20u * linked) & mask) {
                work[count] = static_cast<int32_t>(linked);
                count += 1;
            }
        }
    }
}

void CC_CDECL S4R_CTiling_RelabelSector(int32_t tile, uint32_t sector)
{
    game::map::CTiling::RelabelSector(tile, sector);
    S4R_NO_TAIL_JUMP();
}

/* 0x521640 (see the header) */
void game::map::CTiling::RelabelEcoSector(int32_t tile, uint32_t ecoSector)
{
    int32_t work[0x8000];
    const uint32_t owner = GAME_VAR(uint32_t, kTileRecords + 20u * static_cast<uint32_t>(tile)) & 0xFu;
    const uint16_t rootEcoSector = GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * static_cast<uint32_t>(tile));
    work[0] = tile;
    uint32_t head = 0;
    uint32_t count = 1;
    while (head != count) {
        const uint32_t idx = static_cast<uint32_t>(work[head]);
        head += 1;
        if (GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * idx) != rootEcoSector) {
            continue;
        }
        GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * idx) = static_cast<uint16_t>(ecoSector);
        const uint8_t *const links = GAME_VAR(const uint8_t *, kTileRecords + 20u * idx + 0x10);
        const uint32_t linkCount = links[0];
        for (uint32_t k = 0; k < linkCount; ++k) {
            const uint32_t linked = *reinterpret_cast<const uint16_t *>(links + 4 + 2 * k);
            if ((GAME_VAR(uint32_t, kTileRecords + 20u * linked) & 0xFu) == owner) {
                work[count] = static_cast<int32_t>(linked);
                count += 1;
            }
        }
    }
}

void CC_CDECL S4R_CTiling_RelabelEcoSector(int32_t tile, uint32_t ecoSector)
{
    game::map::CTiling::RelabelEcoSector(tile, ecoSector);
    S4R_NO_TAIL_JUMP();
}

/* 0x520B30 (see the header) */
void game::map::CTiling::RebuildSectors(uint8_t useManager)
{
    ResetBlockTable(reinterpret_cast<void *>(0x00841D30));
    const int32_t count = GAME_VAR(int32_t, kTileCount);
    EcoSectorCells::MarkAllUnused();
    GAME_VAR(uint32_t, kNextEcoSectorId) = 0;
    EcoSectorRecordCache::Clear();
    if (count < 10) {
        return;
    }
    for (int32_t i = 10; i <= count; ++i) {
        const uint32_t flags = GAME_VAR(uint32_t, kTileRecords + 20u * static_cast<uint32_t>(i));
        GAME_VAR(uint16_t, (kTileRecords + 4) + 20u * static_cast<uint32_t>(i)) = (flags >= 0xFFFFFFFDu) ? 0xFFFF : 0;
        GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * static_cast<uint32_t>(i)) = (flags >= 0xFFFFFFFDu) ? 0xFFFF : 0;
    }
    for (int32_t i = 10; i <= count; ++i) {
        const uint32_t flags = GAME_VAR(uint32_t, kTileRecords + 20u * static_cast<uint32_t>(i));
        const uint32_t sector = GAME_VAR(uint16_t, (kTileRecords + 4) + 20u * static_cast<uint32_t>(i));
        if (sector == 0 && (flags & 0x04000000u) == 0) {
            const uint8_t flag = (flags & 0x08000000u) ? 8 : 2;
            const uint32_t slot = AllocateSlot(reinterpret_cast<void *>(0x00841D30), flag);
            RelabelSector(i, slot);
        }
    }
    for (int32_t i = 10; i <= count; ++i) {
        const uint32_t flags = GAME_VAR(uint32_t, kTileRecords + 20u * static_cast<uint32_t>(i));
        const uint32_t ecoSector = GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * static_cast<uint32_t>(i));
        const uint32_t owner = flags & 0xFu;
        if (ecoSector == 0 && owner != 0) {
            uint32_t id = 0;
            if (useManager != 0) {
                id = static_cast<uint32_t>(S4R_CEcoSectorManager_AddSectorWrap(&game::ecosector::CEcoSectorManager::Instance(), static_cast<int>(owner)));
            } else {
                GAME_VAR(uint32_t, kNextEcoSectorId) += 1;
                id = GAME_VAR(uint32_t, kNextEcoSectorId);
            }
            EcoSectorCells::At(id).SetCellCount(0);
            RelabelEcoSector(i, id);
        }
    }
}

void CC_CDECL S4R_CTiling_RebuildSectors(uint32_t useManager)
{
    game::map::CTiling::RebuildSectors(static_cast<uint8_t>(useManager));
    S4R_NO_TAIL_JUMP();
}

/* 0x520AB0 (see the header) */
void game::map::CTiling::CountSectors(uint8_t withEcoSectors)
{
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    const uint32_t cells = width * width;
    const uint16_t *const ids = GAME_VAR(const uint16_t *, kTileIdGrids);
    for (uint32_t i = 0; i < cells; ++i) {
        const uint32_t id = ids[i];
        const uint32_t sector = GAME_VAR(uint16_t, (kTileRecords + 4) + 20u * id);
        const uint32_t ecoSector = GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * id);
        if (sector == 0) {
            continue;
        }
        GAME_VAR(int32_t, kSectorCells + 4u * sector) += 1;
        if (ecoSector == 0) {
            continue;
        }
        EcoSectorCells::At(ecoSector).AddCell();
        if (withEcoSectors != 0) {
            ((void (CC_THISCALL *)(void *, int, int, int))0x004A09E0)(&game::ecosector::CEcoSectorManager::Instance(), static_cast<int>(i), 0, static_cast<int>(ecoSector));
        }
    }
}

void CC_CDECL S4R_CTiling_CountSectors(uint32_t withEcoSectors)
{
    game::map::CTiling::CountSectors(static_cast<uint8_t>(withEcoSectors));
    S4R_NO_TAIL_JUMP();
}

/* 0x51E710 (see the header) */
void game::map::CTiling::RebuildFreeList()
{
    uint32_t used = 0;
    uint32_t last = 9;
    GAME_VAR(uint32_t, 0x009041B0) = 0;
    uint32_t prevId = 9;
    uint32_t prevOff = 0xB4;
    uint32_t off = 0xC8;
    uint32_t id = 10;
    do {
        const uint32_t flags = GAME_VAR(uint32_t, kTileRecords + off);
        if (flags < 0xFFFFFFFDu) {
            used += 1;
            last = id;
        } else {
            GAME_VAR(uint32_t, (kTileRecords + 4) + off) = prevId;
            GAME_VAR(uint32_t, (kTileRecords + 8) + prevOff) = id;
            prevId = id;
            prevOff = off;
        }
        off += 20;
        id += 1;
    } while (off <= 0x9FFD8u);
    GAME_VAR(uint32_t, (kTileRecords + 8) + 20u * prevId) = 0x7FFF;
    GAME_VAR(uint32_t, kUsedTileCount) = used;
    GAME_VAR(uint32_t, kTileCount) = last;
    GAME_VAR(uint32_t, kLastFreeTile) = prevId;
    GAME_VAR(uint32_t, 0x009A40EC) = 0;
}

void CC_CDECL S4R_CTiling_RebuildFreeList()
{
    game::map::CTiling::RebuildFreeList();
    S4R_NO_TAIL_JUMP();
}

/* 0x51E5A0 (see the header) */
void game::map::CTiling::LinkTile(int32_t tile)
{
    const uint32_t i = static_cast<uint32_t>(tile);
    TileRecord &rec = TileRecord::At(i);
    const int32_t key = static_cast<int32_t>(static_cast<int>(rec.Position()));
    const uint32_t cell = BlockIndex::Of(MapPosition(key)).Index();
    uint16_t *const cellWord = reinterpret_cast<uint16_t *>(kBlockTileChains + 4u * cell);
    const uint16_t head = cellWord[0];
    if (head == 0) {
        cellWord[0] = static_cast<uint16_t>(i);
        cellWord[1] = static_cast<uint16_t>(i);
        rec.SetPrevId(0);
        rec.SetNextId(0);
        return;
    }
    if (cellWord[1] == 0) {
        cellWord[1] = head;
    }
    if (rec.Flags() & 0x08000000u) {
        const uint16_t tail = cellWord[1];
        TileRecord::At(tail).SetNextId(static_cast<uint16_t>(i));
        rec.SetNextId(0);
        rec.SetPrevId(tail);
        cellWord[1] = static_cast<uint16_t>(i);
    } else {
        TileRecord::At(head).SetPrevId(static_cast<uint16_t>(i));
        rec.SetPrevId(0);
        rec.SetNextId(head);
        cellWord[0] = static_cast<uint16_t>(i);
    }
}

void CC_CDECL S4R_CTiling_LinkTile(uint32_t tile)
{
    game::map::CTiling::LinkTile(static_cast<int32_t>(tile));
    S4R_NO_TAIL_JUMP();
}

/* 0x51E650 (see the header) */
void game::map::CTiling::UnlinkTile(int32_t tile)
{
    const uint32_t i = static_cast<uint32_t>(tile);
    TileRecord &rec = TileRecord::At(i);
    const int32_t key = static_cast<int32_t>(static_cast<int>(rec.Position()));
    const uint32_t cell = BlockIndex::Of(MapPosition(key)).Index();
    uint16_t *const cellWord = reinterpret_cast<uint16_t *>(kBlockTileChains + 4u * cell);
    const uint16_t prev = rec.PrevId();
    const uint16_t next = rec.NextId();
    if (prev == 0) {
        cellWord[0] = next;
    } else {
        TileRecord::At(prev).SetNextId(next);
    }
    if (next == 0) {
        cellWord[1] = prev;
    } else {
        TileRecord::At(next).SetPrevId(prev);
    }
}

void CC_CDECL S4R_CTiling_UnlinkTile(uint32_t tile)
{
    game::map::CTiling::UnlinkTile(static_cast<int32_t>(tile));
    S4R_NO_TAIL_JUMP();
}

/* 0x51E790 (see the header) */
uint32_t game::map::CTiling::AllocRecord()
{
    if (GAME_VAR(int32_t, kUsedTileCount) >= 0x7FF5) {
        ((void (CC_CDECL *)(const char *))0x004F69B0)(reinterpret_cast<const char *>(0x00660740u));
        RebuildFreeList();
        if (GAME_VAR(int32_t, kUsedTileCount) >= 0x7FF5) {
            if (((int (CC_STDCALL *)(int, const char *, unsigned, const char *))IAT_PTR(0x005C1054))(
                    1, reinterpret_cast<const char *>(0x006606E0u), 0x167u, reinterpret_cast<const char *>(0x00660728u)) == 1) {
                __asm__ __volatile__("int3");
            }
            return 0;
        }
    }
    uint32_t idx = GAME_VAR(uint32_t, kNextFreeTile);
    if (idx - 10u > 0x7FF4u) {
        ((void (CC_CDECL *)(const char *))0x004F69B0)(reinterpret_cast<const char *>(0x00660690u));
        RebuildFreeList();
        idx = GAME_VAR(uint32_t, kNextFreeTile);
        if (idx - 10u > 0x7FF4u) {
            if (((int (CC_STDCALL *)(int, const char *, unsigned, const char *))IAT_PTR(0x005C1054))(
                    1, reinterpret_cast<const char *>(0x006606E0u), 0x17Du, reinterpret_cast<const char *>(0x00660674u)) == 1) {
                __asm__ __volatile__("int3");
            }
            return 0;
        }
    }
    const uint32_t next = GAME_VAR(uint32_t, (kTileRecords + 8) + 20u * idx);
    GAME_VAR(uint32_t, (kTileRecords + 4) + 20u * next) = 9;
    GAME_VAR(uint32_t, kNextFreeTile) = next;
    GAME_VAR(uint32_t, kTileRecords + 20u * idx) = 0;
    GAME_VAR(int32_t, kUsedTileCount) = GAME_VAR(int32_t, kUsedTileCount) + 1;
    if (static_cast<int32_t>(idx) > GAME_VAR(int32_t, kTileCount)) {
        GAME_VAR(uint32_t, kTileCount) = idx;
    }
    return idx;
}

uint32_t CC_CDECL S4R_CTiling_AllocRecord()
{
    const uint32_t r = game::map::CTiling::AllocRecord();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51C1A0 (see the header). The block of the position is (x >> 4, y >> 4), BlockY signed like the original's pos >> 20; the
   byte index is ((BlockY << 6) + BlockX) * 2. The bit is (1 << owner) >> 1 as the original's sar, so owner 1 gives bit 0. */
void game::map::CTiling::MarkOwnerBits(MapPosition pos, uint32_t owner)
{
    if (owner == 0) {
        return;
    }
    const uint8_t bit = static_cast<uint8_t>(static_cast<int32_t>(1u << (owner & 31u)) >> 1);
    const BlockIndex block = BlockIndex::Of(pos);
    const uint32_t offset = block.Offset(2u);
    const int32_t blockX = block.X();
    auto byteAt = [offset](uint32_t base) -> uint8_t & { return *reinterpret_cast<uint8_t *>(base + offset); };
    if (byteAt(kBlockOwnerBits) & bit) {
        return;
    }
    byteAt(kBlockOwnerBits) |= bit;
    byteAt(0x008327A9u) |= bit;
    byteAt(0x00832829u) |= bit;
    byteAt(0x008328A9u) |= bit;
    if (blockX > 0) {
        byteAt(0x008327A7u) |= bit;
        byteAt(0x00832827u) |= bit;
        byteAt(0x008328A7u) |= bit;
    }
    if (blockX < 0x3F) {
        byteAt(0x008327ABu) |= bit;
        byteAt(0x0083282Bu) |= bit;
        byteAt(0x008328ABu) |= bit;
    }
}

void CC_CDECL S4R_CTiling_MarkOwnerBits(int32_t pos, uint32_t owner)
{
    game::map::CTiling::MarkOwnerBits(game::map::MapPosition(pos), owner);
    S4R_NO_TAIL_JUMP();
}

/* 0x51E880 (see the header) */
uint32_t game::map::CTiling::CreateTile(uint32_t flags, MapPosition pos)
{
    const uint32_t index = AllocRecord();
    TileRecord &record = TileRecord::At(index);
    record.SetFlags(flags);
    record.SetPosition(pos);
    record.SetWords(TileRecord::WordPool());
    record.ClearSectors();
    LinkTile(static_cast<int32_t>(index));
    const uint32_t owner = flags & 0xFu;
    if (owner != 0) {
        MarkOwnerBits(pos, owner);
    }
    return index;
}

uint32_t CC_CDECL S4R_CTiling_CreateTile(uint32_t flags, int32_t pos)
{
    const uint32_t r = game::map::CTiling::CreateTile(flags, game::map::MapPosition(pos));
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51E8D0 (see the header) */
uint32_t game::map::CTiling::CopyTile(uint32_t source)
{
    const uint32_t index = AllocRecord();
    TileRecord &record = TileRecord::At(index);
    record = TileRecord::At(source);
    record.SetWords(TileRecord::WordPool());
    record.SetFlags(record.Flags() & 0xFFC01FFFu);
    LinkTile(static_cast<int32_t>(index));
    return index;
}

uint32_t CC_CDECL S4R_CTiling_CopyTile(uint32_t source)
{
    const uint32_t r = game::map::CTiling::CopyTile(source);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51C080 (see the header). Reads only. The block's byte, OR the bytes at the same block of the row above and below, and of
   the left and right neighbours when they exist (x > 0, x < 0x3F). */
uint8_t game::map::CTiling::BlockFlags(int32_t x, int32_t y)
{
    const uint32_t offset = BlockIndex(x, y).Offset(2u);
    auto at = [offset](uint32_t base) -> uint8_t { return *reinterpret_cast<uint8_t *>(base + offset); };
    uint8_t value = static_cast<uint8_t>(at(0x008328A8u) | at(kBlockOwnerBits) | at(0x008327A8u));
    if (x > 0) {
        value = static_cast<uint8_t>(value | at(0x008328A6u) | at(0x00832826u) | at(0x008327A6u));
    }
    if (x < 0x3F) {
        value = static_cast<uint8_t>(value | at(0x008328AAu) | at(0x0083282Au) | at(0x008327AAu));
    }
    return value;
}

uint32_t CC_CDECL S4R_CTiling_BlockFlags(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CTiling::BlockFlags(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51C030 (see the header). Reads only. The owner bit of each tile of the block, from its cell list (cell words at 0x83DC2C,
   4 bytes per block; the link at +0xE of each record). The original reads the owner from the record's flags and shifts a 1 by it. */
uint32_t game::map::CTiling::BlockOwners(int32_t x, int32_t y)
{
    uint32_t mask = 0;
    for (uint16_t id = *reinterpret_cast<uint16_t *>(kBlockTileChains + 4u * BlockIndex(x, y).Index()); id != 0;
         id = TileRecord::At(id).NextId()) {
        const uint32_t owner = TileRecord::At(id).Flags() & 0xFu;
        mask |= static_cast<uint32_t>(static_cast<int32_t>(1u << owner) >> 1);
    }
    return mask;
}

uint32_t CC_CDECL S4R_CTiling_BlockOwners(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CTiling::BlockOwners(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51C100 (see the header). Two passes over the blocks: the owner bytes first (the table at 0x832828), then the flag bytes
   (0x832829), which read the owner bytes of the neighbours. The count of blocks per side is the map size shifted by 4. */
void game::map::CTiling::RebuildBlockTables()
{
    const int32_t blocks = game::map::Landscape::Get().Size() >> 4;
    for (uint32_t i = 0; i < 0x840u; ++i) {
        GAME_VAR(uint32_t, 0x008327A8u + 4u * i) = 0;
    }
    for (int32_t y = 0; y < blocks; ++y) {
        for (int32_t x = 0; x < blocks; ++x) {
            GAME_VAR(uint8_t, kBlockOwnerBits + BlockIndex(x, y).Offset(2u)) = static_cast<uint8_t>(BlockOwners(x, y));
        }
    }
    for (int32_t y = 0; y < blocks; ++y) {
        for (int32_t x = 0; x < blocks; ++x) {
            GAME_VAR(uint8_t, 0x00832829u + BlockIndex(x, y).Offset(2u)) = BlockFlags(x, y);
        }
    }
}

void CC_CDECL S4R_CTiling_RebuildBlockTables()
{
    game::map::CTiling::RebuildBlockTables();
    S4R_NO_TAIL_JUMP();
}

/* 0x51C270 (see the header). Clears the owner's bit of the block when no tile of the block (its cell list at 0x83DC2C) still
   has the owner's flag (0x10 << owner). The original then calls 0x51C080 six times for the neighbour blocks; those calls read
   only and their results are unused, so they are not made here. */
void game::map::CTiling::ClearOwnerBits(MapPosition pos, uint32_t owner)
{
    if (owner == 0) {
        return;
    }
    const BlockIndex block = BlockIndex::Of(pos);
    const uint32_t ownerFlag = 0x10u << (owner & 31u);
    for (uint16_t id = *reinterpret_cast<uint16_t *>(kBlockTileChains + 4u * block.Index()); id != 0;
         id = TileRecord::At(id).NextId()) {
        if (TileRecord::At(id).Flags() & ownerFlag) {
            return;
        }
    }
    const uint32_t bit = static_cast<uint32_t>(static_cast<int32_t>(1u << (owner & 31u)) >> 1);
    uint8_t *const entry = reinterpret_cast<uint8_t *>(kBlockOwnerBits + block.Offset(2u));
    *entry = static_cast<uint8_t>(*entry & ~bit);
}

void CC_CDECL S4R_CTiling_ClearOwnerBits(int32_t pos, uint32_t owner)
{
    game::map::CTiling::ClearOwnerBits(game::map::MapPosition(pos), owner);
    S4R_NO_TAIL_JUMP();
}

/* 0x51E920 (see the header). Frees a record: unlinks it, clears its owner's block bit, makes it the head of the free list (its
   +4 is 9, its +8 the old head, which gets it as its +4), lowers the count, rebuilds the free list when the count goes negative,
   and lowers the tile count at 0x869D3C past the free records when the record was the last one. */
void game::map::CTiling::FreeRecord(uint32_t index)
{
    if (index - 10u > 0x7FF4u) {
        return;
    }
    TileRecord &record = TileRecord::At(index);
    if (record.Flags() >= 0xFFFFFFFDu) {
        return;
    }
    UnlinkTile(static_cast<int32_t>(index));
    const uint32_t owner = record.Flags() & 0xFu;
    if (owner != 0) {
        ClearOwnerBits(record.Position(), owner);
    }
    record.SetFlags(0xFFFFFFFFu);
    const uint32_t oldHead = GAME_VAR(uint32_t, kNextFreeTile);
    GAME_VAR(uint32_t, kNextFreeTile) = index;
    GAME_VAR(uint32_t, (kTileRecords + 4) + 20u * index) = 9;
    GAME_VAR(uint32_t, (kTileRecords + 8) + 20u * index) = oldHead;
    GAME_VAR(uint32_t, (kTileRecords + 4) + 20u * oldHead) = index;
    const int32_t count = GAME_VAR(int32_t, kUsedTileCount) - 1;
    GAME_VAR(int32_t, kUsedTileCount) = count;
    if (count < 0) {
        RebuildFreeList();
    }
    if (GAME_VAR(uint32_t, kTileCount) == index) {
        uint32_t top = index - 1u;
        while (TileRecord::At(top).Flags() == 0xFFFFFFFFu) {
            --top;
        }
        GAME_VAR(uint32_t, kTileCount) = top;
    }
}

void CC_CDECL S4R_CTiling_FreeRecord(uint32_t index)
{
    game::map::CTiling::FreeRecord(index);
    S4R_NO_TAIL_JUMP();
}

/* 0x51E6D0 (see the header) */
void game::map::CTiling::RelinkTiles()
{
    uint32_t *const cellWords = reinterpret_cast<uint32_t *>(0x0083DB2Cu);
    for (uint32_t k = 0; k < 0x1080u; ++k) {
        cellWords[k] = 0;
    }
    const int32_t count = GAME_VAR(int32_t, kTileCount);
    if (count < 10) {
        return;
    }
    for (int32_t i = 10; i <= count; ++i) {
        if (GAME_VAR(uint32_t, kTileRecords + 20u * static_cast<uint32_t>(i)) < 0xFFFFFFFDu) {
            LinkTile(i);
        }
    }
}

void CC_CDECL S4R_CTiling_RelinkTiles()
{
    game::map::CTiling::RelinkTiles();
    S4R_NO_TAIL_JUMP();
}

/* 0x51E570 (see the header) */
uint32_t game::map::CTiling::ReserveTiles(int32_t delta)
{
    const uint32_t old = GAME_VAR(uint32_t, kTileCount);
    GAME_VAR(int32_t, kUsedTileCount) += delta;
    GAME_VAR(uint32_t, kTileCount) = old + (uint32_t)delta;
    return old + 1;
}

uint32_t CC_CDECL S4R_CTiling_ReserveTiles(int32_t delta)
{
    const uint32_t r = game::map::CTiling::ReserveTiles(delta);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t game::map::CTiling::FindNeighbour(uint32_t pos, int32_t value, uint32_t index)
{
    const int32_t x = (int32_t)(pos & 0xFFFF);
    const int32_t y = (int32_t)pos >> 16;
    const uint16_t *grid = GAME_VAR(const uint16_t *, kTileIdGrids + 4 * index);
    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    if ((uint32_t)grid[y * width + x] == (uint32_t)value) {
        return pos;
    }
    const bool interior = (uint32_t)(y - 16) < (uint32_t)(width - 32) && (uint32_t)(x - 2) < (uint32_t)(width - 16);
    for (int i = 0; i < 720; ++i) {
        const int32_t dx = (int8_t)GAME_VAR(uint8_t, 0x005F8134 + 4 * i);
        const int32_t dy = (int8_t)GAME_VAR(uint8_t, 0x005F8135 + 4 * i);
        if (interior) {
            if ((uint32_t)grid[width * (y + dy) + (x + dx)] == (uint32_t)value) {
                return ((uint32_t)(y + dy) << 16) + (uint32_t)(x + dx);
            }
        } else if ((uint32_t)(y + dy) < (uint32_t)width && (uint32_t)(x + dx) < (uint32_t)width) {
            if ((uint32_t)grid[width * (y + dy) + (x + dx)] == (uint32_t)value) {
                return ((uint32_t)(y + dy) << 16) + (uint32_t)(x + dx);
            }
        }
    }
    return pos;
}

uint32_t CC_CDECL S4R_CTiling_FindNeighbour(uint32_t pos, int32_t value, uint32_t index)
{
    const uint32_t r = game::map::CTiling::FindNeighbour(pos, value, index);
    S4R_NO_TAIL_JUMP();
    return r;
}

void game::map::CTiling::BuildBlocks()
{
    game::map::CTiling::InitRecordsDefault();
    for (uint32_t i = 0; i < 9; ++i) {
        GAME_VAR(int32_t, kFlaggedTilesByOwner + 4u * i) = 0;
    }
    for (uint32_t i = 0; i < 0x420; ++i) {
        GAME_VAR(int32_t, 0x0086AD7Cu + 4u * i) = 0;
    }
    GAME_VAR(int32_t, kBlockEntryTotal) = 0;

    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    if (width > 0) {
        game::map::CTilingBlock *block = game::map::CTilingBlock::Instance();
        for (int32_t y = 0; y < width; y += 16) {
            const int32_t rowOffset = (y >> 4) << 6;
            for (int32_t x = 0; x < width; x += 16) {
                block->Build(x, y);
                game::map::CTilingBlock::LabelComponents();
                game::map::CTilingBlock::Publish(0);
                const int32_t n = GAME_VAR(int32_t, 0x008348C8u);
                GAME_VAR(int32_t, kBlockEntryTotal) += n;
                GAME_VAR(uint8_t, 0x0086ADBCu + static_cast<uint32_t>(rowOffset + (x >> 4))) += static_cast<uint8_t>(n >> 1);
                if (n != 0x100) {
                    block->BuildFlagged(x, y);
                    game::map::CTilingBlock::LabelComponents();
                    game::map::CTilingBlock::Publish(1);
                }
            }
        }
    }

    FlushPendingRecord();

    const int32_t cells = width * width;
    const uint16_t *ids = GAME_VAR(const uint16_t *, kTileIdGrids);
    for (int32_t i = 0; i < cells; ++i) {
        const uint32_t flags = GAME_VAR(uint32_t, kTileRecords + 20u * ids[i]);
        if (flags & 0x10000000u) {
            GAME_VAR(int32_t, kFlaggedTilesByOwner + 4u * (flags & 0xFu)) += 1;
        }
    }
}

void CC_CDECL S4R_CTiling_BuildBlocks()
{
    game::map::CTiling::BuildBlocks();
    S4R_NO_TAIL_JUMP();
}

void game::map::CTiling::FlushPendingRecord()
{
    if (GAME_VAR(uint32_t, 0x008F3E08u) == 0) {
        return;
    }
    const uint32_t count = GAME_VAR(uint32_t, kTileCount);
    if (count == GAME_VAR(uint32_t, kUsedTileCount) + 9u) {
        const uint32_t next = count + 1;
        GAME_VAR(uint32_t, kNextFreeTile) = next;
        GAME_VAR(int32_t, (kTileRecords + 4) + 20u * next) = 9;
        RelinkTiles();
    } else {
        RebuildFreeList();
        RelinkTiles();
    }
    GAME_VAR(uint32_t, 0x008F3E08u) = 0;
}

void CC_CDECL S4R_CTiling_FlushPendingRecord()
{
    game::map::CTiling::FlushPendingRecord();
    S4R_NO_TAIL_JUMP();
}

void game::map::CTiling::InitRecords(uint32_t tag)
{
    const auto word = [](uint32_t index, uint32_t offset) -> uint32_t & {
        return GAME_VAR(uint32_t, kTileRecords + 20u * index + offset);
    };
    word(0, 0x00) = 0x10u;
    word(0, 0x04) = 0;
    word(0, 0x08) = 0;
    word(0, 0x10) = tag;
    for (uint32_t k = 1; k <= 8; ++k) {
        word(k, 0x00) = (0x10u << k) | k;
        word(k, 0x04) = 0;
        word(k, 0x08) = 0;
        word(k, 0x10) = tag;
    }
    word(9, 0x10) = tag;
    GAME_VAR(uint32_t, 0x009A40F4u) = tag;
    word(9, 0x00) = 0xFFFFFFFDu;
    word(9, 0x04) = 0;
    word(0x7FFF, 0x08) = 0;
    word(0x7FFF, 0x00) = 0xFFFFFFFEu;
    for (uint32_t n = 10; n <= 0x7FFE; ++n) {
        word(n, 0x00) = 0xFFFFFFFFu;
        word(n, 0x04) = n - 1;
        word(n, 0x08) = n + 1;
    }
    GAME_VAR(uint32_t, kUsedTileCount) = 0;
    GAME_VAR(uint32_t, 0x008F3E04u) = 0;
    GAME_VAR(uint32_t, 0x0083DB28u) = 0;
    GAME_VAR(uint32_t, kNextFreeTile) = 10;
    GAME_VAR(uint32_t, 0x009041C4u) = 9;
    GAME_VAR(uint32_t, 0x009A40D8u) = 0x7FFFu;
    GAME_VAR(uint32_t, kLastFreeTile) = 0x7FFEu;
    GAME_VAR(uint32_t, kTileCount) = 9;
    GAME_VAR(uint32_t, 0x008F3E08u) = 1;
}

void CC_CDECL S4R_CTiling_InitRecords(uint32_t tag)
{
    game::map::CTiling::InitRecords(tag);
    S4R_NO_TAIL_JUMP();
}

void game::map::CTiling::InitRecordsDefault()
{
    InitRecords(0x00873E04u);
}

void CC_CDECL S4R_CTiling_InitRecordsDefault()
{
    game::map::CTiling::InitRecordsDefault();
    S4R_NO_TAIL_JUMP();
}

/* 0x520620 (thiscall, one unused argument, ret 4; vtable slot 20). The original's loops read the cells and the flag grid and
   write only stack slots: the value stored at esp+0x24 is never read, and no call or global store is made. Its eax at every
   exit is the width minus 2 (lea eax,[esi-2] at entry, reloaded before each loop test), so that is returned. */
int32_t game::map::CTiling::ProbeEdgeCells(int32_t unused)
{
    (void)unused;
    return GAME_VAR(int32_t, kGridWidth) - 2;
}

int32_t CC_THISCALL S4R_CTiling_ProbeEdgeCells(game::map::CTiling *self, int32_t unused)
{
    const int32_t result = self->ProbeEdgeCells(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5227C0 (stdcall, three arguments (pass, x, y), ret 0xC; the callers ExcludeCellRing and SetCellBit9 are void, so eax is
 * not read). The cell's tile word in the grid of pass is taken; when it is 10 .. 0x7FFE (word - 10 at most 0x7FF4, unsigned)
 * the cell leaves the tile. The owner (low nibble of the tile's flags) is read BEFORE GatherNeighbourhood, as the original does.
 * Then GatherNeighbourhood(pass, x, y), ScanRecordList(tile, owner), the cell word takes the owner (not 0), and the tile's cell
 * count (bits 13..21) drops by one, clamped to 0..0x100. For a non-zero owner the eco sector of the tile loses a cell (when it
 * has one) and the eco manager's routine 0x4A09E0 runs (cell, eco, 0). Then, when the scan count is 0, ReleaseCurrentSector
 * (0x5221B0) and TileRecord::Release(tile) run, else AdjustCurrentRecordPos. When the record count is 3 or more:
 * UnlinkRecordsFromCurrent, SplitRecordRuns (0x521D60) and, for a non-zero owner, SplitOwnerEcoSectors(owner).
 * The EH frame: none. */
void game::map::CTiling::CellLeavesTile(uint32_t pass, int32_t x, int32_t y)
{
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    const uint32_t cell = width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const uint32_t tile = GAME_VAR(uint16_t *, kTileIdGrids + 4u * static_cast<uintptr_t>(pass))[cell];
    if (tile - 10u > 0x7FF4u)
        return;
    const uint32_t owner = TileRecord::At(tile).OwningPlayer();
    GatherNeighbourhood(pass, x, y);
    ScanRecordList(tile, owner);
    GAME_VAR(uint16_t *, kTileIdGrids + 4u * static_cast<uintptr_t>(pass))[cell] = static_cast<uint16_t>(owner);

    /* the flags are read again after the calls; the cell count drops by one */
    TileRecord &record = TileRecord::At(tile);
    uint32_t flags = record.Flags();
    int32_t cellCount = static_cast<int32_t>((flags >> 13) & 0x1FFu) - 1;
    if (cellCount < 0)
        cellCount = 0;
    else if (cellCount > 0x100)
        cellCount = 0x100;
    flags = (flags & 0xFFC01FFFu) | (static_cast<uint32_t>(cellCount) << 13);
    record.SetFlags(flags);

    if (owner != 0) {
        const uint32_t eco = record.EcoSector();
        if (eco != 0)
            GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(eco)) -= 1;
        ((void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004A09E0)(&game::ecosector::CEcoSectorManager::Instance(), cell, eco, 0u);
    }

    if (GAME_VAR(uint32_t, kScanMatches) == 0) {
        ReleaseCurrentSector();
        TileRecord::Release(tile); /* 0x51F270, rebuilt */
    } else {
        AdjustCurrentRecordPos();
    }

    if (static_cast<int32_t>(GAME_VAR(uint32_t, kRecordCount)) >= 3) {
        UnlinkRecordsFromCurrent();
        SplitRecordRuns();
        if (owner != 0)
            SplitOwnerEcoSectors(owner);
    }
}

void CC_STDCALL S4R_CTiling_CellLeavesTile(uint32_t pass, int32_t x, int32_t y)
{
    game::map::CTiling::CellLeavesTile(pass, x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x5226C0 (thiscall, two arguments (x, y), ret 8; vtable slot 3). The helper 0x5227C0 is CellLeavesTile (stdcall). */
void game::map::CTiling::ExcludeCellRing(int32_t x, int32_t y)
{
    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    const uint32_t span = static_cast<uint32_t>(width - 4);
    if (!(static_cast<uint32_t>(x - 2) < span && static_cast<uint32_t>(y - 2) < span))
        return;
    uint8_t *const flags = GAME_VAR(uint8_t *, kCellFlags);
    const int32_t index = width * y + x;
    if (flags[index] & 1)
        return;
    flags[index] |= 1;
    CellLeavesTile(0u, x, y);
    for (uint32_t k = 0; k < 19; ++k) {
        const int32_t dx = GAME_VAR(int8_t, 0x0066E6EC + 4 * k);
        const int32_t dy = GAME_VAR(int8_t, 0x0066E6ED + 4 * k);
        CellLeavesTile(1u, x + dx, y + dy);
    }
    UpdateEdgeFlagsAround(x, y);
}

void CC_THISCALL S4R_CTiling_ExcludeCellRing(game::map::CTiling *self, int32_t x, int32_t y)
{
    self->ExcludeCellRing(x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x522750 (thiscall, two arguments (x, y), ret 8; vtable slot 4). The ship word table 0xA094C8 is a pointer to uint16 words. */
void game::map::CTiling::SetCellBit9(int32_t x, int32_t y)
{
    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    const uint32_t span = static_cast<uint32_t>(width - 4);
    if (!(static_cast<uint32_t>(x - 2) < span && static_cast<uint32_t>(y - 2) < span))
        return;
    uint16_t *const words = game::map::Landscape::Get().ShipWords();
    const int32_t index = width * y + x;
    uint16_t word = words[index];
    if ((word & 0xC300u) != 0xC000u)
        return;
    word = static_cast<uint16_t>(word | 0x0200u);
    words[index] = word;
    CellLeavesTile(0u, x, y);
}

void CC_THISCALL S4R_CTiling_SetCellBit9(game::map::CTiling *self, int32_t x, int32_t y)
{
    self->SetCellBit9(x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x522A40 (stdcall, three arguments (pass, x, y), ret 0xC; the callers ClearExcludedCellRing and ClearCellBit9 are void, so
 * eax is not read; the original's last eax values are not reproduced). When the cell's tile word is below 10 (unsigned), the
 * probe GatherNeighbourhood(pass, x, y) runs, then the packed flags of a new tile go to PlaceFlaggedTile. For pass 0 they are
 * ((((table 0x681CF8[kind] << 9) | (y & 0x10)) << 1) | (x & 0x10)) << 18 | (0x10 << tile) | tile, kind = byte +1 of the cell's
 * record; for pass 1 they are ((((y & 0x10) | 0x100) << 1) | (x & 0x10)) << 18. The flags are not read from the record.
 * Then, when the pending flag 0x9040D4 is set: AssignPendingSector (0x522490) runs and a tile word of 0 returns;
 * otherwise PendingEcoSectorForOwner(tile). Without the pending flag, a tile word other than 0 gives the pending record's eco
 * sector a cell and runs 0x4A09E0 (cell, 0, eco), then MergePendingRecord runs.
 * The EH frame: none. */
void game::map::CTiling::CellTakesFlaggedTile(uint32_t pass, int32_t x, int32_t y)
{
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    const uint32_t cell = width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const uint32_t tile = GAME_VAR(uint16_t *, kTileIdGrids + 4u * static_cast<uintptr_t>(pass))[cell];
    if (tile >= 10u)
        return;
    GatherNeighbourhood(pass, x, y);
    uint32_t flags;
    if (pass == 0) {
        const uint32_t kind = GAME_VAR(const uint8_t *, kCellRecords)[4u * cell + 1u];
        const uint32_t t = GAME_VAR(uint8_t, 0x00681CF8u + kind);
        flags = (((((t << 9) | (static_cast<uint32_t>(y) & 0x10u)) << 1) | (static_cast<uint32_t>(x) & 0x10u)) << 18)
              | (0x10u << tile) | tile;
    } else {
        flags = (((((static_cast<uint32_t>(y) & 0x10u) | 0x100u) << 1) | (static_cast<uint32_t>(x) & 0x10u)) << 18);
    }
    PlaceFlaggedTile(flags);

    if (GAME_VAR(uint32_t, kPendingFlag) != 0) {
        AssignPendingSector();
        if (tile == 0)
            return;
        PendingEcoSectorForOwner(tile);
        return;
    }
    if (tile != 0) {
        const uint32_t eco = TileRecord::At(GAME_VAR(uint32_t, kPendingRecord)).EcoSector();
        if (eco != 0)
            GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(eco)) += 1;
        ((void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004A09E0)(&game::ecosector::CEcoSectorManager::Instance(), cell, 0u, eco);
    }
    MergePendingRecord();
}

void CC_STDCALL S4R_CTiling_CellTakesFlaggedTile(uint32_t pass, int32_t x, int32_t y)
{
    game::map::CTiling::CellTakesFlaggedTile(pass, x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x5228D0 (thiscall, two arguments (x, y), ret 8; vtable slot 5). The helper 0x522A40 is CellTakesFlaggedTile (stdcall). */
void game::map::CTiling::ClearExcludedCellRing(int32_t x, int32_t y)
{
    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    const uint32_t span = static_cast<uint32_t>(width - 4);
    if (!(static_cast<uint32_t>(x - 2) < span && static_cast<uint32_t>(y - 2) < span))
        return;
    const int32_t index = width * y + x;
    const uint8_t *const cells = GAME_VAR(const uint8_t *, kCellRecords);
    if (cells[4 * index + 1] <= 8)
        return;
    uint8_t *const flags = GAME_VAR(uint8_t *, kCellFlags);
    if (!(flags[index] & 1))
        return;
    flags[index] = static_cast<uint8_t>(flags[index] & 0xFE);
    CellTakesFlaggedTile(0u, x, y);
    for (uint32_t k = 0; k < 19; ++k) {
        const int32_t dx = GAME_VAR(int8_t, 0x0066E6EC + 4 * k);
        const int32_t dy = GAME_VAR(int8_t, 0x0066E6ED + 4 * k);
        bool blocked = false;
        for (uint32_t m = 0; m < 19 && !blocked; ++m) {
            const int32_t dxm = GAME_VAR(int8_t, 0x0066E6EC + 4 * m);
            const int32_t dym = GAME_VAR(int8_t, 0x0066E6ED + 4 * m);
            const uint8_t *const grid = GAME_VAR(const uint8_t *, kCellFlags);
            if (grid[width * (y + dy + dym) + (x + dx) + dxm] & 1)
                blocked = true;
        }
        if (!blocked)
            CellTakesFlaggedTile(1u, x + dx, y + dy);
    }
    UpdateEdgeFlagsAround(x, y);
}

void CC_THISCALL S4R_CTiling_ClearExcludedCellRing(game::map::CTiling *self, int32_t x, int32_t y)
{
    self->ClearExcludedCellRing(x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x5229C0 (thiscall, two arguments (x, y), ret 8; vtable slot 6). */
void game::map::CTiling::ClearCellBit9(int32_t x, int32_t y)
{
    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    const uint32_t span = static_cast<uint32_t>(width - 4);
    if (!(static_cast<uint32_t>(x - 2) < span && static_cast<uint32_t>(y - 2) < span))
        return;
    uint16_t *const words = game::map::Landscape::Get().ShipWords();
    const int32_t index = width * y + x;
    uint16_t word = words[index];
    if (word < 0xC000u)
        return;
    if (!(word & 0x0200u))
        return;
    word = static_cast<uint16_t>(word & 0xFDFFu);
    words[index] = word;
    if ((words[index] & 0xCB00u) == 0xC000u)
        CellTakesFlaggedTile(0u, x, y);
}

void CC_THISCALL S4R_CTiling_ClearCellBit9(game::map::CTiling *self, int32_t x, int32_t y)
{
    self->ClearCellBit9(x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x523180 (thiscall, one unused argument, ret 4; vtable slot 19). The globals are read before the ResetTables call, as the
   original does; Init (slot 0) gets them back with the sector flag 1 and is called through the vtable. */
void game::map::CTiling::ReinitFromGlobals(int32_t unused)
{
    (void)unused;
    ResetOwnerGrid();
    void *const extra = GAME_VAR(void *, kCellExtra);
    void *const table124 = GAME_VAR(void *, kTileIdGrids);
    void *const table128 = GAME_VAR(void *, kTileIdGrids + 4);
    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    void *const cells = GAME_VAR(void *, kCellRecords);
    void *const flags = GAME_VAR(void *, kCellFlags);
    typedef void(CC_THISCALL * ResetFn)(game::map::CTiling *);
    reinterpret_cast<ResetFn>(VFUNC(this, 1))(this);
    typedef void(CC_THISCALL * InitFn)(game::map::CTiling *, int32_t, void *, void *, void *, void *, void *, uint32_t);
    reinterpret_cast<InitFn>(VFUNC(this, 0))(this, width, cells, flags, table124, table128, extra, 1u);
}

void CC_THISCALL S4R_CTiling_ReinitFromGlobals(game::map::CTiling *self, int32_t unused)
{
    self->ReinitFromGlobals(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x522B40 (thiscall, three stack arguments (x, y, owner); ret 0xC; vtable slot 7). The listing is followed in order:
 *   cell = W * y + x; tile = the tile word of the cell (0x9A4124); its record's low word of +4 is the old sector, its owner nibble the
 *   old owner. Equal owner: return. The counters at 0x9A4100 move: old owner -1, owner +1.
 *   Excluded cell (0x9A4140 bit 0): kind = cell byte +1; kind 8 or less: return. Otherwise the tile word = owner, UpdateEdgeFlagsAround,
 *   the fog's slot 7 (CFogging::Stamp, thiscall, x y owner) and return.
 *   Other cells: packed = ((((0x681CF8[kind] << 9) | (y & 0x10)) << 1 | (x & 0x10)) << 18) | (0x10 << owner) | owner;
 *   0x521910(0, x, y); 0x5219B0(tile, old owner); the tile word = 0; the record's cell count (bits 13..21) drops by one, floored at 0
 *   and capped at 0x100; eco sector (high word of +4) != 0: its cell count at 0x8F3E0C drops by one and 0x4A09E0 (ecx = the eco
 *   manager; cell, eco, 0) runs; 0x904098 == 0: 0x522260 and TileRecord::Release(tile), else 0x521B60; 0x904068 >= 3 (signed):
 *   0x522500 and, for a non-zero old owner, 0x521BA0(old owner); 0x5222C0(packed); 0x9040D4 != 0: record 0x90409C takes the old sector
 *   as its low word of +4 and 0x5223B0(owner); else owner != 0: the eco sector of record 0x90409C gets +1 when set and 0x4A09E0 (cell,
 *   0, eco) runs; then 0x522010.
 *   Then UpdateEdgeFlagsAround, 0x5232F0(x, y) and the fog's slot 7 (x, y, owner).
 * The EH frame: none. The ecx of the caller is overwritten before any use, so it is not read here. */
void game::map::CTiling::ChangeCellOwner(int32_t x, int32_t y, uint32_t owner)
{
    const uint32_t cell = static_cast<uint32_t>(GAME_VAR(int32_t, kGridWidth)) * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const uint16_t tile = GAME_VAR(uint16_t *, kTileIdGrids)[cell];
    TileRecord &record = TileRecord::At(tile);
    /* read before any call, as the original does: the low word of +4 (sector) and the owner (low nibble of the flags) */
    const uint32_t oldSector = record.Sector();
    const uint32_t oldOwner = record.OwningPlayer();
    if (oldOwner == owner)
        return;
    GAME_VAR(uint32_t, kFlaggedTilesByOwner + 4u * static_cast<uintptr_t>(oldOwner)) -= 1;
    GAME_VAR(uint32_t, kFlaggedTilesByOwner + 4u * static_cast<uintptr_t>(owner)) += 1;

    const uint8_t kind = GAME_VAR(const uint8_t *, kCellRecords)[4 * cell + 1];
    if ((GAME_VAR(uint8_t *, kCellFlags)[cell] & 1) != 0) {
        if (kind <= 8)
            return;
        GAME_VAR(uint16_t *, kTileIdGrids)[cell] = static_cast<uint16_t>(owner);
        UpdateEdgeFlagsAround(x, y);
        game::map::CFogging *const fog = game::map::CFogging::Current();
        typedef void(CC_THISCALL * StampFn)(game::map::CFogging *, int32_t, int32_t, uint32_t);
        reinterpret_cast<StampFn>(VFUNC(fog, 7))(fog, x, y, owner);
        return;
    }

    /* the packed flags of the new tile (the original's esi; the kind table at 0x681CF8, byte per kind) */
    const uint32_t t = GAME_VAR(uint8_t, 0x00681CF8u + kind);
    uint32_t packed = (((t << 9) | (static_cast<uint32_t>(y) & 0x10u)) << 1) | (static_cast<uint32_t>(x) & 0x10u);
    packed = (packed << 18) | (0x10u << (owner & 31u)) | owner;

    /* 0x521910 is GatherNeighbourhood (pass 0, x, y); 0x5219B0 is ScanRecordList (the tile and the old owner) */
    GatherNeighbourhood(0u, x, y);
    ScanRecordList(tile, oldOwner);
    GAME_VAR(uint16_t *, kTileIdGrids)[cell] = 0;

    /* the record's cell count (bits 13 to 21) drops by one; read after the calls, as the original does */
    uint32_t flags = record.Flags();
    int32_t cellCount = static_cast<int32_t>((flags >> 13) & 0x1FFu) - 1;
    if (cellCount < 0)
        cellCount = 0;
    else if (cellCount > 0x100)
        cellCount = 0x100;
    flags = (flags & 0xFFC01FFFu) | (static_cast<uint32_t>(cellCount) << 13);
    record.SetFlags(flags);

    /* the eco sector (high word of +4): its cell count drops and the eco manager's routine runs; 0x4A09E0 is thiscall with the
       manager at 0x779890 (ecx), three stack arguments and ret 0xC */
    const uint32_t eco = record.EcoSector();
    if (eco != 0) {
        GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(eco)) -= 1;
        ((void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004A09E0)(&game::ecosector::CEcoSectorManager::Instance(), cell, eco, 0u);
    }

    if (GAME_VAR(uint32_t, 0x00904098) == 0) {
        ReleaseEcoSectorIfUnused();
        TileRecord::Release(tile); /* 0x51F270, rebuilt */
    } else {
        AdjustCurrentRecordPos();
    }

    if (static_cast<int32_t>(GAME_VAR(uint32_t, 0x00904068)) >= 3) {
        UnlinkRecordsFromCurrent();
        if (oldOwner != 0)
            SplitOwnerEcoSectors(oldOwner);
    }
    PlaceFlaggedTile(packed);

    if (GAME_VAR(uint32_t, 0x009040D4) != 0) {
        const uint32_t newTile = GAME_VAR(uint32_t, 0x0090409C);
        /* the low word of +4 of the new record (16-bit store, the eco word stays) takes the old sector */
        GAME_VAR(uint16_t, 0x009040FCu + 20u * static_cast<uintptr_t>(newTile)) = static_cast<uint16_t>(oldSector);
        PendingEcoSectorForOwner(owner);
    } else {
        if (owner != 0) {
            const uint32_t newEco = TileRecord::At(GAME_VAR(uint32_t, 0x0090409C)).EcoSector();
            if (newEco != 0)
                GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(newEco)) += 1;
            ((void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004A09E0)(&game::ecosector::CEcoSectorManager::Instance(), cell, 0u, newEco);
        }
        MergePendingRecord();
    }

    UpdateEdgeFlagsAround(x, y);
    FillEnclosedArea(x, y);
    game::map::CFogging *const fog = game::map::CFogging::Current();
    typedef void(CC_THISCALL * StampFn)(game::map::CFogging *, int32_t, int32_t, uint32_t);
    reinterpret_cast<StampFn>(VFUNC(fog, 7))(fog, x, y, owner);
}

void CC_THISCALL S4R_CTiling_ChangeCellOwner(game::map::CTiling *self, int32_t x, int32_t y, uint32_t owner)
{
    self->ChangeCellOwner(x, y, owner);
    S4R_NO_TAIL_JUMP();
}

/* 0x521BA0 (cdecl, one stack argument: the owner; plain ret; eax is not read: its callers CellLeavesTile and ChangeCellOwner
 * ignore it, the call at 0x522CF0 is followed by add esp, 4 and a call). The frame of the original is 0x4C bytes plus four pushes;
 * it is kept as one array f, f[k] = [esp + 4k] after the pushes, because the original's areas overlap (the result slots f[11 + i],
 * the seed list f[11 + k] and the sums f[5 + k] alias, and the unique list f[16 + m] overlaps the results). Stage 1 (0x521BCC) walks the
 * record list 0 .. count: a record of the owner takes the id of its run (esi, -1 when none; a run keeps the id); a new run first
 * searches the earlier list entries t = i - 2 down to 0 for the same record and takes f[11 + t], else gets the next id and joins the
 * unique list (1-based at f[17]). Stage 2 floods (FloodEcoSectorCells) the first unique record and every later unique record with the
 * same eco sector that is not yet visited. When there is an extra seed, the largest sum (first one wins, signed compare) keeps its
 * eco sector (its seed is set to 0), and every other seed gets a new eco sector from 0x4A09C0 (AddSector, thiscall, one argument, ecx
 * the manager), with its cell count set to 0, MoveEcoSectorTiles(seed, new) and CEcoSectorManager::InheritSplitSector (0x4A0D70, the old eco
 * sector, the new one). The EH frame: none. */
void game::map::CTiling::SplitOwnerEcoSectors(uint32_t owner)
{
    uint32_t f[0x100];
    if (GAME_VAR(int32_t, kRecordCount) < 0)
        return;
    int32_t id = -1;
    int32_t esi = -1;
    uint32_t uniqueIndex = 16;
    for (int32_t i = 0; i <= GAME_VAR(int32_t, kRecordCount); ++i) {
        const uint32_t r = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i));
        if (TileRecord::At(r).OwningPlayer() != owner) {
            esi = -1;
        } else if (esi < 0) {
            for (int32_t t = i - 2; t >= 0; --t) {
                if (GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(t)) == r) {
                    esi = static_cast<int32_t>(f[11 + t]);
                    break;
                }
            }
            if (esi < 0) {
                id += 1;
                uniqueIndex += 1;
                f[uniqueIndex] = r;
                esi = id;
            }
        }
        f[11 + i] = static_cast<uint32_t>(esi);
    }
    if (id <= 0)
        return;

    __builtin_memset(reinterpret_cast<void *>(static_cast<uintptr_t>(kVisitBits)), 0, 0x400u * 4u);
    f[11] = f[17];
    const uint32_t ecoOfFirst = TileRecord::At(f[17]).EcoSector();
    f[5] = FloodEcoSectorCells(f[17]);

    int32_t extra = 0;
    for (int32_t j = 1; j <= id; ++j) {
        const uint32_t r = f[17 + j];
        if (TileRecord::At(r).EcoSector() != ecoOfFirst)
            continue;
        const uint32_t bit = 1u << (r & 31u);
        if ((GAME_VAR(uint32_t, kVisitBits + 4u * static_cast<uintptr_t>(r >> 5)) & bit) != 0)
            continue;
        extra += 1;
        f[11 + extra] = r;
        f[5 + extra] = FloodEcoSectorCells(r);
    }
    if (extra <= 0)
        return;

    __builtin_memset(reinterpret_cast<void *>(static_cast<uintptr_t>(kVisitBits)), 0, 0x400u * 4u);
    int32_t best = static_cast<int32_t>(f[5]);
    int32_t argmax = 0;
    for (int32_t m = 1; m <= extra; ++m) {
        if (best < static_cast<int32_t>(f[5 + m])) {
            best = static_cast<int32_t>(f[5 + m]);
            argmax = m;
        }
    }
    f[11 + argmax] = 0;

    for (int32_t s = 0; s <= extra; ++s) {
        const int32_t seed = static_cast<int32_t>(f[11 + s]);
        if (seed <= 0)
            continue;
        const uint32_t newEco = static_cast<uint32_t>(S4R_CEcoSectorManager_AddSectorWrap(
            &game::ecosector::CEcoSectorManager::Instance(), static_cast<int>(owner)));
        GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(newEco)) = 0;
        MoveEcoSectorTiles(static_cast<uint32_t>(seed), newEco);
        game::ecosector::CEcoSectorManager::InheritSplitSector(static_cast<int>(ecoOfFirst), static_cast<int>(newEco));
    }
}

void CC_CDECL S4R_CTiling_SplitOwnerEcoSectors(uint32_t owner)
{
    game::map::CTiling::SplitOwnerEcoSectors(owner);
    S4R_NO_TAIL_JUMP();
}

/* 0x51F190 (cdecl, three stack arguments: index, value, replacement; plain ret; name a guess). The argument order is the original's:
   the index is the first argument (esi), the value the second (ecx) and the replacement the third (edi). The link list is the pointer
   at +0x10 of the record of the index. ReplaceEntry (0x51ED30) takes the replacement as a word; when it does not replace an entry,
   AddWord (0x51F100) runs with (index, replacement). The eax left at the ret is not read by the caller. The EH frame: none. */
void game::map::CTiling::ReplaceOrAddLinkWord(uint32_t index, uint32_t value, uint32_t replacement)
{
    uint8_t *const list = GAME_VAR(uint8_t *, kTileRecords + 20u * index + 0x10);
    if (!TileLinks::ReplaceEntry(list, value, static_cast<uint16_t>(replacement)))
        TileLinks::AddWord(index, replacement);
}

void CC_CDECL S4R_CTiling_ReplaceOrAddLinkWord(uint32_t index, uint32_t value, uint32_t replacement)
{
    game::map::CTiling::ReplaceOrAddLinkWord(index, value, replacement);
    S4R_NO_TAIL_JUMP();
}

/* 0x521A30 (cdecl, three stack arguments: flags, index, flag; plain ret; eax = flags at the ret; name a guess). The flags go to
 * 0x904070, the index to 0x90409C (the pending record) and flag & 0xFF to 0x9040D4, each as a dword. The original's callers overwrite
 * eax before they return (0x5222C0 ends with mov eax, ecx), so the result is never read; it is returned anyway. */
uint32_t game::map::CTiling::SetPendingRecord(uint32_t flags, uint32_t index, uint32_t flag)
{
    GAME_VAR(uint32_t, kPendingFlags) = flags;
    GAME_VAR(uint32_t, kPendingRecord) = index;
    GAME_VAR(uint32_t, kPendingFlag) = flag & 0xFFu;
    return flags;
}

uint32_t CC_CDECL S4R_CTiling_SetPendingRecord(uint32_t flags, uint32_t index, uint32_t flag)
{
    const uint32_t r = game::map::CTiling::SetPendingRecord(flags, index, flag);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x5222C0 (cdecl, one stack argument: the flags; plain ret; name a guess). The record list (count at 0x904068, entries at 0x904078,
   count + 1 of them, read while the count is not below zero) is searched for the first record whose flags, without the cell count
   bits (mask 0xFFC01FFF), equal the argument. The probe's pass (0x904064) and cell (0x904094) select the grid word that takes the
   tile index. When a record was found and its index is not 0, the word takes that index and 0x521A30 (flags, index, 0) runs. Otherwise
   CreateTile (0x51E880) makes a tile of the flags at the probe position (0x9040B8), the word takes it, CreateTileLinks (0x520C60) runs
   and 0x521A30 (flags, new index, 1) runs. Both paths then add one to the record's cell count (flag bits 13..21, at most 0x100). The original does not pop the arguments of CreateTile and CreateTileLinks before the call
   to 0x521A30; it pops them all with its own add esp, 0x18, which has the same effect as the calls made here. The eax left at the
   ret is not read by the callers. The EH frame: none. */
void game::map::CTiling::PlaceFlaggedTile(uint32_t flags)
{
    const int32_t count = GAME_VAR(int32_t, kRecordCount);
    bool found = false;
    uint32_t index = 0;
    for (int32_t k = 0; k <= count; ++k) {
        const uint32_t candidate = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(k));
        if ((GAME_VAR(uint32_t, kTileRecords + 20u * candidate) & 0xFFC01FFFu) == flags) {
            found = true;
            index = candidate;
            break;
        }
    }
    if (found && index != 0) {
        const uint32_t pass = GAME_VAR(uint32_t, kProbeIndex);
        const uint32_t cell = GAME_VAR(uint32_t, kProbeCell);
        GAME_VAR(uint16_t *, kTileIdGrids + 4u * static_cast<uintptr_t>(pass))[cell] = static_cast<uint16_t>(index);
        SetPendingRecord(flags, index, 0u);
    } else {
        index = CreateTile(flags, MapPosition(static_cast<int>(GAME_VAR(uint32_t, kProbePos))));
        const uint32_t pass = GAME_VAR(uint32_t, kProbeIndex);
        const uint32_t cell = GAME_VAR(uint32_t, kProbeCell);
        GAME_VAR(uint16_t *, kTileIdGrids + 4u * static_cast<uintptr_t>(pass))[cell] = static_cast<uint16_t>(index);
        CreateTileLinks(index);
        SetPendingRecord(flags, index, 1u);
    }
    /* both paths: one more cell for the record, in flag bits 13..21, at most 0x100 */
    uint32_t &recordFlags = GAME_VAR(uint32_t, kTileRecords + 20u * index);
    uint32_t cells = ((recordFlags >> 13) & 0x1FFu) + 1u;
    if (cells > 0x100u)
        cells = 0x100u;
    recordFlags = (recordFlags & 0xFFC01FFFu) | (cells << 13);
}

void CC_CDECL S4R_CTiling_PlaceFlaggedTile(uint32_t flags)
{
    game::map::CTiling::PlaceFlaggedTile(flags);
    S4R_NO_TAIL_JUMP();
}

/* 0x5223B0 (cdecl, one stack argument: the owner; plain ret; name a guess). Owner 0 does nothing. The record list is searched for the
   first record whose owner (low nibble of the flags) is the argument. When that record has an eco sector (its word at +6), the pending
   record (0x90409C) takes it, the sector's cell count (0x8F3E0C) rises by one, and the eco manager's routine 0x4A09E0 (thiscall, the
   probe cell, 0, the eco sector) runs, then 0x521FB0 (cdecl, the owner, the eco sector). Otherwise the eco manager adds a sector for the
   owner (0x4A09C0, thiscall, one argument; the id comes back in eax), the id's cell count is set to 0 and the pending record takes the
   id, the count rises by one when the id is not 0, and 0x4A09E0 (the probe cell, 0, the id) runs. The pending record is read before
   the count store, as the original does. The eax left at the ret is not read by the callers. The EH frame: none. */
void game::map::CTiling::PendingEcoSectorForOwner(uint32_t owner)
{
    if (owner == 0)
        return;
    const int32_t count = GAME_VAR(int32_t, kRecordCount);
    bool found = false;
    uint32_t record = 0;
    for (int32_t k = 0; k <= count; ++k) {
        const uint32_t candidate = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(k));
        if ((GAME_VAR(uint32_t, kTileRecords + 20u * candidate) & 0xFu) == owner) {
            found = true;
            record = candidate;
            break;
        }
    }
    const uint32_t foundEco = found ? static_cast<uint32_t>(GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * record)) : 0u;
    if (foundEco != 0) {
        const uint32_t pending = GAME_VAR(uint32_t, kPendingRecord);
        GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * static_cast<uintptr_t>(pending)) = static_cast<uint16_t>(foundEco);
        GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(foundEco)) += 1;
        const uint32_t cell = GAME_VAR(uint32_t, kProbeCell);
        ((void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004A09E0)(&game::ecosector::CEcoSectorManager::Instance(), cell, 0u, foundEco);
        MergeOwnerEcoSectors(owner, foundEco);
        return;
    }
    const uint32_t id = static_cast<uint32_t>(S4R_CEcoSectorManager_AddSectorWrap(&game::ecosector::CEcoSectorManager::Instance(), static_cast<int>(owner)));
    const uint32_t pending = GAME_VAR(uint32_t, kPendingRecord);
    GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(id)) = 0;
    GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * static_cast<uintptr_t>(pending)) = static_cast<uint16_t>(id);
    if (id != 0)
        GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(id)) += 1;
    const uint32_t cell = GAME_VAR(uint32_t, kProbeCell);
    ((void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004A09E0)(&game::ecosector::CEcoSectorManager::Instance(), cell, 0u, id);
}

void CC_CDECL S4R_CTiling_PendingEcoSectorForOwner(uint32_t owner)
{
    game::map::CTiling::PendingEcoSectorForOwner(owner);
    S4R_NO_TAIL_JUMP();
}

/* 0x521FB0 (cdecl, two stack arguments: owner, ecoSector; plain ret; eax result; name a guess). The original keeps the pending index
 * in a register: it is read once on entry. The loop runs for k = 0 .. count (signed), the count re-read after each entry. An entry
 * whose owner (low nibble of its flags) is the argument and whose eco sector (high word of +4) is not eax goes to MergeEcoSectors
 * (pending, entry). eax is the argument at first and the surviving eco sector of the last merge afterwards, so later entries are
 * compared with the survivor. A negative count is returned as the eax value.
 * The eax left at the ret is returned here. The rebuilt PendingEcoSectorForOwner is void and drops it, while the original passes it on
 * (0x5223B0 returns straight after the call, and 0x522A40 returns it to its callers). Those callers were checked: the calls at
 * 0x522932 and 0x522988 overwrite eax, and 0x522A2D passes it out of the virtual 0x5229C0, whose early exits leave a map index in
 * eax, so no caller of that slot can depend on the value. No EH frame. */
uint32_t game::map::CTiling::MergeOwnerEcoSectors(uint32_t owner, uint32_t ecoSector)
{
    const uint32_t pending = GAME_VAR(uint32_t, kPendingRecord);
    const int32_t initialCount = GAME_VAR(int32_t, kRecordCount);
    if (initialCount < 0)
        return static_cast<uint32_t>(initialCount);
    uint32_t eax = ecoSector;
    for (int32_t k = 0; k <= GAME_VAR(int32_t, kRecordCount); ++k) {
        const uint32_t entry = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(k));
        const TileRecord &record = TileRecord::At(entry);
        if (record.OwningPlayer() == owner && record.EcoSector() != eax)
            eax = MergeEcoSectors(pending, entry);
    }
    return eax;
}

uint32_t CC_CDECL S4R_CTiling_MergeOwnerEcoSectors(uint32_t owner, uint32_t ecoSector)
{
    const uint32_t r = game::map::CTiling::MergeOwnerEcoSectors(owner, ecoSector);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x521330 (cdecl, one stack argument: the seed tile; eax = the sum of cell counts; plain ret; name a guess). The original's frame is
 * 0x2000c bytes: the queue is a local array of 0x8000 entries, the seed is queue[0] (no bound check, as in the original). The seed's
 * eco sector and cell count are read first. A dequeued tile whose bit in kVisitBits is set is skipped; otherwise the bit is set and
 * each linked tile (count byte at +0 of the list at record +0x10, words from +4) with the seed's eco sector is queued without a visit
 * test and adds its cell count. The bits are not cleared here (the original's caller 0x521BA0 clears them). */
uint32_t game::map::CTiling::FloodEcoSectorCells(uint32_t seed)
{
    uint32_t queue[0x8000];
    uint32_t head = 0;
    uint32_t tail = 1;
    queue[0] = seed;
    const uint32_t seedEco = TileRecord::At(seed).EcoSector();
    uint32_t cells = TileRecord::At(seed).CellCount();
    while (head != tail) {
        const uint32_t tile = queue[head];
        head += 1;
        uint32_t &visitWord = GAME_VAR(uint32_t, kVisitBits + 4u * static_cast<uintptr_t>(tile >> 5));
        const uint32_t bit = 1u << (tile & 31u);
        if ((visitWord & bit) != 0)
            continue;
        visitWord |= bit;
        const uint8_t *const links = reinterpret_cast<const uint8_t *>(TileRecord::At(tile).Words());
        const uint32_t count = links[0];
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t linked = *reinterpret_cast<const uint16_t *>(links + 4 + 2 * i);
            const TileRecord &record = TileRecord::At(linked);
            if (record.EcoSector() == seedEco) {
                queue[tail] = linked;
                cells += record.CellCount();
                tail += 1;
            }
        }
    }
    return cells;
}

/* 0x521030 (cdecl, one stack argument: the seed record; ret 0): a flood over the link lists from the seed. The seed's flags masked
 * with 0x3C000000 are its class; a linked record joins the queue when its flags share a bit of the class (no sector test here).
 * A dequeued record whose bit in kVisitBits is set is skipped; otherwise the bit is set and its linked records are queued. The
 * queue holds 0x8000 entries and has no bound check, as the original. */
void game::map::CTiling::FloodFlagClass(uint32_t seed)
{
    static const uint32_t kClassMask = 0x3C000000u;
    uint32_t queue[0x8000];
    uint32_t head = 0;
    uint32_t tail = 1;
    queue[0] = seed;
    const uint32_t classBits = TileRecord::At(seed).Flags() & kClassMask;
    while (head != tail) {
        const uint32_t tile = queue[head];
        head += 1;
        uint32_t &visitWord = GAME_VAR(uint32_t, kVisitBits + 4u * static_cast<uintptr_t>(tile >> 5));
        const uint32_t bit = 1u << (tile & 31u);
        if ((visitWord & bit) != 0)
            continue;
        visitWord |= bit;
        const uint8_t *const links = reinterpret_cast<const uint8_t *>(TileRecord::At(tile).Words());
        const uint32_t count = links[0];
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t linked = *reinterpret_cast<const uint16_t *>(links + 4 + 2 * i);
            if ((TileRecord::At(linked).Flags() & classBits) != 0) {
                queue[tail] = linked;
                tail += 1;
            }
        }
    }
}

/* 0x521030 hook (cdecl, one stack argument; ret 0) */
void CC_CDECL S4R_CTiling_FloodFlagClass(uint32_t seed)
{
    game::map::CTiling::FloodFlagClass(seed);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_CDECL S4R_CTiling_FloodEcoSectorCells(uint32_t seed)
{
    const uint32_t r = game::map::CTiling::FloodEcoSectorCells(seed);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x51FD20 (cdecl, no arguments, ret 0): see the header. The EH frame: none. The pass-1 grid gets 2 * W zero bytes: the
   original's count is the width times two (lea ecx,[edi+edi]), not the cell count; this is a bug of the original, kept. */
void game::map::CTiling::ResetOwnerGrid()
{
    const int32_t width = GAME_VAR(int32_t, kGridWidth);
    const int32_t count = width * width;
    uint16_t *const grid = GAME_VAR(uint16_t *, kTileIdGrids);
    for (int32_t i = 0; i < count; ++i) {
        const uint32_t tile = grid[i];
        grid[i] = static_cast<uint16_t>(TileRecord::At(tile).Flags() & 0xFu);
    }
    __builtin_memset(GAME_VAR(void *, kTileIdGrids + 4), 0, 2u * static_cast<uint32_t>(width));
    ClearEdgeFlagsOnGrid();
}

void CC_CDECL S4R_CTiling_ResetOwnerGrid()
{
    game::map::CTiling::ResetOwnerGrid();
    S4R_NO_TAIL_JUMP();
}

/* 0x522260 (cdecl, no arguments, ret 0): see the header. The list is read with the signed count; the loop runs for
   count + 1 entries, and not at all when the count is negative (the original's jl skips it). */
void game::map::CTiling::ReleaseEcoSectorIfUnused()
{
    const uint32_t eco = TileRecord::At(GAME_VAR(uint32_t, kCurrentRecord)).EcoSector();
    if (eco == 0)
        return;
    const int32_t count = GAME_VAR(int32_t, kRecordCount);
    for (int32_t i = 0; i <= count; ++i) {
        const uint32_t tile = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i));
        if (TileRecord::At(tile).EcoSector() == eco)
            return;
    }
    GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(eco)) = 0xFFFFFFFFu;
    /* 0x4A0C70 is a forward of CEcoSectorManager::RemoveSector (0x4A0D10, rebuilt): the same call */
    game::ecosector::CEcoSectorManager::Instance().RemoveSector(static_cast<int>(eco));
}

void CC_CDECL S4R_CTiling_ReleaseEcoSectorIfUnused()
{
    game::map::CTiling::ReleaseEcoSectorIfUnused();
    S4R_NO_TAIL_JUMP();
}

/* 0x5221B0 (cdecl, no arguments, ret 0): the sector and the eco sector of the current record K (its +4 dword: the low word is the
   sector, the high word the eco sector). The loop over the list (kRecordCount + 1 entries; none when the count is negative) clears
   sectorFree when a record has the same sector, and ecoFree when one has the same eco sector; ecoFree starts as kScanOwner != 0.
   Then the sector's block is freed (FreeSlot on 0x841D30) when sectorFree is set, and the eco sector's entry becomes -1 and the eco
   manager removes it (RemoveSector, the forward 0x4A0C70) when ecoFree is set. */
void game::map::CTiling::ReleaseCurrentSector()
{
    const TileRecord &current = TileRecord::At(GAME_VAR(uint32_t, kCurrentRecord));
    const uint16_t sector = current.Sector();
    const uint16_t eco = current.EcoSector();
    bool sectorFree = true;
    bool ecoFree = GAME_VAR(uint32_t, kScanOwner) != 0;
    const int32_t count = GAME_VAR(int32_t, kRecordCount);
    for (int32_t i = 0; i <= count; ++i) {
        const TileRecord &other = TileRecord::At(GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i)));
        if (other.Sector() == sector)
            sectorFree = false;
        if (other.EcoSector() == eco)
            ecoFree = false;
    }
    if (sectorFree)
        FreeSlot(reinterpret_cast<void *>(0x00841D30u), static_cast<int32_t>(sector));
    if (ecoFree) {
        GAME_VAR(uint32_t, game::map::EcoSectorCells::kAddress + 4u * static_cast<uintptr_t>(eco)) = 0xFFFFFFFFu;
        /* 0x4A0C70 is a forward of CEcoSectorManager::RemoveSector (0x4A0D10, rebuilt): the same call */
        game::ecosector::CEcoSectorManager::Instance().RemoveSector(static_cast<int>(eco));
    }
}

void CC_CDECL S4R_CTiling_ReleaseCurrentSector()
{
    game::map::CTiling::ReleaseCurrentSector();
    S4R_NO_TAIL_JUMP();
}

/* 0x521ED0 (cdecl, one stack argument: the sector; plain ret; eax = the count). The list at 0x904078 has kRecordCount + 1 entries
   (none when the count is negative). A non-zero record whose sector differs from the argument is relabelled to it (RelabelSector),
   and its old sector is freed from the block 0x841D30 (FreeSlot). The loop bound is read again after every entry, as the original
   does. The EH frame: none. */
int32_t game::map::CTiling::RelabelListSectors(uint32_t sector)
{
    for (int32_t i = 0; i <= GAME_VAR(int32_t, kRecordCount); ++i) {
        const uint32_t record = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i));
        if (record == 0)
            continue;
        const uint16_t oldSector = TileRecord::At(record).Sector();
        if (oldSector == sector)
            continue;
        RelabelSector(static_cast<int32_t>(record), sector);
        FreeSlot(reinterpret_cast<void *>(0x00841D30u), static_cast<int32_t>(oldSector));
    }
    return GAME_VAR(int32_t, kRecordCount);
}

int32_t CC_CDECL S4R_CTiling_RelabelListSectors(uint32_t sector)
{
    const int32_t count = game::map::CTiling::RelabelListSectors(sector);
    S4R_NO_TAIL_JUMP();
    return count;
}

/* 0x522490 (cdecl, no arguments; returns eax). The first record index of the list that is not 0 is looked up (the list has
   kRecordCount + 1 entries, none when the count is negative; only the first non-zero index is tested). When there is one and its
   sector (low word of +4) is not 0, the pending record (kPendingRecord) takes that sector, and RelabelListSectors (0x521ED0) runs with it; its eax is the result. Otherwise a slot of the block 0x841D30 is allocated (AllocateSlot,
   flag 2), and the pending record, read after the allocation, takes the slot as its sector; the slot is the result. The callers do
   not read eax. */
uint32_t game::map::CTiling::AssignPendingSector()
{
    const int32_t count = GAME_VAR(int32_t, kRecordCount);
    for (int32_t i = 0; i <= count; ++i) {
        const uint32_t index = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i));
        if (index == 0)
            continue;
        const uint16_t sector = TileRecord::At(index).Sector();
        if (sector != 0) {
            TileRecord::At(GAME_VAR(uint32_t, kPendingRecord)).SetSector(sector);
            return static_cast<uint32_t>(RelabelListSectors(sector));
        }
        break;
    }
    const uint32_t slot = AllocateSlot(reinterpret_cast<void *>(0x00841D30u), 2);
    TileRecord::At(GAME_VAR(uint32_t, kPendingRecord)).SetSector(static_cast<uint16_t>(slot));
    return slot;
}

uint32_t CC_CDECL S4R_CTiling_AssignPendingSector()
{
    const uint32_t result = game::map::CTiling::AssignPendingSector();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x521B60 (cdecl, no arguments, ret 0): see the header. The record's position is compared with the probe position first; the
   delta is read through the slot and the index tables, the new position is the old one plus the delta. */
void game::map::CTiling::AdjustCurrentRecordPos()
{
    TileRecord &record = TileRecord::At(GAME_VAR(uint32_t, kCurrentRecord));
    const uint32_t recordPos = static_cast<uint32_t>(static_cast<int>(record.Position()));
    if (recordPos != GAME_VAR(uint32_t, kProbePos))
        return;
    const uint32_t slot = GAME_VAR(uint32_t, kDeltaSlot);
    const uint32_t index = GAME_VAR(uint32_t, kDeltaIndexOfSlot + 4u * static_cast<uintptr_t>(slot));
    const uint32_t delta = GAME_VAR(uint32_t, kDeltaTable + 4u * static_cast<uintptr_t>(index));
    record.SetPosition(MapPosition(static_cast<int>(recordPos + delta)));
}

void CC_CDECL S4R_CTiling_AdjustCurrentRecordPos()
{
    game::map::CTiling::AdjustCurrentRecordPos();
    S4R_NO_TAIL_JUMP();
}

/* 0x521910 (cdecl, three stack arguments: pass, x, y; ret 0): see the header. The cell is W * y + x, the grid is the pass's
   pointer; the six neighbour words are read with the signed offsets of 0x86AD48 (dword offsets in words, as the original's
   edx + esi * 2). A word w is kept when (w - 10) as unsigned is at most 0x7FF4. */
void game::map::CTiling::GatherNeighbourhood(uint32_t pass, int32_t x, int32_t y)
{
    const uint32_t pos = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    GAME_VAR(uint32_t, kProbePos) = pos;
    GAME_VAR(uint32_t, kProbeIndex) = pass;
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    const uint32_t cell = width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    GAME_VAR(uint32_t, kProbeCell) = cell;
    const uint16_t *const grid = GAME_VAR(const uint16_t *, kTileIdGrids + 4u * static_cast<uintptr_t>(pass));
    for (int32_t i = 0; i < 6; ++i) {
        const int32_t offset = GAME_VAR(int32_t, kNeighbourOffsets6 + 4u * static_cast<uintptr_t>(i));
        const uint32_t word = grid[static_cast<int32_t>(cell) + offset];
        const uint32_t value = (word - 10u) <= 0x7FF4u ? word : 0u;
        GAME_VAR(uint32_t, kProbeValues + 4u * static_cast<uintptr_t>(i)) = value;
    }
    BuildRecordList();
}

void CC_CDECL S4R_CTiling_GatherNeighbourhood(uint32_t pass, int32_t x, int32_t y)
{
    game::map::CTiling::GatherNeighbourhood(pass, x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x5219B0 (cdecl, two stack arguments: the tile, the owner; plain ret). The original's eax at each ret, as the listing leaves it:
 *   count (0x904068, signed) below 0: 0 (the scan is skipped; 0x904098 is 0 already).
 *   tile not in entries 0 .. count: eax = count + 1; 0x904098 stays 0.
 *   tile found at index i: 0x904074 = i; 0x904098 = 1 + the entries after i equal to the tile (1 when i = count).
 *     i = count: eax = count + 1. Otherwise eax = 1 when the last entry (count) is the tile, else 0.
 * The owner goes to 0x904090 and the tile to the current record 0x90406C before anything else. No EH frame. */
uint32_t game::map::CTiling::ScanRecordList(uint32_t tile, uint32_t owner)
{
    GAME_VAR(uint32_t, kScanOwner) = owner;
    GAME_VAR(uint32_t, kCurrentRecord) = tile;
    GAME_VAR(uint32_t, kScanMatches) = 0;
    const int32_t count = GAME_VAR(int32_t, kRecordCount);
    if (count < 0)
        return 0;
    int32_t i = 0;
    while (i <= count && GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i)) != tile)
        ++i;
    if (i > count)
        return static_cast<uint32_t>(i);

    GAME_VAR(uint32_t, kDeltaSlot) = static_cast<uint32_t>(i);
    GAME_VAR(uint32_t, kScanMatches) = 1;
    if (i + 1 > count)
        return static_cast<uint32_t>(i + 1);
    uint32_t matches = 1;
    uint32_t last = 0;
    for (int32_t j = i + 1; j <= count; ++j) {
        last = (GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(j)) == tile) ? 1u : 0u;
        matches += last;
    }
    GAME_VAR(uint32_t, kScanMatches) = matches;
    return last;
}

uint32_t CC_CDECL S4R_CTiling_ScanRecordList(uint32_t tile, uint32_t owner)
{
    const uint32_t r = game::map::CTiling::ScanRecordList(tile, owner);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x522010 (cdecl, no arguments, plain ret). The pending record P (0x90409C) and its masked flags newFlags (the flags without the
 * cell count, read on entry) are merged with the list entries 0 .. count (0x904068, re-read after each entry). An entry T is
 * skipped when T is P or 0. Otherwise, with curFlags the flags of T (read before any call):
 *   curFlags without the cell count = newFlags: 0x5217D0(P, T) (cdecl, two arguments: P, then T). Entry i takes P, and each entry j
 *     from i + 2 to the count (read after the call) that equals T takes P. Entry i + 1 is not checked here; the next pass handles it.
 *   else, when P's link list (count byte at +0, words from +4) does not hold T: TileLinks::AddWord(P, T) and AddWord(T, P). Then the
 *     sectors (low word of +4) of P and T: when they differ and both are not 0, 0x521E90(P, T) (cdecl, two arguments: P, then T;
 *     the callee reads both: it relabels T's sector group to P's sector with RelabelSector and passes T's old sector to 0x523280).
 *     Then, when the owner of newFlags equals the owner of curFlags and is not 0, and the eco sector (high word of +4) of T differs
 *     from that of P (read after 0x521E90), 0x521F30(P, T) (cdecl, two arguments: P, then T).
 * The original copies T's 20-byte record into a frame local after the AddWord calls and reads only its +4 dword from the copy. The
 * copy is the record as it is at that point, so the port reads the live sector and eco sector of T instead, with no copy.
 * No EH frame. */
void game::map::CTiling::MergePendingRecord()
{
    const uint32_t pending = GAME_VAR(uint32_t, kPendingRecord);
    const uint32_t newFlags = TileRecord::At(pending).Flags() & 0xFFC01FFFu;
    if (GAME_VAR(int32_t, kRecordCount) < 0)
        return;
    int32_t i = 0;
    do {
        const uint32_t tile = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i));
        if (tile != pending && tile != 0) {
            const uint32_t curFlags = TileRecord::At(tile).Flags();
            if ((curFlags & 0xFFC01FFFu) == newFlags) {
                MergeTileRecords(pending, tile);
                GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i)) = pending;
                const int32_t count = GAME_VAR(int32_t, kRecordCount);
                for (int32_t j = i + 2; j <= count; ++j) {
                    if (GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(j)) == tile)
                        GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(j)) = pending;
                }
            } else {
                /* the link list of P: the count byte at +0 and the words from +4 */
                const uint8_t *const links = reinterpret_cast<const uint8_t *>(TileRecord::At(pending).Words());
                const uint32_t linkCount = links[0];
                bool listed = false;
                for (uint32_t k = 0; k < linkCount && !listed; ++k)
                    listed = static_cast<uint32_t>(*reinterpret_cast<const uint16_t *>(links + 4 + 2 * k)) == tile;
                if (!listed) {
                    game::map::TileLinks::AddWord(pending, tile);
                    game::map::TileLinks::AddWord(tile, pending);

                    const uint16_t sectorT = TileRecord::At(tile).Sector();
                    const uint16_t ecoT = TileRecord::At(tile).EcoSector();
                    const uint16_t sectorP = TileRecord::At(pending).Sector();
                    if (sectorP != sectorT && sectorP != 0 && sectorT != 0)
                        MergeSectors(pending, tile);

                    const uint32_t newOwner = newFlags & 0xFu;
                    if (newOwner == (curFlags & 0xFu) && newOwner != 0 && ecoT != TileRecord::At(pending).EcoSector())
                        MergeEcoSectors(pending, tile);
                }
            }
        }
        ++i;
    } while (i <= GAME_VAR(int32_t, kRecordCount));
}

void CC_CDECL S4R_CTiling_MergePendingRecord()
{
    game::map::CTiling::MergePendingRecord();
    S4R_NO_TAIL_JUMP();
}

/* 0x522500 (cdecl, no arguments, plain ret). With the match count at 0x904098 equal to 1, for each entry i of the record list
 * (0 .. count, count re-read after each entry; not run when the count is below 0): the entry tile is taken when it is in the
 * range 10 .. 0x7FFE and is not the current record (0x90406C, read per entry). Its delta is kDeltaTable[kDeltaIndexOfSlot[i]] plus
 * the probe position (0x9040B8). When 0x520EC0(delta, current) returns 0, RemoveFromRecord(current, tile) runs, and then
 * RemoveFromRecord(tile, current) with the current record read again after that call. With the count above 1, 0x521A60 and 0x521980
 * are called (both cdecl, no arguments). Otherwise nothing runs. The original's eax is not read by its callers after the call.
 * No EH frame. */
void game::map::CTiling::UnlinkRecordsFromCurrent()
{
    const int32_t matches = GAME_VAR(int32_t, kScanMatches);
    if (matches == 1) {
        if (GAME_VAR(int32_t, kRecordCount) < 0)
            return;
        int32_t i = 0;
        do {
            const uint32_t tile = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i));
            const uint32_t cur = GAME_VAR(uint32_t, kCurrentRecord);
            if (tile - 10u <= 0x7FF4u && tile != cur) {
                const uint32_t index = GAME_VAR(uint32_t, kDeltaIndexOfSlot + 4u * static_cast<uintptr_t>(i));
                const uint32_t delta = GAME_VAR(uint32_t, kDeltaTable + 4u * static_cast<uintptr_t>(index)) + GAME_VAR(uint32_t, kProbePos);
                const bool kept = RegionTouchesTile(delta, cur);
                if (!kept) {
                    game::map::TileLinks::RemoveFromRecord(GAME_VAR(uint32_t, kCurrentRecord), tile);
                    game::map::TileLinks::RemoveFromRecord(tile, GAME_VAR(uint32_t, kCurrentRecord));
                }
            }
            ++i;
        } while (i <= GAME_VAR(int32_t, kRecordCount));
    } else if (matches > 1) {
        MarkProbeNeighbours();
        GatherProbe();
    }
}

void CC_CDECL S4R_CTiling_UnlinkRecordsFromCurrent()
{
    game::map::CTiling::UnlinkRecordsFromCurrent();
    S4R_NO_TAIL_JUMP();
}

/* 0x521D60 (cdecl, no arguments, plain ret). The original's frame (0x34 bytes) is kept as one array a: a[0] (esp+0x10) is the kept
   count L (starts at -1), a[1 + s] (esp+0x14 + 4s) the s-th kept record, a[7 + i] (esp+0x2C + 4i) the run id of list entry i. The
   list has at most six entries (the six probes of GatherNeighbourhood), so the frame holds them all. A run id is -1 for a tile
   with no sector, else the id of its run: an entry takes the run id of the previous entry when that is not -1; otherwise, when an
   earlier entry t (t = i - 2 down to 0) is the same record, the run id of t (when that is not -1); otherwise the entry is a new
   run: it is kept, and L goes up by one and is its id. The caller 0x5227C0 (CellLeavesTile) reads no eax. The EH frame: none. */
void game::map::CTiling::SplitRecordRuns()
{
    if (GAME_VAR(int32_t, kRecordCount) < 0)
        return;

    int32_t a[0x10];
    a[0] = -1;
    int32_t stores = 0;
    int32_t prev = -1;
    for (int32_t i = 0; i <= GAME_VAR(int32_t, kRecordCount); ++i) {
        const uint32_t record = GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(i));
        int32_t id = -1;
        if (TileRecord::At(record).Sector() != 0) {
            if (prev < 0 && i >= 2) {
                for (int32_t t = i - 2; t >= 0; --t) {
                    if (GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uintptr_t>(t)) == record) {
                        prev = a[7 + t];
                        break;
                    }
                }
            }
            if (prev >= 0) {
                id = prev;
            } else {
                a[1 + stores] = static_cast<int32_t>(record);
                stores += 1;
                a[0] += 1;
                id = a[0];
            }
        }
        a[7 + i] = id;
        prev = id;
    }

    const int32_t kept = a[0];
    if (kept <= 0)
        return;

    const uint32_t first = static_cast<uint32_t>(a[1]);
    __builtin_memset(reinterpret_cast<void *>(static_cast<uintptr_t>(kVisitBits)), 0, 0x400u * 4u);
    const uint32_t firstSector = TileRecord::At(first).Sector();
    FloodFlagClass(first);

    for (int32_t k = 1; k <= kept; ++k) {
        const uint32_t r = static_cast<uint32_t>(a[k]);
        if (TileRecord::At(r).Sector() != firstSector)
            continue;
        const uint32_t bit = 1u << (r & 31u);
        if ((GAME_VAR(uint32_t, kVisitBits + 4u * static_cast<uintptr_t>(r >> 5)) & bit) != 0)
            continue;
        const uint32_t slot = AllocateSlot(reinterpret_cast<void *>(0x00841D30u), 2);
        RelabelSector(static_cast<int32_t>(r), slot);
    }
}

void CC_CDECL S4R_CTiling_SplitRecordRuns()
{
    game::map::CTiling::SplitRecordRuns();
    S4R_NO_TAIL_JUMP();
}

/* The six functions below are the record merge and probe helpers of the record list (0x5217D0, 0x521E90, 0x521F30, 0x520EC0,
 * 0x521A60, 0x521980). All are cdecl with plain ret. Names are guesses after their use. */

namespace {

/* the local index of a packed position in the walk queue's 32-wide window: (high word, signed) << 5 plus the low word, both taken
 * from the position minus the queue key (the key of the last Push), as 0x521A60 computes it */
int32_t WalkLocalIndexOf(uint32_t pos)
{
    const uint32_t diff = pos - game::map::TileWalkQueue::Instance()->key_;
    const int32_t high = static_cast<int32_t>(diff) >> 16;
    const uint32_t low = diff & 0xFFFFu;
    return static_cast<int32_t>((static_cast<uint32_t>(high) << 5) + low);
}

} /* namespace */

/* 0x5217D0 (cdecl, two stack arguments: a, then b; plain ret): see the header */
void game::map::CTiling::MergeTileRecords(uint32_t a, uint32_t b)
{
    if (TileRecord::At(a).Sector() != TileRecord::At(b).Sector())
        MergeSectors(a, b);
    if (TileRecord::At(a).EcoSector() != TileRecord::At(b).EcoSector())
        MergeEcoSectors(a, b);
    FloodTileWords(b, a);
    const uint32_t flagsA = TileRecord::At(a).Flags();
    const uint32_t flagsB = TileRecord::At(b).Flags();
    int32_t sum = static_cast<int32_t>((flagsB >> 13) & 0x1FFu) + static_cast<int32_t>((flagsA >> 13) & 0x1FFu);
    if (sum < 0)
        sum = 0;
    else if (sum > 0x100)
        sum = 0x100;
    TileRecord::At(a).SetFlags((flagsA & 0xFFC01FFFu) | (static_cast<uint32_t>(sum) << 13));
    /* b is read again after the store to a, as the original does (a and b may be the same record) */
    TileRecord::At(b).SetFlags(TileRecord::At(b).Flags() & 0xFFC01FFFu);
    MergeTileLinks(a, b);
    TileRecord::Release(b);
}

void CC_CDECL S4R_CTiling_MergeTileRecords(uint32_t a, uint32_t b)
{
    game::map::CTiling::MergeTileRecords(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x521E90 (cdecl, two stack arguments: a, then b; plain ret): see the header. Both sectors are read before the relabel. */
void game::map::CTiling::MergeSectors(uint32_t a, uint32_t b)
{
    const uint32_t sectorA = TileRecord::At(a).Sector();
    const uint32_t sectorB = TileRecord::At(b).Sector();
    RelabelSector(static_cast<int32_t>(b), sectorA);
    FreeSlot(reinterpret_cast<void *>(0x00841D30u), static_cast<int32_t>(sectorB));
}

void CC_CDECL S4R_CTiling_MergeSectors(uint32_t a, uint32_t b)
{
    game::map::CTiling::MergeSectors(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x521F30 (cdecl, two stack arguments: a, then b; eax = the survivor at the ret): see the header. */
uint32_t game::map::CTiling::MergeEcoSectors(uint32_t a, uint32_t b)
{
    uint32_t tile = a;
    uint32_t loser = TileRecord::At(a).EcoSector();
    uint32_t survivor = TileRecord::At(b).EcoSector();
    if (EcoSectorCells::At(loser).CellCount() > EcoSectorCells::At(survivor).CellCount()) {
        tile = b;
        const uint32_t swap = loser;
        loser = survivor;
        survivor = swap;
    }
    game::ecosector::CEcoSectorManager &manager = game::ecosector::CEcoSectorManager::Instance();
    manager.SetFlag0(static_cast<int>(survivor), static_cast<int>(loser));
    MoveEcoSectorTiles(tile, survivor);
    manager.AbsorbSector(static_cast<int>(survivor), static_cast<int>(loser));
    EcoSectorCells::At(loser).SetCellCount(-1);
    /* 0x4A0C70 is a forward of CEcoSectorManager::RemoveSector (0x4A0D10, rebuilt): the same call */
    manager.RemoveSector(static_cast<int>(loser));
    return survivor;
}

uint32_t CC_CDECL S4R_CTiling_MergeEcoSectors(uint32_t a, uint32_t b)
{
    const uint32_t r = game::map::CTiling::MergeEcoSectors(a, b);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x520EC0 (cdecl, two stack arguments: pos, then tile; bool in al; plain ret): see the header. The walk list is a local
 * array; the original's frame of 0x914 bytes holds about 570 entries and has no bound check, the port's array holds 4096
 * and has none either. The marks at the walk queue's +0xD (Marks) and the queue's count byte are read and written at the
 * same addresses, in the same order, as the original (a local index of -1 reaches the count byte). */
bool game::map::CTiling::RegionTouchesTile(uint32_t pos, uint32_t tile)
{
    const uint32_t pass = (TileRecord::At(tile).Flags() >> 27) & 1u;
    const uint16_t *const grid = GAME_VAR(const uint16_t *, kTileIdGrids + 4u * pass);
    const uint32_t x = pos & 0xFFFFu;
    const uint32_t y = static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16);
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    const uint32_t startCell = y * width + x;
    const uint32_t seed = grid[startCell];
    game::map::TileWalkQueue *const queue = game::map::TileWalkQueue::Instance();
    queue->Push(x, y);

    uint8_t *const marks = queue->Marks();
    int32_t list[0x1000];
    list[0] = static_cast<int32_t>(queue->local_);
    uint32_t count = 1;
    uint32_t head = 0;
    do {
        const int32_t local = list[head];
        head += 1;
        /* the cell of the local index: the walk's base cell plus row * W + column (C division and remainder) */
        const uint32_t cell = queue->cell_ + static_cast<uint32_t>(local / 32) * width + static_cast<uint32_t>(local % 32);
        const uint8_t mark = queue->count_;
        if (marks[local] == mark)
            continue;
        marks[local] = mark;
        bool allSeed = true;
        uint32_t added = 0;
        for (uint32_t k = 0; k < 6; ++k) {
            const uint32_t offset = GAME_VAR(uint32_t, kNeighbourOffsets6 + 4u * k);
            const uint32_t word = grid[cell + offset];
            if (word == tile)
                return true;
            if (word != seed) {
                allSeed = false;
                continue;
            }
            const int32_t neighbour = local + GAME_VAR(int32_t, 0x005F91B4u + 4u * k);
            if (marks[neighbour] == queue->count_)
                continue;
            list[count] = neighbour;
            count += 1;
            added += 1;
        }
        if (allSeed)
            count -= added;
    } while (head != count);
    return false;
}

bool CC_CDECL S4R_CTiling_RegionTouchesTile(uint32_t pos, uint32_t tile)
{
    const bool r = game::map::CTiling::RegionTouchesTile(pos, tile);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x521A60 (cdecl, no arguments; plain ret): see the header. The first pass reads the six marks around the probe's local index;
 * the second pass runs after each call of 0x520E60 and or-s its marks into the same six flags. */
void game::map::CTiling::MarkProbeNeighbours()
{
    RebuildTileLinks(GAME_VAR(uint32_t, kCurrentRecord));
    game::map::TileWalkQueue *const queue = game::map::TileWalkQueue::Instance();
    uint8_t hit[6];
    {
        const int32_t local = WalkLocalIndexOf(GAME_VAR(uint32_t, kProbePos));
        uint8_t *const marks = queue->Marks();
        const uint8_t mark = queue->count_;
        for (uint32_t k = 0; k < 6; ++k)
            hit[k] = (marks[local + GAME_VAR(int32_t, 0x005F91B4u + 4u * k)] == mark) ? 1 : 0;
    }
    for (uint32_t k = 0; k < 6; ++k) {
        const bool probeIsCurrent = GAME_VAR(uint32_t, kProbeValues + 4u * k) == GAME_VAR(uint32_t, kCurrentRecord);
        if (hit[k] == 0 && probeIsCurrent) {
            const uint32_t delta = GAME_VAR(uint32_t, kDeltaTable + 4u * k);
            SplitCellTile(GAME_VAR(uint32_t, kProbeIndex), GAME_VAR(uint32_t, kProbePos) + delta);
            const int32_t local = WalkLocalIndexOf(GAME_VAR(uint32_t, kProbePos));
            uint8_t *const marks = queue->Marks();
            const uint8_t mark = queue->count_;
            for (uint32_t k2 = 0; k2 < 6; ++k2)
                hit[k2] = static_cast<uint8_t>(hit[k2] | ((marks[local + GAME_VAR(int32_t, 0x005F91B4u + 4u * k2)] == mark) ? 1 : 0));
        }
    }
}

void CC_CDECL S4R_CTiling_MarkProbeNeighbours()
{
    game::map::CTiling::MarkProbeNeighbours();
    S4R_NO_TAIL_JUMP();
}

/* 0x521980 (cdecl, no arguments; plain ret): see the header. The probe position is split into its low word (x, unsigned) and its
 * high word (y, signed) as the original pushes them. */
void game::map::CTiling::GatherProbe()
{
    const uint32_t probe = GAME_VAR(uint32_t, kProbePos);
    GatherNeighbourhood(GAME_VAR(uint32_t, kProbeIndex), static_cast<int32_t>(probe & 0xFFFFu), static_cast<int32_t>(probe) >> 16);
}

void CC_CDECL S4R_CTiling_GatherProbe()
{
    game::map::CTiling::GatherProbe();
    S4R_NO_TAIL_JUMP();
}

/* 0x521570 (cdecl, two stack arguments: tile, then newTile; plain ret; no callers read eax). The original's frame is 0x408 bytes:
 * its walk queue is a ring of 256 cell indexes (head and tail are masked with 0xFF), kept here as a local array. The seed is the
 * cell of the tile's packed position in the grid of the tile's pass. */
void game::map::CTiling::FloodTileWords(uint32_t tile, uint32_t newTile)
{
    const uint32_t pass = (TileRecord::At(tile).Flags() >> 27) & 1u;
    const MapPosition pos = TileRecord::At(tile).Position();
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    const uint32_t startCell = static_cast<uint32_t>(pos.Y()) * width + static_cast<uint32_t>(pos.X());
    uint16_t *const grid = GAME_VAR(uint16_t *, kTileIdGrids + 4u * pass);
    uint32_t queue[256];
    uint32_t head = 0;
    uint32_t tail = 1;
    queue[0] = startCell;
    do {
        const uint32_t cell = queue[head];
        head = (head + 1) & 0xFFu;
        if (grid[cell] == tile) {
            grid[cell] = static_cast<uint16_t>(newTile);
            for (uint32_t k = 0; k < 6; ++k) {
                const uint32_t neighbour = cell + GAME_VAR(uint32_t, kNeighbourOffsets6 + 4u * k);
                if (grid[neighbour] == tile) {
                    queue[tail] = neighbour;
                    tail = (tail + 1) & 0xFFu;
                }
            }
        }
    } while (head != tail);
}

void CC_CDECL S4R_CTiling_FloodTileWords(uint32_t tile, uint32_t newTile)
{
    game::map::CTiling::FloodTileWords(tile, newTile);
    S4R_NO_TAIL_JUMP();
}

/* 0x521420 (cdecl, three stack arguments: record, eco, survivor; plain ret; no callers read eax). The original's frame is 0x40C bytes:
 * the walk queue is a ring of 256 local indexes (head and tail masked with 0xFF), kept here as a local array. The start is the packed
 * position of record (low word x, high word y) pushed into the TileWalkQueue; its local index is the first item, marked with the queue's
 * mark. Each item: the cell is cell_ + row * W + column (the local index as 32-wide rows, C division and remainder); the eco sector's
 * cell count (0x8F3E0C) drops for eco and rises for survivor when they are not 0; the manager's routine 0x4A09E0 runs with (cell, eco,
 * survivor). Then the six neighbours: the local index + 0x5F91B4[k] is marked (unless already marked), and when the grid word of
 * cell + 0x86AD48[k] equals record, that local index joins the queue. The eight-bit mark is read again for each neighbour. */
void game::map::CTiling::ReassignEcoCells(uint32_t record, uint32_t eco, uint32_t survivor)
{
    const uint32_t packed = GAME_VAR(uint32_t, kTileRecords + 8u + 20u * record);
    game::map::TileWalkQueue *const queue = game::map::TileWalkQueue::Instance();
    queue->Push(packed & 0xFFFFu, static_cast<uint32_t>(static_cast<int32_t>(packed) >> 16));

    uint8_t *const marks = queue->Marks();
    int32_t list[0x100];
    list[0] = static_cast<int32_t>(queue->local_);
    marks[list[0]] = queue->count_;
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    uint32_t head = 0;
    uint32_t tail = 1;
    do {
        const int32_t local = list[head];
        head = (head + 1) & 0xFFu;
        const uint32_t cell = queue->cell_ + static_cast<uint32_t>(local / 32) * width + static_cast<uint32_t>(local % 32);
        if (eco != 0)
            GAME_VAR(int32_t, 0x008F3E0Cu + 4u * eco) -= 1;
        if (survivor != 0)
            GAME_VAR(int32_t, 0x008F3E0Cu + 4u * survivor) += 1;
        game::ecosector::CEcoSectorManager::Instance().ReassignSector(static_cast<int>(cell), static_cast<int>(eco),
                                                                      static_cast<int>(survivor));
        const uint16_t *const grid = GAME_VAR(const uint16_t *, kTileIdGrids);
        for (uint32_t k = 0; k < 6; ++k) {
            const int32_t next = local + GAME_VAR(int32_t, 0x005F91B4u + 4u * k);
            const uint8_t mark = queue->count_;
            if (marks[next] == mark)
                continue;
            marks[next] = mark;
            const uint32_t neighbourCell = cell + GAME_VAR(uint32_t, kNeighbourOffsets6 + 4u * k);
            if (static_cast<uint32_t>(grid[neighbourCell]) == record) {
                list[tail] = next;
                tail = (tail + 1) & 0xFFu;
            }
        }
    } while (head != tail);
}

void CC_CDECL S4R_CTiling_ReassignEcoCells(uint32_t record, uint32_t eco, uint32_t survivor)
{
    game::map::CTiling::ReassignEcoCells(record, eco, survivor);
    S4R_NO_TAIL_JUMP();
}

/* 0x51F2B0 (cdecl, two stack arguments: a, then b; plain ret). The list of b (a count byte at +0, the words from +4) is walked. A word
 * that a's list does not hold, and that is not a, is added to a's list (TileLinks::AddWord, 0x51F100), then ReplaceOrAddLinkWord
 * (0x51F190) runs with (word, b, a). b's count and words are read through its list pointer as the original does; a's list is read
 * again for every word. */
void game::map::CTiling::MergeTileLinks(uint32_t a, uint32_t b)
{
    const uint8_t *const listB = GAME_VAR(const uint8_t *, kTileRecords + 20u * b + 0x10);
    if (listB[0] == 0)
        return;
    uint32_t i = 0;
    do {
        const uint16_t word = *reinterpret_cast<const uint16_t *>(listB + 4 + 2 * i);
        const uint8_t *const listA = GAME_VAR(const uint8_t *, kTileRecords + 20u * a + 0x10);
        const uint32_t countA = listA[0];
        bool found = false;
        for (uint32_t j = 0; j < countA; ++j) {
            if (*reinterpret_cast<const uint16_t *>(listA + 4 + 2 * j) == word) {
                found = true;
                break;
            }
        }
        if (!found && word != a) {
            TileLinks::AddWord(a, word);
            ReplaceOrAddLinkWord(word, b, a);
        }
        i += 1;
    } while (i < listB[0]);
}

void CC_CDECL S4R_CTiling_MergeTileLinks(uint32_t a, uint32_t b)
{
    game::map::CTiling::MergeTileLinks(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x521700 (cdecl, two stack arguments: tile, then survivor; plain ret; no callers read eax). The original's frame is 0x20008 bytes:
 * its walk queue holds 0x8000 record indexes and its head and tail are not masked (no bound check, as in the original). */
void game::map::CTiling::MoveEcoSectorTiles(uint32_t tile, uint32_t survivor)
{
    const uint32_t owner = TileRecord::At(tile).OwningPlayer();
    const uint32_t eco = TileRecord::At(tile).EcoSector();
    uint32_t queue[0x8000];
    uint32_t head = 0;
    uint32_t tail = 1;
    queue[0] = tile;
    while (head != tail) {
        const uint32_t record = queue[head];
        head += 1;
        if (TileRecord::At(record).EcoSector() != eco)
            continue;
        GAME_VAR(uint16_t, (kTileRecords + 6) + 20u * record) = static_cast<uint16_t>(survivor);
        ((void(CC_CDECL *)(uint32_t, uint32_t, uint32_t))0x00521420)(record, eco, survivor);
        const uint8_t *const links = GAME_VAR(const uint8_t *, kTileRecords + 20u * record + 0x10);
        const uint32_t count = links[0];
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t linked = *reinterpret_cast<const uint16_t *>(links + 4 + 2 * i);
            if (TileRecord::At(linked).OwningPlayer() == owner) {
                queue[tail] = linked;
                tail += 1;
            }
        }
    }
}

void CC_CDECL S4R_CTiling_MoveEcoSectorTiles(uint32_t tile, uint32_t survivor)
{
    game::map::CTiling::MoveEcoSectorTiles(tile, survivor);
    S4R_NO_TAIL_JUMP();
}

/* 0x520CC0 (cdecl, one stack argument: the tile; plain ret; the original's frame is 0x100 bytes). The 0x100-byte set has the TileIdSet
 * layout: it is reset to 0 and filled by the tile walk (TileWalkQueue::FloodFill) from the tile's pass and packed position. The tile's
 * old link list is released after the walk; a new list is created from the set (TileLinks::Create reads the set as its source), stored
 * at +0x10 and its entries are added (TileLinks::AddEntries). */
void game::map::CTiling::RebuildTileLinks(uint32_t tile)
{
    alignas(4) uint8_t buffer[0x100];
    TileIdSet *const set = reinterpret_cast<TileIdSet *>(buffer);
    set->Reset(0);
    const uint32_t pass = (TileRecord::At(tile).Flags() >> 27) & 1u;
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(TileRecord::At(tile).Position()));
    TileWalkQueue::FloodFill(set, pass, pos);
    TileLinks::ReleaseEntries(GAME_VAR(uint8_t *, kTileRecords + 20u * tile + 0x10));
    uint8_t *const created = TileLinks::Create(*reinterpret_cast<const TileLinks::Source *>(buffer));
    GAME_VAR(uint8_t *, kTileRecords + 20u * tile + 0x10) = created;
    TileLinks::AddEntries(created);
}

void CC_CDECL S4R_CTiling_RebuildTileLinks(uint32_t tile)
{
    game::map::CTiling::RebuildTileLinks(tile);
    S4R_NO_TAIL_JUMP();
}

/* 0x520C60 (cdecl, one stack argument: the tile; plain ret; the original's frame is 0x100 bytes): RebuildTileLinks without the
 * release of the old list. The set is reset and filled by TileWalkQueue::FloodFill from the tile's pass and packed position, a new list
 * is created from it (TileLinks::Create), stored at +0x10 and its entries are added (TileLinks::AddEntries). The old +0x10 is not read.
 * Callers ignore eax. */
void game::map::CTiling::CreateTileLinks(uint32_t tile)
{
    alignas(4) uint8_t buffer[0x100];
    TileIdSet *const set = reinterpret_cast<TileIdSet *>(buffer);
    set->Reset(0);
    const uint32_t pass = (TileRecord::At(tile).Flags() >> 27) & 1u;
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(TileRecord::At(tile).Position()));
    TileWalkQueue::FloodFill(set, pass, pos);
    uint8_t *const created = TileLinks::Create(*reinterpret_cast<const TileLinks::Source *>(buffer));
    GAME_VAR(uint8_t *, kTileRecords + 20u * tile + 0x10) = created;
    TileLinks::AddEntries(created);
}

void CC_CDECL S4R_CTiling_CreateTileLinks(uint32_t tile)
{
    game::map::CTiling::CreateTileLinks(tile);
    S4R_NO_TAIL_JUMP();
}

/* 0x520D20 (cdecl, three stack arguments: pass, cell, newTile; plain ret; the original's frame is 0x40C bytes). The cell's word in the
 * grid of pass takes the low word of newTile (the old word is kept). A flood runs from the cell: each of its six neighbours (0x86AD48)
 * whose word was the old word takes the new word and joins the walk. The old record's cell count (flags bits 13..21) drops by the
 * number of cells moved and the new record's rises by it, both clamped to 0..0x100; the old record is stored before the new one is read.
 * eax at the ret is the new record's clamped count shifted by 13, and no caller reads it. The walk list is a local array of 0x8000
 * entries; the original's list lies in a 0x40C-byte frame (about 250 entries) and would overwrite its saved registers beyond that. */
void game::map::CTiling::ReplaceCellTile(uint32_t pass, uint32_t cell, uint32_t newTile)
{
    uint16_t *const grid = GAME_VAR(uint16_t *, kTileIdGrids + 4u * pass);
    const uint32_t oldTile = grid[cell];
    grid[cell] = static_cast<uint16_t>(newTile);
    int32_t work[0x8000];
    work[0] = static_cast<int32_t>(cell);
    uint32_t head = 0;
    uint32_t count = 1;
    while (head != count) {
        const uint32_t idx = static_cast<uint32_t>(work[head]);
        head += 1;
        for (uint32_t k = 0; k < 6; ++k) {
            const uint32_t n = idx + static_cast<uint32_t>(GAME_VAR(int32_t, kNeighbourOffsets6 + 4u * k));
            if (grid[n] == oldTile) {
                grid[n] = static_cast<uint16_t>(newTile);
                work[count] = static_cast<int32_t>(n);
                count += 1;
            }
        }
    }

    /* clamps a cell count to 0 .. 0x100 */
    const auto clampCount = [](int32_t value) -> int32_t { return value < 0 ? 0 : (value > 0x100 ? 0x100 : value); };

    const uint32_t oldFlags = GAME_VAR(uint32_t, kTileRecords + 20u * oldTile);
    const int32_t oldCount = clampCount(static_cast<int32_t>((oldFlags >> 13) & 0x1FFu) - static_cast<int32_t>(count));
    GAME_VAR(uint32_t, kTileRecords + 20u * oldTile) = (oldFlags & 0xFFC01FFFu) | (static_cast<uint32_t>(oldCount) << 13);

    const uint32_t newFlags = GAME_VAR(uint32_t, kTileRecords + 20u * newTile);
    const int32_t newCount = clampCount(static_cast<int32_t>((newFlags >> 13) & 0x1FFu) + static_cast<int32_t>(count));
    GAME_VAR(uint32_t, kTileRecords + 20u * newTile) = (newFlags & 0xFFC01FFFu) | (static_cast<uint32_t>(newCount) << 13);
}

void CC_CDECL S4R_CTiling_ReplaceCellTile(uint32_t pass, uint32_t cell, uint32_t newTile)
{
    game::map::CTiling::ReplaceCellTile(pass, cell, newTile);
    S4R_NO_TAIL_JUMP();
}

/* 0x521890 (cdecl, no arguments, plain ret; name a guess): the record list from the six probe values at 0x9040BC. The list takes the
 * first value (entry 0); each later value that differs from the one before it is appended with its slot in the delta slots (0x9040A0).
 * When the count is positive and the first value equals the last, the last entry is dropped and the first slot takes its delta slot.
 * eax at the ret is not a result (see the header). */
void game::map::CTiling::BuildRecordList()
{
    const uint32_t first = GAME_VAR(uint32_t, kProbeValues);
    GAME_VAR(uint32_t, kRecordList) = first;
    GAME_VAR(uint32_t, kDeltaIndexOfSlot) = 0;
    int32_t count = 0;
    for (uint32_t slot = 1; slot <= 5; ++slot) {
        const uint32_t value = GAME_VAR(uint32_t, kProbeValues + 4u * slot);
        if (value != GAME_VAR(uint32_t, kProbeValues + 4u * (slot - 1))) {
            count += 1;
            GAME_VAR(uint32_t, kRecordList + 4u * static_cast<uint32_t>(count)) = value;
            GAME_VAR(uint32_t, kDeltaIndexOfSlot + 4u * static_cast<uint32_t>(count)) = slot;
        }
    }
    GAME_VAR(int32_t, kRecordCount) = count;
    if (count > 0 && first == GAME_VAR(uint32_t, kProbeValues + 20u)) {
        GAME_VAR(uint32_t, kDeltaIndexOfSlot) = GAME_VAR(uint32_t, kDeltaIndexOfSlot + 4u * static_cast<uint32_t>(count));
        count -= 1;
        GAME_VAR(int32_t, kRecordCount) = count;
    }
}

void CC_CDECL S4R_CTiling_BuildRecordList()
{
    game::map::CTiling::BuildRecordList();
    S4R_NO_TAIL_JUMP();
}

/* 0x520E60 (cdecl, two stack arguments: pass, then pos; plain ret; eax = the new index, which the callers ignore). The cell of pos in
 * the grid of pass takes a copy of its tile (CopyTile). ReplaceCellTile (0x520D20) runs, the new record's position becomes pos, then
 * CreateTileLinks (0x520C60) runs. */
uint32_t game::map::CTiling::SplitCellTile(uint32_t pass, uint32_t pos)
{
    const uint32_t width = GAME_VAR(uint32_t, kGridWidth);
    const uint32_t cell = static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16) * width + (pos & 0xFFFFu);
    const uint16_t *const grid = GAME_VAR(const uint16_t *, kTileIdGrids + 4u * pass);
    const uint32_t newTile = CopyTile(grid[cell]);
    ReplaceCellTile(pass, cell, newTile);
    TileRecord::At(newTile).SetPosition(MapPosition(static_cast<int>(pos)));
    CreateTileLinks(newTile);
    return newTile;
}

uint32_t CC_CDECL S4R_CTiling_SplitCellTile(uint32_t pass, uint32_t pos)
{
    const uint32_t r = game::map::CTiling::SplitCellTile(pass, pos);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x462940 (cdecl, two stack arguments: x, then y; plain ret; eax = the sector, which CCart::ClaimRingCells compares). The sector (low
 * word of +4) of the tile of the cell W * y + x, W the map width at 0x6829A8, read from the tile word grid at 0x681DFC. */
uint32_t game::map::CTiling::SectorOfCell(int32_t x, int32_t y)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t cell = width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const uint32_t tile = game::map::Landscape::Get().TileIds()[cell];
    return TileRecord::At(tile).Sector();
}

uint32_t CC_CDECL S4R_CTiling_SectorOfCell(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CTiling::SectorOfCell(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}


/* 0x520720 (cdecl, ret 0). 1. A block of (tile count + 1) sets of 0x100 bytes, each emptied with the argument 0 (the listing pushes
   ebp, which stays 0 in that loop; the value at +4 is overwritten for ids 10 and up below). 2. Every cell of
   the grid but the last row and column: the tile words of the grid at 0x9A4124 and, for its first three neighbours (0x86AD48),
   a pair of different tiles (both words in 10 .. 0x7FFE) goes into both sets; then the same on the grid at 0x9A4128, where a
   word of 0x8000 or more counts as 0. Only the first of the two sets is tested for the other id. 3. 0x51EA40, then for the tiles 10
   to the count the list of the set (0x51EAC0, whose result goes to the record at +0x10), then 0x51EAA0 (the three are not
   rebuilt); the block is freed. The EH frame only frees the block while an exception unwinds: it is not reproduced. */
void game::map::CTiling::BuildTileNeighbourLists()
{
    const int32_t setCount = GAME_VAR(int32_t, kTileCount) + 1;
    uint8_t *const block = static_cast<uint8_t *>(game_new(static_cast<uint32_t>(setCount) << 8));
    uint8_t *sets = nullptr;
    if (block != nullptr) {
        for (int32_t i = 0; i < setCount; ++i)
            reinterpret_cast<TileIdSet *>(block + i * 0x100)->Reset(0);
        sets = block;
    }
    const auto setOf = [&](uint32_t id) { return reinterpret_cast<TileIdSet *>(sets + id * 0x100); };
    const auto pairUp = [&](uint32_t a, uint32_t b) {
        TileIdSet *const set = setOf(a);
        if (!set->Contains(b)) {
            set->Add(b);
            setOf(b)->Add(a);
        }
    };
    const auto isTile = [](uint32_t word) { return word - 10u <= 0x7FF4u; };

    const int32_t last = GAME_VAR(int32_t, kGridWidth) - 1;
    for (int32_t row = 0; row < last; ++row) {
        int32_t index = GAME_VAR(int32_t, kGridWidth) * row;
        int32_t left = last;
        do {
            const uint32_t a = GAME_VAR(const uint16_t *, kTileIdGrids)[index];
            if (isTile(a)) {
                for (int32_t k = 0; k < 3; ++k) {
                    const int32_t offset = GAME_VAR(int32_t, 0x0086AD48 + 4 * k);
                    const uint32_t b = GAME_VAR(const uint16_t *, kTileIdGrids)[offset + index];
                    if (isTile(b) && b != a)
                        pairUp(a, b);
                }
            }
            uint32_t c = GAME_VAR(const uint16_t *, (kTileIdGrids + 4))[index];
            c = c >= 0x8000u ? 0 : c;
            if (isTile(c)) {
                for (int32_t k = 0; k < 3; ++k) {
                    const int32_t offset = GAME_VAR(int32_t, 0x0086AD48 + 4 * k);
                    uint32_t d = GAME_VAR(const uint16_t *, (kTileIdGrids + 4))[offset + index];
                    d = d >= 0x8000u ? 0 : d;
                    if (isTile(d) && d != c)
                        pairUp(c, d);
                }
            }
            ++index;
        } while (--left != 0);
    }

    ((void(CC_CDECL *)())0x0051EA40)();
    const int32_t tiles = GAME_VAR(int32_t, kTileCount);
    for (int32_t id = 10; id <= tiles; ++id) {
        TileIdSet *const set = setOf(static_cast<uint32_t>(id));
        set->value_ = static_cast<uint32_t>(id);
        const uint32_t list = ((uint32_t(CC_CDECL *)(TileIdSet *))0x0051EAC0)(set);
        *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(0x009041D0u) + static_cast<uint32_t>(id - 10) * 0x14u) = list;
    }
    ((void(CC_CDECL *)())0x0051EAA0)();
    game_delete(sets);
}

/* 0x5232F0 (cdecl (x, y), ret 0; the frame holds a ring of 0x1000 cells). The kind is the low nibble of the record of the tile
   of (x, y). 1. Of the six neighbours (0x86AD48) the excluded ones (bit 0 of 0x9A4140) are counted, the last with a kind (byte 1
   of 0x9A413C) above 8 gives the start direction; six or none ends the call. 2. The walk (at most 0x40000 steps) from (x, y)
   with the direction pairs at 0x5F7F68: an excluded cell with a kind of 8 or less ends the call; another excluded cell turns
   the direction on and counts one up; a cell of the same tile kind is stepped onto, turns the direction back and counts one
   down; another tile kind ends the call. Back at (x, y) with a negative count, 3. the outline is walked again from the start
   direction: at every excluded cell the excluded cells around it that have a kind above 8 and another tile kind are flooded
   (six packed offsets at 0x5F7FC8), each getting the kind as its tile word and the fog's slot 7, and the edge flags around the
   outline cell are updated; other cells are stepped onto, until (x, y) is reached. */
void game::map::CTiling::FillEnclosedArea(int32_t x, int32_t y)
{
    const auto tileKind = [](int32_t n) {
        return TileRecord::At(GAME_VAR(const uint16_t *, kTileIdGrids)[n]).Flags() & 0xFu;
    };
    const auto cellNumber = [](int32_t cx, int32_t cy) {
        return static_cast<int32_t>(static_cast<uint32_t>(GAME_VAR(int32_t, kGridWidth)) * static_cast<uint32_t>(cy) +
                                    static_cast<uint32_t>(cx));
    };
    const auto excluded = [](int32_t n) { return (GAME_VAR(const uint8_t *, kCellFlags)[n] & 1) != 0; };
    const auto deepKind = [](int32_t n) { return GAME_VAR(const uint8_t *, kCellRecords)[n * 4 + 1] > 8; };
    const int32_t *const directions = reinterpret_cast<const int32_t *>(static_cast<uintptr_t>(0x005F7F68u));
    const auto turnOn = [](int32_t d) { return d == 5 ? 0 : d + 1; };
    const auto turnBack = [](int32_t d) { return d != 0 ? d - 1 : 5; };

    const int32_t start = cellNumber(x, y);
    const uint32_t kind = tileKind(start);
    int32_t best = -1;
    int32_t count = 0;
    for (int32_t i = 0; i < 6; ++i) {
        const int32_t n = start + GAME_VAR(int32_t, 0x0086AD48 + 4 * i);
        if (excluded(n)) {
            ++count;
            if (deepKind(n))
                best = i;
        }
    }
    if (count >= 6 || best < 0)
        return;

    {
        int32_t d = turnOn(best);
        int32_t winding = 1;
        int32_t steps = 0;
        int32_t px = x;
        int32_t py = y;
        for (;;) {
            const int32_t nx = directions[d * 2] + px;
            const int32_t ny = directions[d * 2 + 1] + py;
            const int32_t n = cellNumber(nx, ny);
            if (excluded(n)) {
                if (!deepKind(n))
                    return;
                ++winding;
                d = turnOn(d);
            } else {
                if (tileKind(n) != kind)
                    return;
                --winding;
                px = nx;
                py = ny;
                d = turnBack(d);
                if (nx == x && ny == y)
                    break;
            }
            if (++steps >= 0x40000)
                return;
        }
        if (winding >= 0)
            return;
    }

    int32_t d = best;
    int32_t px = x;
    int32_t py = y;
    for (;;) {
        const int32_t nx = directions[d * 2] + px;
        const int32_t ny = directions[d * 2 + 1] + py;
        const int32_t n = cellNumber(nx, ny);
        if (excluded(n)) {
            if (tileKind(n) != kind) {
                uint32_t ring[0x1000];
                uint32_t head = 0;
                uint32_t tail = 1;
                ring[0] = (static_cast<uint32_t>(ny) << 16) + static_cast<uint32_t>(nx);
                do {
                    const uint32_t packed = ring[head];
                    const int32_t cy = static_cast<int32_t>(packed) >> 16;
                    const int32_t cx = static_cast<int32_t>(packed & 0xFFFFu);
                    const int32_t at = cellNumber(cx, cy);
                    head = (head + 1) & 0xFFFu;
                    if (excluded(at) && deepKind(at) && tileKind(at) != kind) {
                        GAME_VAR(uint16_t *, kTileIdGrids)[at] = static_cast<uint16_t>(kind);
                        CFogging *const fog = CFogging::Current();
                        ((void(CC_THISCALL *)(CFogging *, int32_t, int32_t, uint32_t))VFUNC(fog, 7))(fog, cx, cy, kind);
                        for (int32_t k = 0; k < 6; ++k) {
                            ring[tail] = packed + GAME_VAR(uint32_t, 0x005F7FC8 + 4 * k);
                            tail = (tail + 1) & 0xFFFu;
                        }
                    }
                } while (head != tail);
            }
            UpdateEdgeFlagsAround(nx, ny);
            d = turnOn(d);
        } else {
            px = nx;
            py = ny;
            d = turnBack(d);
            if (nx == x && ny == y)
                return;
        }
    }
}

void CC_CDECL S4R_CTiling_BuildTileNeighbourLists()
{
    game::map::CTiling::BuildTileNeighbourLists();
}

void CC_CDECL S4R_CTiling_FillEnclosedArea(int32_t x, int32_t y)
{
    game::map::CTiling::FillEnclosedArea(x, y);
}
