#ifndef GAME_OBJECTS_RINGSCAN_HPP
#define GAME_OBJECTS_RINGSCAN_HPP

#include "game/movement/WalkTables.hpp"
#include "s4.h"
#include "msvc6.h"
#include "game/map/Landscape.hpp"

namespace game {
namespace simulation {

/* The body shared by CCatapult::ScanRingCells (0x4642F0) and CWarShip::ScanRingCells (0x46D570), which differ only in where their
   mixin lies: walks the ring cells around (x, y), and for the first object the mixin accepts (0x47D3B0) runs the mixin's slot 0 on
   its cell. Returns 1 then, else 0. */
template <class Mixin>
uint8_t ScanRingForTarget(void *self, Mixin &mixin, uint32_t x, int32_t y)
{
    const uint32_t count = *reinterpret_cast<const uint16_t *>(0x0066E5C6u);
    const int8_t *ring = game::movement::WalkTables::Spiral();
    uint32_t i = 0;
    do {
        const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        const int32_t dx = ring[4u * i];
        const int32_t dy = ring[4u * i + 1u];
        const uint32_t nx = x + static_cast<uint32_t>(dx);
        const uint32_t ny = static_cast<uint32_t>(y) + static_cast<uint32_t>(dy);
        if (nx < width && ny < width) {
            const uint32_t index = width * ny + nx;
            const uint16_t *grid = game::map::Landscape::Get().CellWords();
            const uint32_t cell = grid[index];
            if (cell != 0) {
                void *entry = reinterpret_cast<void *const *>(0x00738A4Cu)[cell];
                if (((uint8_t(CC_THISCALL *)(void *, void *, void *))0x0047D3B0u)(&mixin, self, entry) != 0) {
                    ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(&mixin, 0))(&mixin, self, cell, 0x00700000u);
                    return 1;
                }
            }
        }
        ++i;
    } while (i <= count);
    return 0;
}

}
}

#endif
