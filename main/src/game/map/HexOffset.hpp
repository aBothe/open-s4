/* game/map/HexOffset.hpp - one (dx, dy) step of the hex grid. The game keeps the six neighbour steps as dword pairs at 0x5F7F68
   (8 bytes each, the first dx, the second dy); the callers walk them in that order. */
#ifndef S4R_GAME_HEXOFFSET_HPP
#define S4R_GAME_HEXOFFSET_HPP

#include "msvc6.h"

namespace game::map {

struct HexOffset {
    int32_t dx; /* +0 */
    int32_t dy; /* +4 */

    static constexpr int kNeighbourCount = 6;

    /* the six neighbour steps (0x5F7F68) */
    static const HexOffset *Neighbours() { return reinterpret_cast<const HexOffset *>(EXE_ADDRESS(0x005F7F68)); }
};

static_assert(sizeof(HexOffset) == 8, "HexOffset is 8 bytes");

} /* namespace game::map */

#endif
