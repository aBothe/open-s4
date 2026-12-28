/* game/map/NeighbourStrides.cpp - NeighbourStrides (NeighbourStrides.hpp): 0x51BA10 and 0x51BD20 */
#include "engine/ExeImage.hpp"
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
    const uint32_t begin = EXE_ADDRESS(0x005F8130u);
    const uint32_t end = EXE_ADDRESS(0x005F8C74u);
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    for (uint32_t p = begin; p < end; p += 4) {
        const int32_t lo = *reinterpret_cast<const int8_t *>(static_cast<uintptr_t>(p));
        const int32_t hi = *reinterpret_cast<const int8_t *>(static_cast<uintptr_t>(p + 1));
        const uint32_t value = static_cast<uint32_t>(hi) * static_cast<uint32_t>(width) + static_cast<uint32_t>(lo);
        *reinterpret_cast<int32_t *>(base + (p - begin)) = static_cast<int32_t>(value);
    }
    return end;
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
