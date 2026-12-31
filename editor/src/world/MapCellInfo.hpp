/* MapCellInfo.hpp - one cell of the second grid at 0x48DB1C (four bytes per cell). The member names are guesses. */
#ifndef S4E_WORLD_MAPCELLINFO_HPP
#define S4E_WORLD_MAPCELLINFO_HPP

#include <stdint.h>

namespace editor {
namespace world {

struct MapCellInfo {
    uint8_t object;   /* +0: the map object on the cell (guess; 0: none) */
    uint8_t owner;    /* +1 (guess) */
    uint8_t flags;    /* +2: bit 0: blocked (guess) */
    uint8_t unknown3; /* +3 */
};

static_assert(sizeof(MapCellInfo) == 4, "MapCellInfo is four bytes");

} // namespace world
} // namespace editor

#endif
