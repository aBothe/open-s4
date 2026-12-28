/* game/ai/SumShortsOverBlocks.cpp - 0x5092A0 (cdecl, four stack arguments: player, y, x, out; plain ret). The name is a guess.
 * The original, in order: team = the dword at 0x8076DC[player]; bx = x >> 4 and by = y >> 4 (arithmetic shifts); out[0] = out[1]
 * = 0 as locals. For columns cx = bx - 2 .. bx + 2 (outer) and cy = by - 2 .. by + 2 (inner), when both are below 0x40 (unsigned),
 * index = cx * 64 + cy: a = word 0x820324[team + 9 * index], b = word 0x820324[9 * index], sumA += a, sumB += b - a (dword
 * arithmetic). Blocks outside the grid are skipped. Then out[0] = sumA, out[1] = sumB.
 * The original's outer loop variable starts at -2 and the cell index is taken before its team offset is added. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/SumShortsOverBlocks.hpp"

namespace game::ai {

namespace {

const uintptr_t kTeamTableAddress = EXE_ADDRESS(0x008076DCu);
const uintptr_t kShortTableAddress = EXE_ADDRESS(0x00820324u);
constexpr int32_t kBlockGridWidth = 0x40;
constexpr int32_t kBlockRadius = 2;
constexpr int32_t kCellStride = 9;

} // namespace

/* 0x5092A0 (cdecl, four stack arguments: player, y, x, out; plain ret) */
void CC_CDECL S4R_SumShortsOverBlocks_5092A0(int32_t player, int32_t y, int32_t x, uint32_t *out)
{
    const int32_t team = reinterpret_cast<const int32_t *>(kTeamTableAddress)[player];
    const int32_t blockX = x >> 4;
    const int32_t blockY = y >> 4;
    const uint16_t *const shorts = reinterpret_cast<const uint16_t *>(kShortTableAddress);

    uint32_t sumA = 0;
    uint32_t sumB = 0;
    for (int32_t column = -kBlockRadius; column <= kBlockRadius; ++column) {
        const int32_t cellX = blockX + column;
        const bool insideX = static_cast<uint32_t>(cellX) < static_cast<uint32_t>(kBlockGridWidth);
        for (int32_t row = -kBlockRadius; row <= kBlockRadius; ++row) {
            const int32_t cellY = blockY + row;
            if (!insideX || static_cast<uint32_t>(cellY) >= static_cast<uint32_t>(kBlockGridWidth))
                continue;
            const int32_t cell = cellX * kBlockGridWidth + cellY;
            const uint32_t teamWord = shorts[team + kCellStride * cell];
            const uint32_t plainWord = shorts[kCellStride * cell];
            sumA += teamWord;
            sumB += plainWord - teamWord;
        }
    }
    out[0] = sumA;
    out[1] = sumB;
}

} // namespace game::ai
