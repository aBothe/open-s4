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

namespace {

int32_t AbsDiff(int32_t a, int32_t b)
{
    const int32_t d = a - b;
    return d < 0 ? -d : d;
}

int32_t Larger(int32_t a, int32_t b)
{
    return a > b ? a : b;
}

} /* namespace */

/* 0x50E530 (cdecl, two arguments x and y, ret 0; al). The block's cells are the dwords at 0x6829A0 (cell k at P + 4 * k, row
 * stride the width at 0x6829A8 in cells). For each of the 256 cells the high nibble of its byte +1 is counted: 0x00 (esi), 0x40,
 * 0x50, 0x60, 0x70 and 0x80. The mask byte at 0x7DB3CF + 42 * (y * 64 + x) gets bit 0 when the 0x00 count is not 256, bit 1 when it is
 * not 0, and 0x04, 0x08, 0x10, 0x20, 0x40 when the 0x60, 0x40, 0x50, 0x70, 0x80 counts are not 0. The result is (count of 0x00 != 256). */
uint8_t CAIResourceMap::TestBlock(int x, int y)
{
    const int32_t width = GAME_VAR(int32_t, 0x006829A8);
    const uint8_t *cells = GAME_VAR(uint8_t *, 0x006829A0);
    const uint32_t base = static_cast<uint32_t>(y) * 16u * static_cast<uint32_t>(width) + static_cast<uint32_t>(x) * 16u;

    uint32_t n00 = 0, n40 = 0, n50 = 0, n60 = 0, n70 = 0, n80 = 0;
    for (uint32_t row = 0; row < 16; ++row) {
        for (uint32_t col = 0; col < 16; ++col) {
            const uint32_t cell = base + row * static_cast<uint32_t>(width) + col;
            const uint32_t high = cells[4u * cell + 1] & 0xF0u;
            n00 += (high == 0x00u);
            n40 += (high == 0x40u);
            n50 += (high == 0x50u);
            n60 += (high == 0x60u);
            n70 += (high == 0x70u);
            n80 += (high == 0x80u);
        }
    }

    uint8_t mask = 0;
    if (n00 != 0x100u)
        mask |= 0x01;
    if (n00 != 0)
        mask |= 0x02;
    if (n60 != 0)
        mask |= 0x04;
    if (n40 != 0)
        mask |= 0x08;
    if (n50 != 0)
        mask |= 0x10;
    if (n70 != 0)
        mask |= 0x20;
    if (n80 != 0)
        mask |= 0x40;

    const uint32_t centre = static_cast<uint32_t>(y) * 64u + static_cast<uint32_t>(x);
    reinterpret_cast<uint8_t *>(0x007DB3A8u + 42u * centre)[0x27] = mask;
    return static_cast<uint8_t>(n00 != 0x100u);
}

/* 0x50E6A0 (cdecl, two arguments x and y, ret 0). The 16 by 16 cells of the block; a cell k (dword at 0x6829A0, byte +0 value v(k)
 * and byte +1 value b(k)) is taken when its flag byte at 0x681CF0 + k has no bit of 0x49. The bucket is 0 when the flag's bit 2 is
 * set, else T[b >> 4] with the table T at 0x805E74 (sixteen dwords). The bucket counts in hist[bucket] (bucket 0..7 assumed by the
 * original's eight slots). Only bucket 1 goes on: M = max(|left - right|, |up - down|, |up-left - down-right|) of the byte +0 values
 * (left and right are k - 1 and k + 1, up and down are k - W and k + W, the diagonals k - W - 1 and k + W + 1); hist[6]++ when M > 7,
 * else hist[5]++. Then the seven buckets 0..6 are stored at 0x7DB3A8 + 42 * (y * 64 + x) + 0x20 + i (a 256 count is stored as 255),
 * and 1 is stored at 0x7DA8D8 + y when hist[0] is above zero. */
void CAIResourceMap::MarkBlock(int x, int y)
{
    const int32_t width = GAME_VAR(int32_t, 0x006829A8);
    const uint8_t *cells = GAME_VAR(uint8_t *, 0x006829A0);
    const uint8_t *flags = GAME_VAR(uint8_t *, 0x00681CF0);
    const uint32_t base = static_cast<uint32_t>(y) * 16u * static_cast<uint32_t>(width) + static_cast<uint32_t>(x) * 16u;
    const int32_t w = width;

    uint32_t hist[8] = {};
    for (int32_t row = 0; row < 16; ++row) {
        for (int32_t col = 0; col < 16; ++col) {
            const int32_t k = static_cast<int32_t>(base) + row * w + col;
            const uint8_t flag = flags[k];
            if ((flag & 0x49) != 0)
                continue;

            const uint32_t t = static_cast<uint32_t>(cells[4 * k + 1]) >> 4;
            const uint32_t bucket = (flag & 0x04) ? 0u : GAME_VAR(uint32_t, 0x00805E74 + 4 * t);
            if (bucket >= 8)
                continue;
            ++hist[bucket];
            if (bucket != 1)
                continue;

            /* the byte +0 values of the neighbours (cell k - 1 and k + 1 are the left and right ones) */
            const auto value = [&](int32_t cell) -> int32_t { return cells[4 * cell]; };
            const int32_t dx = AbsDiff(value(k - 1), value(k + 1));
            const int32_t dy = AbsDiff(value(k - w), value(k + w));
            const int32_t dd = AbsDiff(value(k - w - 1), value(k + w + 1));
            const int32_t m = Larger(dx, Larger(dy, dd));
            if (m > 7)
                ++hist[6];
            else
                ++hist[5];
        }
    }

    const uint32_t centre = static_cast<uint32_t>(y) * 64u + static_cast<uint32_t>(x);
    uint8_t *record = reinterpret_cast<uint8_t *>(0x007DB3A8u + 42u * centre) + 0x20;
    for (int i = 0; i < 7; ++i)
        record[i] = static_cast<uint8_t>(hist[i] == 0x100u ? 0xFF : hist[i]);
    if (hist[0] > 0)
        reinterpret_cast<uint8_t *>(0x007DA8D8u)[y] = 1;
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
    MarkBlock(bx, by);
    (void)TestBlock(bx, by);
    const int32_t after = *rec;
    const int32_t limit = GAME_VAR(int32_t, 0x00805E2C);
    if (limit <= 0)
        return;
    if ((before < limit) != (after < limit))
        GAME_VAR(int32_t, 0x00805E2C) = -1;
}

/* 0x50EB40 (cdecl, one argument: the threshold; plain ret; the count in eax). The original's stack slot that holds the count is
 * zeroed first (the eax of the first branch is 0 when the rows are not walked). A threshold of zero or below returns n * n; a
 * threshold equal to the cached 0x805E2C returns the cached count 0x805EB4 with no walk. Otherwise the rows with a set flag byte
 * (0x7DA8D8 + row) are walked: their n records (42 bytes apart, from 0x7DB3C8 + 0xA80 * row) are summed, and a record whose byte +0
 * is at or above the threshold (signed compare) is counted. A row whose sum is 0 is cleared. The threshold and the count are
 * stored, then the count is returned. Static: it does not use this. */
int32_t CAIResourceMap::CountAtOrAbove(int32_t threshold)
{
    const int32_t n = GAME_VAR(int32_t, 0x00805E3C);
    if (threshold <= 0)
        return n * n;
    if (threshold == GAME_VAR(int32_t, 0x00805E2C))
        return GAME_VAR(int32_t, 0x00805EB4);

    int32_t count = 0;
    for (int32_t row = 0; row < n; ++row) {
        uint8_t *flag = reinterpret_cast<uint8_t *>(0x007DA8D8u + static_cast<uint32_t>(row));
        if (*flag == 0)
            continue;
        uint8_t *rec = reinterpret_cast<uint8_t *>(0x007DB3C8u + 0xA80u * static_cast<uint32_t>(row));
        uint32_t sum = 0;
        for (int32_t k = 0; k < n; ++k, rec += 0x2A) {
            const uint32_t value = *rec;
            sum += value;
            if (static_cast<int32_t>(value) >= threshold)
                ++count;
        }
        if (sum == 0)
            *flag = 0;
    }
    GAME_VAR(int32_t, 0x00805E2C) = threshold;
    GAME_VAR(int32_t, 0x00805EB4) = count;
    return count;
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
                if (TestBlock(x, y))
                    MarkBlock(x, y);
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

/* 0x50E530: thunk to CAIResourceMap::TestBlock (cdecl, two arguments; ret 0, the result in al) */
uint8_t CC_CDECL S4R_CAIResourceMap_TestBlock(int x, int y)
{
    const uint8_t result = game::ai::CAIResourceMap::TestBlock(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50E6A0: thunk to CAIResourceMap::MarkBlock (cdecl, two arguments; ret 0) */
void CC_CDECL S4R_CAIResourceMap_MarkBlock(int x, int y)
{
    game::ai::CAIResourceMap::MarkBlock(x, y);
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

/* 0x50EB40: thunk to CAIResourceMap::CountAtOrAbove (cdecl, one argument; ret 0; the count in eax) */
int32_t CC_CDECL S4R_CAIResourceMap_CountAtOrAbove(int32_t threshold)
{
    const int32_t count = game::ai::CAIResourceMap::CountAtOrAbove(threshold);
    S4R_NO_TAIL_JUMP();
    return count;
}
