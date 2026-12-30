/* game/map/CTilingBlock.hpp - the object at 0x8348C0 (a plain global, no vtable): the work tables of one 16 x 16 block of
   cells. Its caller is the block loop that RebuildSectors runs (0x52033E). The indices of its tables are not checked, as in
   the original (an overrun goes into the next table). */
#ifndef S4R_GAME_MAP_CTILINGBLOCK_HPP
#define S4R_GAME_MAP_CTILINGBLOCK_HPP

#include "game/map/CTilingState.hpp"
#include "msvc6.h"

namespace game::map {

class CTilingBlock {
public:
    /* the block object at 0x8348C0 */
    static CTilingBlock *Instance() { return reinterpret_cast<CTilingBlock *>(::game::map::CTilingState::Instance().blockObject); }

    /* 0x51F850 (thiscall, two stack arguments, ret 8): fills the 16 x 16 cell words of the block at tile
       (blockX + column, blockY + row). Each tile takes its owner nibble, its kind from table 0x681CF8 and the two flag bits
       from the argument pair. */
    void Build(int32_t blockX, int32_t blockY);

    /* 0x51F980 (thiscall, two stack arguments, ret 8): the same block with a different rule. A tile whose flag byte is
       set gets -1. Otherwise a tile gets -1 when a neighbour offset from the table at 0x83DAE0 (after a -1 tile) or
       from the index table at 0x5F91A0 (after a stored tile) is flagged; the rest store the argument flags. */
    void BuildFlagged(int32_t blockX, int32_t blockY);

    /* 0x51F7E0 (thiscall, one stack argument, ret 4): for the first words[5] entries (the count at +0x14), an entry
       at +0xC18 + 0x100 * i that is greater than zero gets the argument plus the counter at +0x8C18 (the counter then
       goes up); other entries get zero. The results go to the array at +0x8C1C. */
    void AssignIndices(uint32_t base);

    /* 0x51F720 (thiscall, two stack arguments, ret 8): joins the node p1 to the node p2. Both nodes get the lower of
       their two labels, and the members of the other label's list move to it. */
    void Join(int32_t p1, int32_t p2);

    /* 0x51FD80 (cdecl, no arguments, plain ret): labels the runs of equal cells of the 16 x 16 block into the grid at +0x418. */
    static void LabelComponents();

    /* 0x5200B0 (cdecl, one stack argument, plain ret): the pass after the labels. The argument is the grid (0 or 1, the
       pointer at 0x9A4124 + 4 * pass). It first takes AssignIndices with the tile count + 1 (the tile count at 0x869D3C),
       then ReserveTiles with the counter at +0x8C18. Then every cell of the block gets the record index of its label
       (+0x8C1C + 4 * entry) in the uint16 grid, and every entry with a list (+0xC18 + 0x100 * i) gets its record at
       0x9040F8: the flags are the kind from the table at 0x8352D8 (of the first list item) with the cell count (0..0x100)
       in bits 13..21, and the position is the centre of the entry's cells, moved to a neighbour by FindNeighbour.
       The centre divides by the cell count without a check, as the original does (an empty entry with a list would
       fault there too). */
    static void Publish(uint32_t pass);

    /* 0x51FB50 (cdecl, no arguments, plain ret): sets the count word (+0) of the 128 lists at +0xC18 + 0x100 * i to zero. */
    static void ClearLists();

private:
    /* helpers for the object's tables, shared by the routines of this class */
    static int32_t NewEntry(int32_t value);
    static void ListPush(int32_t list, int32_t item);
    static void CloseRun(int32_t node);
    static void CloseRunIfOpen(int32_t node);

public:

    /* one list per record: the entries joined into it */
    struct RecordList {
        int32_t count;
        int32_t entries[63];
    };
    /* the sums Publish takes per record: the cell count (bits 20 and up) with the column sum (low 20 bits), and the row sum */
    struct CentreSum {
        int32_t countAndColumns;
        int32_t rows;
    };

    int32_t    blockX;
    int32_t    blockY;
    int32_t    ownerlessCells;     /* the cells that took the owner-flag branch of Build */
    int32_t    blockedCells;       /* the cells set to -1 */
    int32_t    entryCount;
    int32_t    recordCount;
    uint32_t   cells[256];         /* 16 * row + column */
    int32_t    labels[256];        /* 16 * row + column: the entry of the cell, -1 for none */
    int32_t    entryRecords[128];  /* by entry: its record, -1 while open */
    int32_t    entryValues[128];   /* by entry: the cell word of its run */
    RecordList records[128];
    int32_t    indexCount;
    uint32_t   recordIndices[128]; /* by record: the tile record index, 0 for none */
    CentreSum  centreSums[128];
};

static_assert(offsetof(CTilingBlock, ownerlessCells) == 0x8, "CTilingBlock::ownerlessCells");
static_assert(offsetof(CTilingBlock, entryCount) == 0x10, "CTilingBlock::entryCount");
static_assert(offsetof(CTilingBlock, recordCount) == 0x14, "CTilingBlock::recordCount");
static_assert(offsetof(CTilingBlock, cells) == 0x18, "CTilingBlock::cells");
static_assert(offsetof(CTilingBlock, labels) == 0x418, "CTilingBlock::labels");
static_assert(offsetof(CTilingBlock, entryRecords) == 0x818, "CTilingBlock::entryRecords");
static_assert(offsetof(CTilingBlock, entryValues) == 0xA18, "CTilingBlock::entryValues");
static_assert(offsetof(CTilingBlock, records) == 0xC18, "CTilingBlock::records");
static_assert(offsetof(CTilingBlock, indexCount) == 0x8C18, "CTilingBlock::indexCount");
static_assert(offsetof(CTilingBlock, recordIndices) == 0x8C1C, "CTilingBlock::recordIndices");
static_assert(offsetof(CTilingBlock, centreSums) == 0x8E1C, "CTilingBlock::centreSums");
static_assert(sizeof(CTilingBlock) == 0x921C, "CTilingBlock");

} // namespace game::map

void CC_THISCALL S4R_CTilingBlock_Build(game::map::CTilingBlock *self, int32_t blockX, int32_t blockY);
void CC_THISCALL S4R_CTilingBlock_BuildFlagged(game::map::CTilingBlock *self, int32_t blockX, int32_t blockY);
void CC_THISCALL S4R_CTilingBlock_AssignIndices(game::map::CTilingBlock *self, uint32_t base);
void CC_THISCALL S4R_CTilingBlock_Join(game::map::CTilingBlock *self, int32_t p1, int32_t p2);
void CC_CDECL S4R_CTilingBlock_LabelComponents();
void CC_CDECL S4R_CTilingBlock_Publish(uint32_t pass);
void CC_CDECL S4R_CTilingBlock_ClearLists();

#endif
