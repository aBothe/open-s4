/* game/MapPosition.hpp - a map position of an object (the +0x18 `pos` of ObjectBase and ObjectProperties, and the goal of a walker).
   Layout, verified in the game (Romans 1, the walker registry's log, and the original registry's shifts 0x525E0B, 0x525E0E, 0x525E11):
   the position is two 16-bit fine coordinates in units of 1/16 cell. x is the low word and y the high word. The cell is the
   upper 12 bits of each word (x >> 4, y >> 4) and the low 4 bits are the sub-cell offset (x & 0xF, y & 0xF). There are no flags in it.
   The int value is (y << 16) + x, which is how the writers pack it (CSettler, CPile, CBuilding, the spiral of CWalking).
   The conversions to and from int are implicit for now, so existing code that still reads the position as an int compiles unchanged;
   the bit operations on the int are to be replaced by these accessors one file at a time. */
#ifndef S4R_GAME_MAPPOSITION_HPP
#define S4R_GAME_MAPPOSITION_HPP

#include "msvc6.h"
#include "msvc6_stream.h"

namespace game {

/* alignas(4): the original's position is an int, so the struct keeps its 4-byte alignment (the neighbouring words of ObjectProperties
   depend on it: the size is 0x24) */
struct alignas(4) MapPosition {
    uint16_t x; /* the fine x: cell x in bits 4..15, sub-cell x in bits 0..3 */
    uint16_t y; /* the fine y: cell y in bits 4..15 of the word, sub-cell y in bits 0..3 */

    MapPosition() : x(0), y(0) {}
    MapPosition(int raw) : x(static_cast<uint16_t>(static_cast<uint32_t>(raw) & 0xFFFFu)),
                           y(static_cast<uint16_t>(static_cast<uint32_t>(raw) >> 16)) {}

    /* the packed int: (y << 16) + x */
    operator int() const { return static_cast<int>((static_cast<uint32_t>(y) << 16) | x); }

    /* the packed position moved by a packed delta (y << 16 | x, wrapping as the original's unsigned add does) */
    MapPosition Plus(uint32_t delta) const
    {
        return MapPosition(static_cast<int>(static_cast<uint32_t>(static_cast<int>(*this)) + delta));
    }

    /* the fine coordinates as the original reads them: x is `pos & 0xFFFF` (unsigned), y is `pos >> 16` (an arithmetic shift, signed) */
    int FineX() const { return x; }
    int FineY() const { return static_cast<int16_t>(y); }

    /* the cell (12 bits of each word) and the sub-cell offset (4 bits). CellY is signed like the original's `pos >> 20`
       (an arithmetic shift of the packed int), so a y word with bit 15 set gives the same negative value. */
    int CellX() const { return static_cast<int>(x >> 4); }
    int CellY() const { return static_cast<int16_t>(y) >> 4; }
    unsigned SubX() const { return x & 0xF; }
    unsigned SubY() const { return y & 0xF; }

    /* the position of a cell's centre-less origin (sub-cell 0) */
    /* packs (x, y) into the position exactly as the writers' arithmetic does: the int (y << 16) + x, so a negative x borrows
       from the high word the same way. Use this where the original writes (y << 16) + x. */
    static MapPosition Pack(int x, int y)
    {
        return MapPosition(static_cast<int>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x)));
    }

    /* the "no position" sentinel of the walkers and the search: the int -1, which is x and y both 0xFFFF */
    static MapPosition None()
    {
        return MapPosition(-1);
    }

    static MapPosition FromCell(unsigned cellX, unsigned cellY)
    {
        MapPosition p;
        p.x = static_cast<uint16_t>(cellX << 4);
        p.y = static_cast<uint16_t>(cellY << 4);
        return p;
    }
};

static_assert(sizeof(MapPosition) == 4, "a map position is one int");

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

}

/* the stream operators: a position is stored as its packed int, so the save format is unchanged. They are in msvc6, where the
   stream overloads are, so the calls `stream >> &pos` and `stream << pos` find them by the stream's namespace. */
namespace msvc6 {

inline IStream &operator>>(IStream &s, game::MapPosition *p)
{
    int raw = 0;
    s >> &raw;
    *p = game::MapPosition(raw);
    return s;
}

inline OStream &operator<<(OStream &s, game::MapPosition v)
{
    return s << static_cast<int>(v);
}

}

#endif
