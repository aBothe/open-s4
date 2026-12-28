/* game/ai/CAIResourceMap.hpp - the AI's resource map: the blocks of 16 by 16 cells over the map (the block count is the map width
   shifted right by 4, the grid is n by n blocks). No RTTI: the class name is a guess from the source file named in the debug
   report of its init (AI_ResourceMap.cpp, the message "CInit(): Invalid map width or height!").
   The globals it sets (the names are not known yet; the addresses are the original's):
     0x6829A8 (read): the map width in cells;
     0x7DA8D8 .. 0x7DA918: 16 dwords and a word, cleared;
     0x7DA91C: the map width (a copy);
     0x7DA928 .. 0x805E28: 0xAD40 dwords, cleared (the table of the blocks);
     0x805E28: ceil((n * n + 0x2F) / 48), n = the block count;
     0x805E2C: -1;
     0x805E3C: the block count n (the same global the cell-weight move reads as its column limit);
     0x805EB4, 0x805EB8, 0x805EBC: 0;
     0x805EC0: 1 when the init has finished (0 after Stop).
   Rebuilt: Init (0x50E280), Stop (0x50E880: the reset of 0x805EC0, called by CAIMain::Stop), SetupConstants (0x50DFD0: the
   constants at 0x805E74 .. 0x805E98) and Block (0x50E390, the per-block histogram of the first loop). The callee 0x50E430 (the second pass) and
   0x50E530 (TestBlock) and 0x50E6A0 (MarkBlock) are rebuilt as members too. */
#ifndef S4R_CAIRESOURCEMAP_HPP
#define S4R_CAIRESOURCEMAP_HPP

#include "msvc6.h"

namespace game::ai {

class CAIResourceMap {
public:
    /* 0x50E280 (cdecl, no arguments, ret 0): the reset of the globals above, the block count from the width, and the two passes
     * over the blocks (see the .cpp). A width above 0x400, or not a multiple of 16, is reported to BB_Support and stops the init
     * (the breakpoint after a report that answers 1 is kept). Static: it does not use this. */
    static void Init();
    /* 0x50E880 (cdecl, no arguments, ret 0): clears the ready flag 0x805EC0. Called by CAIMain::Stop. Static. */
    static void Stop();
    /* 0x50DFD0 (cdecl, no arguments, ret 0): the constants at 0x805E74 .. 0x805E98. Static. */
    static void SetupConstants();
    /* 0x50E390 (cdecl, two arguments x and y, the block; ret 0): the nibble histogram of the 16 by 16 block, eight words stored at
     * 0x7DB3A8 + 42 * (y * 64 + x). Static. */
    static void Block(int x, int y);
    /* 0x50EAC0 (cdecl, two arguments x and y in cells, ret 0): the block's record byte before and after the block work and test;
     * the threshold 0x805E2C is set to -1 when the byte crosses it. Static. */
    static void CheckBlockThreshold(int32_t x, int32_t y);
    /* 0x50E430 (cdecl, two arguments x and y, ret 0): the second pass for the block (x, y). Does nothing unless x and y are below 64
     * (unsigned). Else the eight words of the 3 by 3 neighbourhood (cells y - 1 .. y + 1; a neighbour's x must be below 64, its row is
     * not checked) are summed; the low words go to words 8..15 of the centre's record, and the byte +0x28 of the centre gets the OR of
     * the byte +0x27 of the neighbours. Static. */
    static void SumNeighbours(int x, int y);
    /* 0x50E530 (cdecl, two arguments x and y, ret 0; the result in al): the 16 by 16 cells of the block are classified by the high
     * nibble of their byte +1 (counts of 0x00, 0x40, 0x50, 0x60, 0x70, 0x80); the mask of the block goes to the byte +0x27 of its record.
     * Returns whether the count of 0x00 cells is not 256. Static. */
    static uint8_t TestBlock(int x, int y);
    /* 0x50E6A0 (cdecl, two arguments x and y, ret 0): the 16 by 16 cells of the block are histogrammed by the threshold table at
     * 0x805E74 (edge gradient of the byte +0 values, when the cell's flags allow it). Seven bytes go to the record at +0x20 and the
     * row byte at 0x7DA8D8 + y is set when the first bucket is not empty. Static. */
    static void MarkBlock(int x, int y);
    /* 0x50EB40 (cdecl, one argument: the threshold; plain ret; the count in eax): a threshold of zero or below gives n * n
     * (n = 0x805E3C). Else, when it equals the cached threshold 0x805E2C the cached count 0x805EB4 is returned. Otherwise every
     * row byte at 0x7DA8D8 + row that is set is looked at: its 0x2A-byte records (n of them, from 0x7DB3C8 + 0xA80 * row) are summed
     * and the records whose byte +0 is at or above the threshold are counted; a row whose sum is 0 is cleared. The threshold and the
     * count are stored in 0x805E2C and 0x805EB4. Static. */
    static int32_t CountAtOrAbove(int32_t threshold);

    /* the globals of the map above, as accessors (the names are guesses from their use, see the header comment) */
    /* 0x805E3C: the block count n (int32; the cell-weight move reads it as its column limit) */
    static int32_t &BlockCount() { return GAME_VAR(int32_t, EXE_ADDRESS(0x00805E3C)); }
    /* 0x805E2C: the cached threshold of CountAtOrAbove, -1 when none (int32) */
    static int32_t &CachedThreshold()
    {
        static int32_t value;
        return value;
    }
    /* 0x805EB4: the cached count of CountAtOrAbove for CachedThreshold (int32) */
    static int32_t &CachedCount() { return GAME_VAR(int32_t, EXE_ADDRESS(0x00805EB4)); }
    /* 0x805E74 + 4 * i: the bucket limits of the histogram (16 dwords; SetupConstants sets 7, and 1, 2, 3, 4 at entries 1, 4, 9, 2) */
    static uint32_t &BucketLimit(uint32_t i) { return GAME_VAR(uint32_t, EXE_ADDRESS(0x00805E74) + 4 * i); }
    /* 0x805EC0: the ready flag (1 after Init, 0 after Stop) */
    static uint32_t &ReadyFlag() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x00805EC0)); }
    /* 0x805E28: the run count of StepCursor (int32 readers; Init stores it as uint32) */
    static int32_t &StepCount()
    {
        static int32_t value;
        return value;
    }
    /* 0x805EBC and 0x805EB8: the StepCursor position x and y (int32 readers) */
    static int32_t &CursorX() { return GAME_VAR(int32_t, EXE_ADDRESS(0x00805EBC)); }
    static int32_t &CursorY() { return GAME_VAR(int32_t, EXE_ADDRESS(0x00805EB8)); }
    /* 0x7DA91C: the copy of the map width that Init stores (int32) */
    static int32_t &WidthCopy() { return GAME_VAR(int32_t, EXE_ADDRESS(0x007DA91C)); }
    /* 0x7DA918: a word that Init clears; its use is not known */
    static uint16_t &ClearedWord() { return GAME_VAR(uint16_t, EXE_ADDRESS(0x007DA918)); }
    /* 0x7DA8D8 + row: the row flag bytes (set by MarkBlock, read and cleared by CountAtOrAbove; the row is the block row) */
    static uint8_t &RowFlag(uint32_t row) { return reinterpret_cast<uint8_t *>(EXE_ADDRESS(0x007DA8D8u))[row]; }
    /* 0x7DA8D8 + 4 * i: the dwords that Init clears (the row flags area, sixteen of them) */
    static uint32_t &RowFlagDword(uint32_t i) { return reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x007DA8D8u))[i]; }
};

}

/* hook entry points (CAIResourceMap.cpp) */
int32_t CC_CDECL S4R_CAIResourceMap_CountAtOrAbove(int32_t threshold); /* 0x50EB40 (cdecl, ret 0; eax = the count) */
void CC_CDECL S4R_CAIResourceMap_Init();           /* 0x50E280 (ret 0) */
void CC_CDECL S4R_CAIResourceMap_Stop();           /* 0x50E880 (ret 0) */
void CC_CDECL S4R_CAIResourceMap_SetupConstants(); /* 0x50DFD0 (ret 0) */
void CC_CDECL S4R_CAIResourceMap_Block_50E390(int x, int y); /* 0x50E390 (ret 0) */
void CC_CDECL S4R_CAIResourceMap_CheckBlockThreshold(int32_t x, int32_t y); /* 0x50EAC0 (ret 0) */
void CC_CDECL S4R_CAIResourceMap_SumNeighbours_50E430(int x, int y); /* 0x50E430 (cdecl, ret 0) */
uint8_t CC_CDECL S4R_CAIResourceMap_TestBlock(int x, int y);       /* 0x50E530 (cdecl, ret 0; al) */
void CC_CDECL S4R_CAIResourceMap_MarkBlock(int x, int y);          /* 0x50E6A0 (cdecl, ret 0) */

#endif
