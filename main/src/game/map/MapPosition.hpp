/* game/map/MapPosition.hpp - a position on the map in WHOLE CELLS, packed into one dword: x in the low word, y in the high word
   (the +0x18 `pos` of ObjectBase and ObjectProperties, the goal of a walker, the keys of the AI's vectors).
   Checked in the game (Romans 1 on a 448-wide map: 653 objects, the largest x at +0x18 is 324; dark-test, 256 wide: 121 objects,
   the largest x is 209; settlers, buildings and every other kind alike): x and y are the cell numbers themselves, so the index of the
   cell is y * the map width + x (Landscape::Index). They are NOT 1/16 cell fine coordinates, as this header first said.
   The bits 4..15 of each word (x >> 4, y >> 4) are the BLOCK the cell lies in, a block being 16 by 16 cells (the 64 x 64 grids of the
   walker registry, the level-bit table and the AI's sector table are indexed by block), and the low 4 bits are the cell inside its
   block. There are no flags in the dword. The int value is (y << 16) + x, which is how the writers pack it (CSettler, CPile,
   CBuilding, the spiral of CWalking). The conversions to and from int are implicit for now, so existing code that still reads the
   position as an int compiles unchanged. */
#ifndef S4R_GAME_MAPPOSITION_HPP
#define S4R_GAME_MAPPOSITION_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"

namespace game::map {

/* alignas(4): the original's position is an int, so the struct keeps its 4-byte alignment (the neighbouring words of ObjectProperties
   depend on it: the size is 0x24) */
struct alignas(4) MapPosition {
    uint16_t x; /* the cell x (block x in bits 4..15, the cell inside the block in bits 0..3) */
    uint16_t y; /* the cell y (the same split) */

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

    /* the cell coordinates as the original reads them: x is `pos & 0xFFFF` (unsigned), y is `pos >> 16` (an arithmetic shift, signed) */
    int X() const { return x; }
    int Y() const { return static_cast<int16_t>(y); }

    /* the block of 16 by 16 cells the cell lies in (12 bits of each word) and the cell inside the block (4 bits). BlockY is signed
       like the original's `pos >> 20` (an arithmetic shift of the packed int), so a y word with bit 15 set gives the same negative
       value. */
    int BlockX() const { return static_cast<int>(x >> 4); }
    int BlockY() const { return static_cast<int16_t>(y) >> 4; }
    unsigned InBlockX() const { return x & 0xF; }
    unsigned InBlockY() const { return y & 0xF; }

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

    /* the first cell of a block (the cell inside the block 0, 0) */
    static MapPosition FromBlock(unsigned blockX, unsigned blockY)
    {
        MapPosition p;
        p.x = static_cast<uint16_t>(blockX << 4);
        p.y = static_cast<uint16_t>(blockY << 4);
        return p;
    }
};

static_assert(sizeof(MapPosition) == 4, "a map position is one int");

}

/* the stream operators: a position is stored as its packed int, so the save format is unchanged. They are in io::stream, where the
   stream overloads are, so the calls `stream >> &pos` and `stream << pos` find them by the stream's namespace. */
namespace io::stream {

inline TextReader &operator>>(TextReader &s, game::map::MapPosition *p)
{
    int raw = 0;
    s >> &raw;
    *p = game::map::MapPosition(raw);
    return s;
}

inline TextWriter &operator<<(TextWriter &s, game::map::MapPosition v)
{
    return s << static_cast<int>(v);
}

}

#endif
