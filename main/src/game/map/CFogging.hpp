/* game/CFogging.hpp - part of the rebuilt S4_Main.exe
 *
 * CFogging: the fog of war of the local player. The object is the static at 0x81FE48 (constructed by the startup list through
 * the thunk S4R_CFogging_ctor, destroyed at exit); the pointer at 0x66063C points to it. The savegame writes it as "FOG".
 * The class derives from IFogging (the interface with the 20 slots of the exe's vtable, in its order). Only the fields and
 * methods that are rebuilt are named here. */
#pragma once

#include "game/RingStepTable.hpp"
#include "game/PlayerTeams.hpp"
#include "msvc6.h"
#include "game/map/FogCell.hpp"
#include "game/map/FogRevealNode.hpp"
#include "game/map/IFogging.hpp"

/* CFogging.cpp */

namespace game::map {

struct CFogging final : IFogging {
    /* the game's one object (the pointer at 0x66063C of the exe); zero until the startup list constructs it */
    static CFogging *Current()
    {
        alignas(8) static uint8_t storage[0x50];
        return reinterpret_cast<CFogging *>(storage);
    }
    /* the base dword of the heap block key (HeapBlockKeyOk, SetLifted); the name is a guess from those uses */
    static uint32_t &HeapBlockBase() { return reinterpret_cast<uint32_t &>(::game::PlayerTeams::State().setPlayerCount); }
    /* the count of the spread entries at 0x66E5D6 (Spread, ClearSectorLevels); the name is a guess */
    static uint16_t &SpreadCount() { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0x1Eu)); }
    /* the count of the sight ring at 0x66E5BE + 4 * ring (SightRing); the name is a guess */
    static uint16_t &SightRingCount(uint32_t ring) { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0x06u) + 4u * ring); }

    /* the vptr is the IFogging base's (+0x00) */
    uint8_t   keepLoadedGrid; /* +0x04: set by the save read, so that the update leaves the read grid; cleared by
                                      Reset and ResetFogging */
    uint8_t   pad05[3];
    FogCell  *cells;         /* +0x08: the fog grid, cellWidth x cellWidth cells. Reset clears it; with no grid no
                                cell is visible (IsCellVisible returns false) */
    uint8_t  *cellLevels;    /* +0x0C: a byte per cell, same layout as FogCell::state (bits 0-2 and 3-5). The
                                update (0x51ACD0) copies it into the grid: grid bits 0-2 = bits 3-5 of this byte,
                                grid bits 3-5 = bits 3-5 of this byte, grid bits 6-7 kept. Reset clears it. */
    int       ruleMode;      /* +0x10: the fog rule of IsCellVisible (FogRule) */
    int       sliceStep;     /* +0x14: the time-slice step of the mode switch (0x51b130): the row slices and the
                                counter; cleared by Reset and by the update */
    int       objectCursor;  /* +0x18: the next index of the object table for ObjectSightPass (0x51a920) */
    int       switchCounter; /* +0x1C: FogRuleSwitchOnCounter switches to the current level at 15 */
    int       firstChangedRow; /* +0x20: the lowest row that RefreshRows changed (starts from this value) */
    int       lastChangedRow;     /* +0x24: FogRuleSwitchOnRow uses the current level below this row; RefreshRows sets it
                                to the last row with a changed cell */
    void     *heapBlock28;   /* +0x28: heap block (freed by Reset) */
    void     *heapBlock2C;   /* +0x2C: heap block (freed by Reset) */
    uint32_t  heapCheckRuns; /* +0x30: counts the mode switch's valid heap-block checks; cleared by the update */
    uint8_t   landExploredCheckEnabled;        /* +0x34 */
    char      pad35[0x38 - 0x35];
    uint32_t  exploredCheckColumn;   /* +0x38: the sector column of the sweep (CheckLandExplored, 0x51a470); cleared by EnableLandExploredCheck */
    int       exploredCheckRow;   /* +0x3C: the sector row; IsLandExplored compares it with the width / 16 (0x51a450) */
    uint8_t   byte40;        /* +0x40: set by the constructor (Construct): the high byte of the object's address */
    char      pad41[0x44 - 0x41];
    struct FogRevealNode *revealList; /* +0x44: sentinel head of a circular list of reveal records (see FogRevealNode) */
    uint32_t  revealCount;   /* +0x48: number of records in revealList */
    uint8_t   alliesDontRevealFog; /* +0x4C: when set, only the local player's own things reveal fog */
    uint8_t   alliesDontRevealFogRequested; /* +0x4D: the value alliesDontRevealFog takes next */
    uint8_t   alliesSettingChanged; /* +0x4E */

    /* 0x51a2a0 (thiscall, no arguments, returns this): placement new of CFogging at the object's storage. The constructor
       zeroes the fields below and makes the reveal list empty (its head is one heap node). */
    static CFogging *Construct(void *storage);
    CFogging();
    /* 0x51a250 (thiscall, ret 0): the destructor body (the static object's atexit thunk calls it): frees the reveal
       records and the list head. The grid and the heap blocks are not freed here. */
    ~CFogging();

    /* 0x51ad90 (ret 0): clears the state, frees the two heap blocks (the game's free, 0x5AFEF6) and the flags */
    __attribute__((noinline)) void Reset() override;
    /* 0x51ad30 (ret 8): Reset, then the grid and the level array are attached. Each heap block (8 bytes) is
       allocated when missing, and the first two dwords of both blocks are cleared. */
    __attribute__((noinline)) void AttachGrid(FogCell *grid, uint8_t *levels) override;
    /* 0x51b630 (ret 8): whether the cell (x, y) is visible for the local player. The grid is cellWidth cells wide
       (the width at 0x6829A8, see CFogging.cpp). */
    __attribute__((noinline)) bool IsCellVisible(int x, int y) override;
    /* 0x51ab30 (ret 8): the rows from startRow to endRow (exclusive), in groups of eight cells. The level byte of each
       cell takes its primary level and the primary shifted by three, with bits 6-7 from the saturated level + 0x40 when
       the secondary level equals the primary shifted. A group whose cells all get 0xC0 leaves the grid as it is; the
       others give the grid state min(secondary of the level, max(0x38 or 0x18, current level of the grid)) plus the kept
       bits and the grid's current level >> 3. A row with a changed cell sets firstChangedRow (minimum) and lastChangedRow. */
    void RefreshRows(int startRow, int endRow);
    /* 0x51b130 (vfunc 0x14, ret 0): one step of the fog switch, by ruleMode: the row rule (2) and the counter rule (1).
       The steps run once per tick; the row rule ends after 8 steps and the counter rule after 32. */
    __attribute__((noinline)) void SwitchMode() override;
    /* the two steps of SwitchMode (the bodies of the original's branches) */
    void SwitchRowStep();
    void SwitchCounterStep();
    /* 0x51a470 (ret 0): sweeps the sectors from (exploredCheckColumn, exploredCheckRow) on, each with IsSectorExplored, until one fails or
       the rows run out. Only when landExploredCheckEnabled is set. */
    void CheckLandExplored();
    /* 0x51a4c0 (ret 8): whether the sector (col, row) passes. The radius is the smaller distance to the map edge (in
       sectors, including the sector itself): a radius of 2 or less passes. Otherwise the cells of the sector that are not hidden by the ground type
       and the flag bit count when their current level is above 0x18, and the scan fails when the count reaches the
       limit min((11 - radius) * 16, 0x50). */
    bool IsSectorExplored(int col, int row);
    /* 0x51a7a0 (ret 8): clears bits 3-5 of cellLevels for the cells of rows startRow to endRow (exclusive). */
    void ClearSecondaryRows(int startRow, int endRow);
    /* 0x51b750 (vfunc 0, stdcall: this, stream): the save read. The grid bytes are or'ed into the cell states, the reveal
       records replace the list, then the flags follow (alliesDontRevealFog and its request from a 0/1 dword, tag 0x6eabcb07 only). The stream is
       io::stream::CMemStream (slots: 0 read, 1 index in a range, 3 expected dword, 4 bytes, 5/6 dwords). */
    void CC_STDCALL ReadState(void *stream) override;
    /* 0x51b8d0 (vfunc 1, stdcall: this, stream): the save write, the mirror of ReadState (grid states &0x3f, the records,
       alliesDontRevealFogRequested, the end dword 0x6eabcbff). */
    void CC_STDCALL WriteState(void *stream) override;
    /* 0x51a650 (ret 4): every cell gets the same level: 7 (fogged) for a zero argument, 0 (visible) otherwise.
       The grid's bits 6-7 are kept. */
    void FillLevels(int arg) override;
    /* 0x51a310 / 0x51a320 (ret 4): bits 0-2 / bits 3-5 of cellLevels[index] (the cell index, not x and y) */
    uint32_t CellLevelsPrimary(int index) override;
    uint32_t CellLevelsSecondary(int index) override;
    /* 0x51a340 / 0x51a360 (ret 4): bits 0-2 / bits 3-5 of cells[index].state */
    uint32_t GridPreviousLevel(int index) override;
    uint32_t GridCurrentLevel(int index) override;
    /* 0x51a380 (ret 0): whether the fog is lifted: the first heap block exists and bit 0 of its key is set, which is the
       lowest bit of the value given to SetLifted */
    bool IsLifted() override;
    /* 0x51a3a0 (ret 4): lifts the fog or resumes its updates: writes the key of the first heap block from the map
       width, the global at 0x8076c8 and the value; the second dword of the block is derived from the first. While
       lifted, the next mode switch passes clear the current levels and then stop updating the grid; cells seen
       meanwhile stay explored. */
    void SetLifted(FogLift lift) override;
    /* 0x51a3f0 (ret 4): sets alliesDontRevealFogRequested to the argument (the low byte); alliesSettingChanged is set when it changes */
    void SetAlliesDontRevealFog(uint32_t value) override;
    /* 0x51a410 (ret 0): alliesDontRevealFog takes alliesDontRevealFogRequested, keepLoadedGrid and alliesSettingChanged are cleared, then the update (vfunc 4) runs */
    void ResetFogging() override;
    /* 0x51a430 (ret 4): landExploredCheckEnabled takes the argument (the low byte); exploredCheckColumn and exploredCheckRow are cleared */
    void EnableLandExploredCheck(uint32_t value) override;
    /* 0x51a450 (ret 0): the sector row has reached the map width / 16 */
    bool IsLandExplored() override;
    /* 0x51b6c0 (ret 0x10): appends a reveal record (x, y, untilTick, level) when the local player's bit of the
       owner table is set for the bit (1 << level) >> 1. The record goes to the end of revealList and revealCount grows. */
    void AddRevealRecord(uint32_t x, uint32_t y, uint32_t untilTick, uint32_t level) override;
    /* 0x51a6e0 (ret 8): for each of the table entries (dx, dy, level) at 0x66E6F0 (the count is the word at 0x66E5D6),
       the cell at (x + dx, y + dy) gets its primary level lowered to level when its primary is higher. */
    void Spread(int x, int y);
    /* 0x51b4c0 (ret 0xC): the stamp at (x, y) for the level (the owner test uses the bit (1 << level) >> 1).
       When the local player's bit is set, a cell with a primary level is cleared and spread (Spread). Otherwise the cell
       with a primary below 3 gets 3, and each of the 19 neighbours (table at 0x66E6EC) with a primary takes the level of
       the first table entry (0x66E6F0) whose cell has primary 0, or 3. */
    __attribute__((noinline)) void Stamp(int x, int y, uint32_t level) override;
    /* 0x51a7d0 (ret 0xC): the sight rings around (x, y). First, the cells of the table at 0x66E6EC (count word at
       0x66E5BE + 4 * ring, plus one) lose their secondary level. Then six rings (ring + 1 .. ring + 6) give their cells
       the secondary level 8 * (ring index), lowering only cells above it. Cells outside the map are skipped. */
    void SightRing(int x, int y, uint32_t ring);
    /* 0x51a920 (ret 4): one of the 32 passes of the sight update. The objects with indices from objectCursor to a
       limit ((count + 31) / 32 * (arg + 1), at most count) each give their sight ring (SightRing) when the owner test
       passes. The cursor ends at limit + 1 (and is reset to 0 for arg <= 0). */
    void ObjectSightPass(int arg);
    /* one object of ObjectSightPass: the type byte at +0x0A selects the level (see the .cpp) */
    void ObjectSight(game::simulation::ObjectBase *obj, uint32_t owner);
    /* 0x51ade0 (ret 0): fills cellLevels with 7 (fogged), then clears the levels of the cells whose tile record bit the
       owner has (phase 1, per 16x16 block with its table byte at 0x832828 set for the owner), then lowers the
       neighbours of the cells that are still 0 to 1 and spreads them with the table entries from index 6 (phase 2). */
    void ClearSectorLevels();
    /* 0x51a760 (ret 8): for the cells from start * W to end * W, cellLevels[i] = (level & 7) | (level << 3). */
    void CopyLevelRows(int start, int end);
    /* 0x51acd0 (ret 0): the same transform as CopyLevelRows for every cell, and the grid state of each cell takes
       bits 0-2 and 3-5 from the secondary level (bits 6-7 are kept). */
    void CopyLevelsToGrid();
    /* 0x51b080 (vfunc 4, ret 0): the fog update: the grid is recomputed (ClearSectorLevels, CopyLevelRows over the
       whole map, 32 ObjectSightPass calls), the grid is copied when keepLoadedGrid is clear, the fade step is sent to GfxEngine
       when set, the rule becomes FogRuleSwitchOnCounter with the counters cleared, and the heap blocks are refreshed. */
    __attribute__((noinline)) void Update() override;
};
static_assert(offsetof(CFogging, keepLoadedGrid) == 0x04, "CFogging::keepLoadedGrid");
static_assert(offsetof(CFogging, cells) == 0x08, "CFogging::cells");
static_assert(offsetof(CFogging, ruleMode) == 0x10, "CFogging::ruleMode");
static_assert(offsetof(CFogging, sliceStep) == 0x14, "CFogging::sliceStep");
static_assert(offsetof(CFogging, switchCounter) == 0x1C, "CFogging::switchCounter");
static_assert(offsetof(CFogging, lastChangedRow) == 0x24, "CFogging::lastChangedRow");
static_assert(offsetof(CFogging, heapBlock28) == 0x28, "CFogging::heapBlock28");
static_assert(offsetof(CFogging, heapBlock2C) == 0x2C, "CFogging::heapBlock2C");
static_assert(offsetof(CFogging, byte40) == 0x40, "CFogging::byte40");
static_assert(offsetof(CFogging, alliesDontRevealFog) == 0x4C, "CFogging::alliesDontRevealFog");
static_assert(offsetof(CFogging, landExploredCheckEnabled) == 0x34, "CFogging::landExploredCheckEnabled");
static_assert(offsetof(CFogging, exploredCheckColumn) == 0x38, "CFogging::exploredCheckColumn");
static_assert(offsetof(CFogging, exploredCheckRow) == 0x3C, "CFogging::exploredCheckRow");
static_assert(offsetof(CFogging, revealList) == 0x44, "CFogging::revealList");
static_assert(offsetof(CFogging, revealCount) == 0x48, "CFogging::revealCount");
static_assert(sizeof(IFogging) == 0x04, "IFogging: the vptr only");
static_assert(sizeof(CFogging) == 0x50, "the storage of CFogging::Current()");
}

void CC_THISCALL S4R_CFogging_Reset(game::map::CFogging *self);
void CC_THISCALL S4R_CFogging_AttachGrid(game::map::CFogging *self, game::map::FogCell *grid, uint8_t *levels);
void CC_THISCALL S4R_CFogging_RefreshRows(game::map::CFogging *self, int startRow, int endRow);
void CC_THISCALL S4R_CFogging_SwitchMode(game::map::CFogging *self);
void CC_THISCALL S4R_CFogging_CheckLandExplored(game::map::CFogging *self);
bool CC_THISCALL S4R_CFogging_IsSectorExplored(game::map::CFogging *self, int col, int row);
void CC_THISCALL S4R_CFogging_ClearSecondaryRows(game::map::CFogging *self, int startRow, int endRow);
void CC_STDCALL S4R_CFogging_ReadState(game::map::CFogging *self, void *stream);
void CC_STDCALL S4R_CFogging_WriteState(game::map::CFogging *self, void *stream);
game::map::CFogging *CC_THISCALL S4R_CFogging_ctor(game::map::CFogging *self);
/* 0x51a6a0 (stdcall, ret 0x10): the row slice helper of the mode switch (see SliceRows in CFogging.cpp) */
void CC_STDCALL S4R_CFogging_SliceRows(int index, int count, int *start, int *end);
void CC_THISCALL S4R_CFogging_Destruct(game::map::CFogging *self);
bool CC_THISCALL S4R_CFogging_IsCellVisible(game::map::CFogging *self, int x, int y);
void CC_THISCALL S4R_CFogging_FillLevels(game::map::CFogging *self, int arg);
uint32_t CC_THISCALL S4R_CFogging_CellLevelsPrimary(game::map::CFogging *self, int index);
uint32_t CC_THISCALL S4R_CFogging_CellLevelsSecondary(game::map::CFogging *self, int index);
uint32_t CC_THISCALL S4R_CFogging_GridPreviousLevel(game::map::CFogging *self, int index);
uint32_t CC_THISCALL S4R_CFogging_GridCurrentLevel(game::map::CFogging *self, int index);
bool CC_THISCALL S4R_CFogging_IsLifted(game::map::CFogging *self);
void CC_THISCALL S4R_CFogging_SetLifted(game::map::CFogging *self, uint32_t lift);
void CC_THISCALL S4R_CFogging_SetAlliesDontRevealFog(game::map::CFogging *self, uint32_t value);
void CC_THISCALL S4R_CFogging_ResetFogging(game::map::CFogging *self);
void CC_THISCALL S4R_CFogging_EnableLandExploredCheck(game::map::CFogging *self, uint32_t value);
bool CC_THISCALL S4R_CFogging_IsLandExplored(game::map::CFogging *self);
void CC_THISCALL S4R_CFogging_AddRevealRecord(game::map::CFogging *self, uint32_t x, uint32_t y, uint32_t untilTick, uint32_t level);
void CC_THISCALL S4R_CFogging_Spread(game::map::CFogging *self, int x, int y);
void CC_THISCALL S4R_CFogging_Stamp(game::map::CFogging *self, int x, int y, uint32_t level);
void CC_THISCALL S4R_CFogging_SightRing(game::map::CFogging *self, int x, int y, uint32_t ring);
void CC_THISCALL S4R_CFogging_ObjectSightPass(game::map::CFogging *self, int arg);
void CC_THISCALL S4R_CFogging_ClearSectorLevels(game::map::CFogging *self);
void CC_THISCALL S4R_CFogging_CopyLevelRows(game::map::CFogging *self, int start, int end);
void CC_THISCALL S4R_CFogging_CopyLevelsToGrid(game::map::CFogging *self);
void CC_THISCALL S4R_CFogging_Update(game::map::CFogging *self);
