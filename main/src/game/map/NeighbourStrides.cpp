/* game/map/NeighbourStrides.cpp - NeighbourStrides (NeighbourStrides.hpp): 0x51BA10 and 0x51BD20 */
#include "s4.h"
#include "game/map/NeighbourStrides.hpp"
#include "game/map/HexOffset.hpp"

namespace game::map {

/* 0x51BA10 (thiscall, one stack argument: the width; ret 4; eax = the last value) */
int32_t NeighbourStrides::FillSixStrides(int32_t width)
{
    const HexOffset *const pairs = HexOffset::Neighbours();
    int32_t *const out = reinterpret_cast<int32_t *>(this);
    uint32_t value = 0;
    for (int i = 0; i < 6; ++i) {
        const uint32_t dx = static_cast<uint32_t>(pairs[i].dx);
        const uint32_t dy = static_cast<uint32_t>(pairs[i].dy);
        value = dy * static_cast<uint32_t>(width) + dx;
        out[i] = static_cast<int32_t>(value);
        out[i + 6] = static_cast<int32_t>(value);
    }
    return static_cast<int32_t>(value);
}

/* 0x51BD20 (thiscall, one stack argument: the width; ret 4; eax = 0x5F8C74) */
uint32_t NeighbourStrides::FillRingStrides(int32_t width)
{
    int32_t *const out = reinterpret_cast<int32_t *>(this);
    for (int i = 0; i < kSpiralStepCount; ++i) {
        const int32_t dx = kSpiralSteps[i].dx;
        const int32_t dy = kSpiralSteps[i].dy;
        const uint32_t value = static_cast<uint32_t>(dy) * static_cast<uint32_t>(width) + static_cast<uint32_t>(dx);
        out[i] = static_cast<int32_t>(value);
    }
    return 0x005F8C74u; /* what the original leaves in eax: the address behind its table */
}

}

int32_t CC_THISCALL S4R_NeighbourStrides_FillSixStrides(game::map::NeighbourStrides *self, int32_t width)
{
    const int32_t result = self->FillSixStrides(width);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_NeighbourStrides_FillRingStrides(game::map::NeighbourStrides *self, int32_t width)
{
    const uint32_t result = self->FillRingStrides(width);
    S4R_NO_TAIL_JUMP();
    return result;
}
