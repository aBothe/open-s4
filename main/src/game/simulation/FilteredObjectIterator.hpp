/* game/simulation/FilteredObjectIterator.hpp - the walk over the buildings near a position with an owner mask and a class filter
   (0x51C890 Start, 0x51C900 Next). A guess: the original has no class. The buffer is NOT the one of NearbyObjectIterator: here the
   object is at +0xFC, the block index at +0xF4 and the filter byte at +0xF0. The buffer is 0x100 bytes:
     +0x00  the block list (game::map::BlockList: count at +0, (x, y) block pairs from +8)
     +0xE0  the origin x      +0xE4  the origin y      +0xE8  the radius
     +0xEC  the owner mask (the table 0x807724 at the index that Start is given)
     +0xF0  the filter byte: when set, only an object whose class nibble (flags & 0xF) is 0xC counts
     +0xF4  the index of the next block      +0xF8  the id found last (0 when none)      +0xFC  the object found last (null when none)
   Namespace game::simulation. */
#ifndef S4R_GAME_SIMULATION_FILTEREDOBJECTITERATOR_HPP
#define S4R_GAME_SIMULATION_FILTEREDOBJECTITERATOR_HPP

#include "msvc6.h"

namespace game::simulation {

class ObjectBase;

class FilteredObjectIterator {
public:
    /* 0x51C890 (thiscall, five stack arguments: x, y, radius, the mask index, the filter; ret 0x14; returns this): BlockList::Collect
       on the buffer, then the origin, the radius, the mask 0x807724[index], the filter byte, block index 0, no object. */
    FilteredObjectIterator *Start(int32_t x, int32_t y, int32_t radius, uint32_t maskIndex, uint8_t filter);
    /* 0x51C900 (thiscall, no arguments; ret 0; al = 1 when an object was found) */
    bool Next();

    uint8_t blockList[0xE0];   /* +0x00: the game::map::BlockList the Start call fills */
    int32_t originX;           /* +0xE0 */
    int32_t originY;           /* +0xE4 */
    int32_t radius;            /* +0xE8 */
    uint32_t mask;             /* +0xEC */
    uint8_t filter;            /* +0xF0 */
    uint8_t pad_F1[3];
    uint32_t blockIndex;       /* +0xF4 */
    uint32_t foundId;          /* +0xF8 */
    ObjectBase *object;        /* +0xFC */
};

static_assert(sizeof(FilteredObjectIterator) == 0x100, "FilteredObjectIterator size");
static_assert(offsetof(FilteredObjectIterator, originX) == 0xE0, "originX");
static_assert(offsetof(FilteredObjectIterator, radius) == 0xE8, "radius");
static_assert(offsetof(FilteredObjectIterator, mask) == 0xEC, "mask");
static_assert(offsetof(FilteredObjectIterator, filter) == 0xF0, "filter");
static_assert(offsetof(FilteredObjectIterator, blockIndex) == 0xF4, "blockIndex");
static_assert(offsetof(FilteredObjectIterator, foundId) == 0xF8, "foundId");
static_assert(offsetof(FilteredObjectIterator, object) == 0xFC, "object");

}

game::simulation::FilteredObjectIterator *CC_THISCALL S4R_FilteredObjectIterator_Start(game::simulation::FilteredObjectIterator *self, int32_t x, int32_t y, int32_t radius, uint32_t maskIndex, uint8_t filter); /* 0x51C890 (ret 0x14) */
uint8_t CC_THISCALL S4R_FilteredObjectIterator_Next(game::simulation::FilteredObjectIterator *self); /* 0x51C900 (ret 0) */

#endif
