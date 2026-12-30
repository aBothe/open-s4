/* game/map/NeighbourStrides.hpp - NeighbourStrides (a guess: the original has no class). The objects are plain buffers filled by the
   setup at 0x4015F0: at 0x681E20 (the six neighbour strides, 12 dwords) and at 0x681E58 (the ring strides, 721 dwords). The class
   has no fields: the writes are at byte offsets of `this`. Namespace game::map. */
#ifndef S4R_GAME_MAP_NEIGHBOURSTRIDES_HPP
#define S4R_GAME_MAP_NEIGHBOURSTRIDES_HPP

#include "msvc6.h"

namespace game::map {
class NeighbourStrides {
public:
    /* a step of the spiral table (0x5F8130 in the original); the ring of radius r starts at the step 3 * r * (r - 1) + 1 and the steps of a
       disc of radius r are those before 3 * r * (r + 1) + 1 */
    struct RingStep {
        int8_t dx;
        int8_t dy;
        uint8_t code; /* read by ship::CShipMark::MarkCell */
        uint8_t pad;
    };
    static constexpr int kSpiralStepCount = 721;
#include "NeighbourStrides_SpiralSteps.inc"
    static const RingStep *RingSteps() { return kSpiralSteps; }

    /* 0x51BA10 (thiscall, one stack argument: the width; ret 4; eax = the last value): for the six (dx, dy) int32 pairs at 0x5F7F68,
       this[i] = dx + dy * width and this[i + 6] the same value. */
    int32_t FillSixStrides(int32_t width);
    /* 0x51BD20 (thiscall, one stack argument: the width; ret 4): for each entry of the spiral table (two signed bytes dx and dy),
       the dword of the same index in this = dy * width + dx. The original leaves the end address of its table in eax; its one
       caller (0x401623) does not read it. */
    void FillRingStrides(int32_t width);
};
}

int32_t CC_THISCALL S4R_NeighbourStrides_FillSixStrides(game::map::NeighbourStrides *self, int32_t width);  /* 0x51BA10 (ret 4) */
void CC_THISCALL S4R_NeighbourStrides_FillRingStrides(game::map::NeighbourStrides *self, int32_t width); /* 0x51BD20 (ret 4) */

#endif
