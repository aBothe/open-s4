/* game/map/CellPosition.hpp - a position in whole cells (or blocks) packed into one dword: x in the low word, y in the high word.
   The dark tribe AI keeps these in its vectors (the block vector, the search vector, the keys of its cell records). They are not
   the fine coordinates of MapPosition (1/16 cell): x and y here are plain cell numbers, so the cell of a position is x and y
   themselves, and the block of it is x >> 4 and y >> 4. The int value is (y << 16) + x; x is read unsigned and y signed, as the
   original does (`pos & 0xFFFF` and the arithmetic `pos >> 16`). Namespace game::map. */
#ifndef S4R_GAME_CELLPOSITION_HPP
#define S4R_GAME_CELLPOSITION_HPP

#include "msvc6.h"

namespace game::map {

struct alignas(4) CellPosition {
    uint16_t x; /* the cell x (low word) */
    uint16_t y; /* the cell y (high word; read as signed) */

    CellPosition() : x(0), y(0) {}
    explicit CellPosition(uint32_t raw) : x(static_cast<uint16_t>(raw & 0xFFFFu)), y(static_cast<uint16_t>(raw >> 16)) {}

    /* the packed dword: (y << 16) | x */
    uint32_t Raw() const { return (static_cast<uint32_t>(y) << 16) | x; }

    int32_t X() const { return x; }
    int32_t Y() const { return static_cast<int16_t>(y); }

    /* packs (x, y) as the writers do: (y << 16) + x in 32-bit unsigned arithmetic */
    static CellPosition Pack(int32_t x, int32_t y)
    {
        return CellPosition((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x));
    }
};

static_assert(sizeof(CellPosition) == 4, "a cell position is one dword");

} /* namespace game::map */

#endif
