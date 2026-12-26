/* game/map/CellRectangle.hpp - a rectangle of map cells: columns left..right and rows top..bottom, right and bottom excluded.
 * Not a type of the original. */
#ifndef S4R_GAME_MAP_CELLRECTANGLE_HPP
#define S4R_GAME_MAP_CELLRECTANGLE_HPP

#include <stdint.h>

namespace game::map {

struct CellRectangle {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;

    bool Contains(const CellRectangle &other) const
    {
        return other.left >= left && other.top >= top && other.right <= right && other.bottom <= bottom;
    }

    /* calls `visit` with the parts of this rectangle that are not in `other`: above, below, and left and right of the
       common rows. A part may be empty (its right not above its left, or its bottom not above its top) */
    template <class Visit> void ForEachPartOutside(const CellRectangle &other, Visit visit) const
    {
        const int32_t commonTop = Max(top, other.top);
        const int32_t commonBottom = Min(bottom, other.bottom);
        visit(CellRectangle{left, top, right, Min(bottom, other.top)});
        visit(CellRectangle{left, Max(top, other.bottom), right, bottom});
        visit(CellRectangle{left, commonTop, Min(right, other.left), commonBottom});
        visit(CellRectangle{Max(left, other.right), commonTop, right, commonBottom});
    }

private:
    static int32_t Min(int32_t a, int32_t b) { return a < b ? a : b; }
    static int32_t Max(int32_t a, int32_t b) { return a > b ? a : b; }
};

} // namespace game::map

#endif
