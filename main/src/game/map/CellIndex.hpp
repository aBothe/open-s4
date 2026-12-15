/* game/map/CellIndex.hpp - CellIndex */
#ifndef S4R_GAME_CELLINDEX_HPP
#define S4R_GAME_CELLINDEX_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"

namespace game::map {

/* the index of a cell of the walker grid: y * the row width + x. Built only explicitly; it reads as an int, so the
   tables are indexed with it directly. */
struct CellIndex {
    uint32_t value;
    explicit CellIndex(uint32_t v) : value(v) {}
    operator uint32_t() const { return value; }
};

/* the row stride of the cell grid: the global dword at 0x7D8948 (the AI code's index is CellStride() * y + x). One accessor, so no
   file repeats the address. */
inline uint32_t CellStride()
{
    return GAME_VAR(uint32_t, 0x007D8948);
}

/* the one place the row-major index is computed: y * stride + x, in 32-bit unsigned arithmetic (the original's imul and add
   wrap the same way). The overload without a stride reads the global CellStride(). */
inline CellIndex GridIndex(uint32_t x, uint32_t y, uint32_t stride)
{
    return CellIndex(y * stride + x);
}

inline CellIndex GridIndex(uint32_t x, uint32_t y)
{
    return GridIndex(x, y, CellStride());
}

/* the index on the FINE grid of a packed position: y and x are the fine coordinates (the low and high words, no shift). The
   original's AI code does this (0x5065F1..0x506992 and the suicide mission's FindTarget), so it is kept for those callers. */
inline CellIndex FineIndex(MapPosition p, uint32_t stride)
{
    return GridIndex(p.FineX(), p.FineY(), stride);
}

inline CellIndex FineIndex(MapPosition p)
{
    return FineIndex(p, CellStride());
}

/* the index of a CELL from the position: the cell coordinates (fine >> 4) and the map width. This is the transition from a
   MapPosition to a CellIndex for callers that work on cells. */
inline CellIndex CellIndexOf(MapPosition p, int width)
{
    return GridIndex(p.CellX(), p.CellY(), static_cast<uint32_t>(width));
}

} /* namespace game::map */

#endif
