/*
 * NeighbourWalk.cpp - game::map::NeighbourWalk::Step, the neighbour walk 0x434140 (thiscall, two stack arguments; ret 8).
 */
#include "msvc6.h"
#include "game/map/NeighbourWalk.hpp"
#include "game/map/Landscape.hpp"

namespace {

/* the neighbour offsets: a signed byte pair (dx, dy) per index, 4 bytes per index, the array at 0x66E6EC */
const int8_t *NeighbourOffsets()
{
    return reinterpret_cast<const int8_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x0066E6ECu)));
}

} /* namespace */

/* 0x434140 (thiscall, two stack arguments: x and y; ret 8). The start index above the end returns false (no writes). Otherwise the
   loop tries index, index + 1, ... up to the end: the index is stored back as index + 1 before the test. A cell is taken when
   both x = baseX + dx and y = baseY + dy are below the map size (unsigned compares); x and y are then written to the outputs.
   The base x and y are read once, before the loop, as the original does. The map is square, so the size bounds both. */
bool game::map::NeighbourWalk::Step(int32_t *x, int32_t *y)
{
    if (index > end)
        return false;
    const uint32_t startX = static_cast<uint32_t>(baseX);
    const uint32_t startY = static_cast<uint32_t>(baseY);
    do {
        const int32_t i = index;
        const int8_t *offset = NeighbourOffsets() + 4 * i;
        const int32_t nx = static_cast<int32_t>(startX + static_cast<uint32_t>(static_cast<int32_t>(offset[0])));
        const int32_t ny = static_cast<int32_t>(startY + static_cast<uint32_t>(static_cast<int32_t>(offset[1])));
        index = i + 1;
        const uint32_t size = static_cast<uint32_t>(Landscape::Get().Size());
        if (static_cast<uint32_t>(ny) < size && static_cast<uint32_t>(nx) < size) {
            *x = nx;
            *y = ny;
            return true;
        }
    } while (index <= end);
    return false;
}

/* the hook entry of NeighbourWalk::Step (0x434140, thiscall, two stack arguments; ret 8) */
bool CC_THISCALL S4R_NeighbourWalk_Step(game::map::NeighbourWalk *self, int32_t *x, int32_t *y)
{
    const bool found = self->Step(x, y);
    S4R_NO_TAIL_JUMP();
    return found;
}
