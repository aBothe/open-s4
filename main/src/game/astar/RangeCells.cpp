/**
 * @file RangeCells.cpp
 * @brief RangeCells (RangeCells.hpp): the tiles around a position within a radius, at 0x51C3E0.
 */
#include "s4.h"
#include "game/astar/RangeCells.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/map/Landscape.hpp"

namespace game::astar {

/* 0x51C3E0 (thiscall, three stack arguments; ret 0xC): Fill. The original's mask is one dword that holds two things: bits set by the
   edge tests below, and the counter in its low five bits. The bit tests use the same dword, so the port keeps that sharing. The
   global width (in tiles, shifted right by 4) is read at 0x6829A8. */
RangeCells *RangeCells::Fill(int32_t x, int32_t y, int32_t radius)
{
    const int32_t width = game::map::Landscape::Get().Size() >> 4;
    const int32_t xc = x >> 4;
    const int32_t yc = y >> 4;

    uint32_t mask = 0;
    /* the x edge bits: xc <= 1 or xc >= width-2 set the strip bits, and the nonzero distance from the edge adds the second strip */
    if (xc > 1) {
        const int32_t edge = width - 2;
        if (xc >= edge) {
            const int32_t d = xc - edge;
            mask = 0x21084200u + (d != 0 ? 0x10842100u : 0u);
        }
    } else {
        mask = 0x2108420u + (xc != 1 ? 0x4210840u : 0u);
    }
    /* the y edge bits, the same shape */
    if (yc <= 1) {
        mask |= 0x3E0u + (yc != 1 ? 0x7C00u : 0u);
    } else if (yc >= width - 2) {
        const int32_t d = yc - (width - 2);
        mask |= 0x3E000000u + (d != 0 ? 0x1F00000u : 0u);
    }

    const int32_t xf = x & 0xF;
    const int32_t yf = y & 0xF;
    for (int32_t dy = -2; dy <= 2; ++dy) {
        for (int32_t dx = -2; dx <= 2; ++dx) {
            const int32_t dxPos = dx == 0 ? xf : (dx < 0 ? dx * 16 + 15 : dx * 16);
            const int32_t dyPos = dy == 0 ? yf : (dy < 0 ? dy * 16 + 15 : dy * 16);
            const uint32_t bit = 0x20u << (static_cast<uint32_t>(5 * dy + 12 + dx) & 31u);
            const int32_t dist = AxisDistance(dxPos - xf, dyPos - yf);
            if (dist > radius)
                mask |= bit;
            if ((mask & bit) != 0)
                continue;
            Cell &cell = cells[mask & 0x1F];
            cell.x = xc + dx;
            cell.y = yc + dy;
            ++mask;
        }
    }

    count = mask & 0x1F;
    cells[count].x = -1;
    cells[count].y = -1;
    return this;
}

} /* namespace game::astar */

game::astar::RangeCells *CC_THISCALL S4R_RangeCells_Fill(game::astar::RangeCells *self, int32_t x, int32_t y, int32_t radius)
{
    game::astar::RangeCells *result = self->Fill(x, y, radius);
    S4R_NO_TAIL_JUMP();
    return result;
}
