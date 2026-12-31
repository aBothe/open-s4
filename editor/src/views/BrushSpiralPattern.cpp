/* BrushSpiralPattern.cpp - 0x426560 (cdecl, two stack arguments; ret). Transcribed from the listing:
 *   if (radius == cached && low byte of flag == 0) return;
 *   cached = radius; the spiral restarts (NextSpiralOffset(x, y, 1) gives (0, 0));
 *   if (radius > 1): for k = 1 .. radius - 1, 6 * k steps of NextSpiralOffset(x, y, 0), each step writes (x, y) as bytes;
 *   the terminator (0, 0) follows.
 * In the original the offsets live in the two argument slots (x = the flag's slot, y = the radius' slot); here they are
 * locals, which is the same because nothing else reads those slots. */
#include "views/BrushSpiralPattern.hpp"

#include "Original.hpp"
#include "views/HexSpiral.hpp"
#include "views/ViewGlobals.hpp"

namespace editor {
namespace views {

namespace {

/* 0x4596FC: the radius of the pattern that the step path buffer holds (the original's cache) */
int32_t &CachedRadius() {
    static int32_t radius = -1;
    return radius;
}

} // namespace

void BrushSpiralPattern::Fill(int32_t radius, int32_t forceRebuild) {
    if (radius == CachedRadius() && static_cast<uint8_t>(forceRebuild) == 0) {
        return;
    }
    CachedRadius() = radius;

    int32_t offsetX = 0;
    int32_t offsetY = 0;
    S4R_NextSpiralOffset(&offsetX, &offsetY, 1);

    uint8_t *pattern = StepPathBuffer();
    if (radius > 1) {
        int32_t cellsInRing = 6;
        for (int32_t ringsLeft = radius - 1; ringsLeft != 0; --ringsLeft) {
            for (int32_t step = cellsInRing; step != 0; --step) {
                S4R_NextSpiralOffset(&offsetX, &offsetY, 0);
                pattern[0] = static_cast<uint8_t>(offsetX);
                pattern[1] = static_cast<uint8_t>(offsetY);
                pattern += 2;
            }
            cellsInRing += 6;
        }
    }
    pattern[0] = 0;
    pattern[1] = 0;
}

void CC_CDECL S4R_BrushSpiralPattern_Fill(int32_t radius, int32_t forceRebuild) {
    BrushSpiralPattern::Fill(radius, forceRebuild);
}

} // namespace views
} // namespace editor
