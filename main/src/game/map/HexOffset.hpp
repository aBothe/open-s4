/* game/map/HexOffset.hpp - one (dx, dy) step of the hex grid. The six neighbour steps are copied from the exe's table at
   0x5F7F68 (read-only data: eight bytes each, the first dx, the second dy); the callers walk them in that order. */
#ifndef S4R_GAME_HEXOFFSET_HPP
#define S4R_GAME_HEXOFFSET_HPP

#include <stdint.h>

namespace game::map {

struct HexOffset {
    int32_t dx; /* +0 */
    int32_t dy; /* +4 */

    static constexpr int kNeighbourCount = 6;

    /* the six neighbour steps (the exe's 0x5F7F68; the exe's code reads them with a loop that ends at 0x5F7F98) */
    static const HexOffset *Neighbours();
};

static_assert(sizeof(HexOffset) == 8, "HexOffset is 8 bytes");

/* the six neighbour steps, in table order (0x5F7F68) */
inline constexpr HexOffset kHexOffsetNeighbours[HexOffset::kNeighbourCount] = {
    {1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1},
};

inline const HexOffset *HexOffset::Neighbours()
{
    return kHexOffsetNeighbours;
}

} /* namespace game::map */

#endif
