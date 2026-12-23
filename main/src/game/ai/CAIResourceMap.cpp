/**
 * @file CAIResourceMap.cpp
 * @brief game::ai::CAIResourceMap: the AI's resource map (Init 0x50E280, Stop 0x50E880, SetupConstants 0x50DFD0)
 * @details
 *   Init (0x50E280, cdecl, static; the class game::ai::CAIResourceMap in CAIResourceMap.hpp): clears the tables, sets
 *   the block count n = width >> 4 and 0x805E28 = (n*n+0x2F)/48, then two passes over the blocks through 0x50E390,
 *   0x50E530, 0x50E6A0 and 0x50E430. The width check reports through BB_Support. CAIMain::Start calls it.
 *   Stop (0x50E880, cdecl, static): clears the ready flag at 0x805EC0; called from CAIMain::Stop.
 *   SetupConstants (0x50DFD0, cdecl, static): sets the 16 dwords at 0x805E74 to 7 and four constants; called from Init.
 *   The callees stay original, behind the macros above.
 *   Verification: checkrets 0 mismatches; romans1 and dark-test A/B identical for all three (the original run with the
 *   hook skipped). Stop's runtime path is not reached by the seed traces. The random map gives 27 CRASH lines
 *   (0xE06D7363) with Init.
 */
#include "msvc6.h"
#include "game/ai/CAIResourceMap.hpp"
#include "game/map/Landscape.hpp"

namespace {

#define FUN_0050E530_Test        ((uint8_t (CC_CDECL *)(int, int))0x0050E530)         /* ret 0: (x, y); the result is in al */
#define FUN_0050E6A0_Block       ((void (CC_CDECL *)(int, int))0x0050E6A0)            /* ret 0: (x, y), run when the test is set */

/* BBSupportDbgReport (stdcall, the import at 0x5C1054): (int, const char *, unsigned, const char *); it answers an int */
#define BBSupportDbgReport_Import ((int (CC_STDCALL *)(int, const char *, unsigned, const char *))IAT_PTR(0x005C1054))

} /* namespace */

namespace game::ai {

/* 0x50E390 (cdecl, two arguments x and y, the block; ret 0): the 16 by 16 bytes of the block at (x * 16, y * 16) of the byte grid
 * at 0x681E0C (rows of the width at 0x6829A8) make a histogram: each byte adds its low nibble to the bucket of its high nibble
 * (16 dwords, zeroed first; the rows and columns are visited in order). Then the low words of buckets 0 to 7 are stored as eight
 * words at 0x7DB3A8 + 42 * cell, with cell = y * 64 + x (the 42 bytes are 21 words per cell; the words after the eighth are not
 * written here). Static: it does not use this. */
void CAIResourceMap::Block(int x, int y)
{
    uint32_t buckets[16] = {};
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint8_t *grid = game::map::Landscape::Get().LevelBytes();

    uint32_t pos = static_cast<uint32_t>(y) * 16u * width + static_cast<uint32_t>(x) * 16u;
    for (int row = 0; row < 16; ++row) {
        for (int col = 0; col < 16; ++col) {
            const uint32_t b = grid[pos];
            buckets[b >> 4] += b & 0xF;
            ++pos;
        }
        pos += width - 16u;
    }

    const uint32_t cell = static_cast<uint32_t>(y) * 64u + static_cast<uint32_t>(x);
    uint16_t *dst = reinterpret_cast<uint16_t *>(0x007DB3A8u + cell * 42u);
    for (int i = 0; i < 8; ++i)
        dst[i] = static_cast<uint16_t>(buckets[i]);
}

/* 0x50E430 (cdecl, two arguments x and y, ret 0): the second pass. Only when x < 64 and y < 64 (unsigned compares). The 3 by 3
 * neighbourhood is walked row by row (dy = -1, 0, 1; the row is not range checked, so y = 0 reads the records before the table, as the
 * original does), dx = -1, 0, 1 with x + dx below 64 (unsigned). Each neighbour record is 42 bytes at 0x7DB3A8 + 42 * cell; its eight
 * words (0 .. 7) are added into eight 32-bit sums, and its byte +0x27 is ORed into a flag. The centre record gets the low words of the
 * sums at +0x10 (eight words) and the flag at +0x28. The original's frame keeps the sums and the flag in a local area; no SEH frame. */
void CAIResourceMap::SumNeighbours(int x, int y)
{
    if (static_cast<uint32_t>(x) >= 0x40u || static_cast<uint32_t>(y) >= 0x40u)
        return;

    uint32_t sums[8] = {};
    uint32_t flagBits = 0;
    const uint32_t centre = static_cast<uint32_t>(y) * 64u + static_cast<uint32_t>(x);
    uint32_t rowBase = centre - 64u;
    for (int row = 0; row < 3; ++row) {
        for (int32_t dx = -1; dx <= 1; ++dx) {
            if (static_cast<uint32_t>(x) + static_cast<uint32_t>(dx) >= 0x40u)
                continue;
            const uint32_t cell = rowBase + static_cast<uint32_t>(dx);
            const uint8_t *record = reinterpret_cast<const uint8_t *>(0x007DB3A8u + 42u * cell);
            for (int k = 0; k < 8; ++k)
                sums[k] += *reinterpret_cast<const uint16_t *>(record + 2 * k);
            flagBits |= record[0x27];
        }
        rowBase += 64u;
    }

    uint8_t *record = reinterpret_cast<uint8_t *>(0x007DB3A8u + 42u * centre);
    uint16_t *words = reinterpret_cast<uint16_t *>(record + 0x10);
    for (int k = 0; k < 8; ++k)
        words[k] = static_cast<uint16_t>(sums[k]);
    record[0x28] = static_cast<uint8_t>(flagBits);
}

/* 0x50EAC0 (cdecl, two arguments x and y in cells, ret 0). The block is (x >> 4, y >> 4); its record byte at 0x7DB3C8 + 42 * cell
 * is read (before), then 0x50E6A0 runs on the block and 0x50E530 tests it (its result is not used here), then the byte is read again
 * (after). The threshold at 0x805E2C is tested when it is above zero: -1 is stored there when the byte crosses it (before and after on
 * different sides of the threshold, signed compares). The third argument of the caller (CAIMain's event type 29) is not read here.
 * Static: it does not use this. */
void CAIResourceMap::CheckBlockThreshold(int32_t x, int32_t y)
{
    const int32_t bx = x >> 4;
    const int32_t by = y >> 4;
    const uint32_t cell = static_cast<uint32_t>(by) * 64u + static_cast<uint32_t>(bx);
    volatile uint8_t *rec = reinterpret_cast<volatile uint8_t *>(0x007DB3C8u + cell * 42u);
    const int32_t before = *rec;
    FUN_0050E6A0_Block(bx, by);
    (void)FUN_0050E530_Test(bx, by);
    const int32_t after = *rec;
    const int32_t limit = GAME_VAR(int32_t, 0x00805E2C);
    if (limit <= 0)
        return;
    if ((before < limit) != (after < limit))
        GAME_VAR(int32_t, 0x00805E2C) = -1;
}

/* 0x50E880 (cdecl, no arguments, ret 0): the ready flag is cleared (mov [0x805EC0], 0). Called by CAIMain::Stop.
 * Static: it does not use this. */
void CAIResourceMap::Stop()
{
    GAME_VAR(uint32_t, 0x00805EC0) = 0;
}

/* 0x50DFD0 (cdecl, no arguments, ret 0): the 16 dwords from 0x805E74 are set to 7 (rep stosd, so 0x805E74 .. 0x805EB0); then
 * 1 to 0x805E78, 2 to 0x805E84, 3 to 0x805E98 and 4 to 0x805E7C, in that order. Static: it does not use this. */
void CAIResourceMap::SetupConstants()
{
    for (int i = 0; i < 16; ++i)
        GAME_VAR(uint32_t, 0x00805E74 + 4 * i) = 7;
    GAME_VAR(uint32_t, 0x00805E78) = 1;
    GAME_VAR(uint32_t, 0x00805E84) = 2;
    GAME_VAR(uint32_t, 0x00805E98) = 3;
    GAME_VAR(uint32_t, 0x00805E7C) = 4;
}

/* 0x50E280 (cdecl, ret 0). The stores in the original's order: the 16 dwords and the word at 0x7DA8D8 .. 0x7DA918 are cleared;
 * -1 to 0x805E2C; 0 to 0x805EB4; then Stop (0x50E880) and SetupConstants (0x50DFD0). The width is read from 0x6829A8: the copy at 0x7DA91C, the block count
 * n = width >> 4 at 0x805E3C, and 0x805E28 = (n * n + 0x2F) / 48 (the original's multiply by 0xAAAAAAAB and shift right 5, which is
 * exactly this quotient for an unsigned value). 0x805E2C is not reset again here; 0x805EB8 and 0x805EBC are 0; then the table at
 * 0x7DA928 (0xAD40 dwords) is cleared. A width above 0x400, or not a multiple of 16, reports and stops (no 0x805EC0 = 1).
 * Otherwise the first pass runs 0x50E390 on each block (x inner, y outer) and, when 0x50E530 says so, 0x50E6A0; the second
 * pass runs 0x50E430 on each block. Then 0x805EC0 = 1. */
void CAIResourceMap::Init()
{
    uint32_t *head = reinterpret_cast<uint32_t *>(0x007DA8D8);
    for (int i = 0; i < 16; ++i)
        head[i] = 0;
    GAME_VAR(uint16_t, 0x007DA918) = 0;
    GAME_VAR(int32_t, 0x00805E2C) = -1;
    GAME_VAR(uint32_t, 0x00805EB4) = 0;
    Stop();
    SetupConstants();

    const int32_t width = game::map::Landscape::Get().Size();
    GAME_VAR(int32_t, 0x007DA91C) = width;
    const int32_t blocks = width >> 4;
    GAME_VAR(int32_t, 0x00805E3C) = blocks;
    const uint32_t count = static_cast<uint32_t>(blocks) * static_cast<uint32_t>(blocks) + 0x2F;
    GAME_VAR(uint32_t, 0x00805E28) = count / 48;
    GAME_VAR(uint32_t, 0x00805EBC) = 0;
    GAME_VAR(uint32_t, 0x00805EB8) = 0;

    uint32_t *table = reinterpret_cast<uint32_t *>(0x007DA928);
    for (int i = 0; i < 0xAD40; ++i)
        table[i] = 0;

    if (width > 0x400 || (width & 0xF) != 0) {
        /* the report of the original: the message, the line 0x308 and the file of AI_ResourceMap.cpp; a breakpoint when it answers 1 */
        const int answer = BBSupportDbgReport_Import(1, reinterpret_cast<const char *>(0x0065F300), 0x308,
                                                     reinterpret_cast<const char *>(0x0065F344));
        if (answer == 1)
            __asm__ volatile("int3");
        return;
    }

    if (blocks > 0) {
        for (int y = 0; y < blocks; ++y) {
            for (int x = 0; x < blocks; ++x) {
                Block(x, y);
                if (FUN_0050E530_Test(x, y))
                    FUN_0050E6A0_Block(x, y);
            }
        }
        for (int y = 0; y < blocks; ++y) {
            for (int x = 0; x < blocks; ++x)
                SumNeighbours(x, y);
        }
    }
    GAME_VAR(uint32_t, 0x00805EC0) = 1;
}

} /* namespace game::ai */

void CC_CDECL S4R_CAIResourceMap_Init()
{
    game::ai::CAIResourceMap::Init();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

/* 0x50E430: thunk to CAIResourceMap::SumNeighbours (cdecl, two arguments; ret 0) */
void CC_CDECL S4R_CAIResourceMap_SumNeighbours_50E430(int x, int y)
{
    game::ai::CAIResourceMap::SumNeighbours(x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x50E390: thunk to CAIResourceMap::Block (cdecl, two arguments; ret 0) */
void CC_CDECL S4R_CAIResourceMap_Block_50E390(int x, int y)
{
    game::ai::CAIResourceMap::Block(x, y);
    S4R_NO_TAIL_JUMP();
}

/* 0x50EAC0: thunk to CAIResourceMap::CheckBlockThreshold (cdecl, two arguments; ret 0) */
void CC_CDECL S4R_CAIResourceMap_CheckBlockThreshold(int32_t x, int32_t y)
{
    game::ai::CAIResourceMap::CheckBlockThreshold(x, y);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIResourceMap_Stop()
{
    game::ai::CAIResourceMap::Stop();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIResourceMap_SetupConstants()
{
    game::ai::CAIResourceMap::SetupConstants();
    S4R_NO_TAIL_JUMP();
}
