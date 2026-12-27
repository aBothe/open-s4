/* game/simulation/NearbyObjectIterator.hpp - walks the objects of the 16 x 16 blocks around a position (0x51C730 Start, 0x51C780
   Next; the original has no class for it: a guess from the use, the callers are CWarShip::NearestRival and the code at 0x4B69xx).

   The object is a 0xF8-byte buffer in the original, filled by the caller:
     +0x00  the block list (game::map::BlockList::Collect writes it: a count at +0 and (x, y) block pairs from +8, at most 25)
     +0xE0  the origin x (the low word of the position)      +0xE4  the origin y (the high word)
     +0xE8  the radius                                       +0xEC  the index of the next block of the list
     +0xF0  the id of the object found last                  +0xF4  the object found last (null at the end)
   Every block's chain starts at the word 0x9A4698 + 20 * (by * 64 + bx), and each object's next id is its nextId (+0x1E). The
   chain's objects are looked up in the object table 0x738A4C (CObjectList). An object counts when it is a building (kind 8)
   with bit 0x02000000 of its flags, and when its distance from the origin is at most the radius (the distance is the larger of
   the two axis distances when the signs of the offsets agree, their sum when they differ: game::map::HexDistance is not used). */
#ifndef S4R_GAME_SIMULATION_NEARBYOBJECTITERATOR_HPP
#define S4R_GAME_SIMULATION_NEARBYOBJECTITERATOR_HPP

#include "msvc6.h"

namespace game::simulation {

class ObjectBase;

class NearbyObjectIterator {
public:
    /* 0x51C730 (thiscall, three stack arguments: x, y and radius; ret 0xC; returns this in eax): fills the block list of the position
       (BlockList::Collect, rebuilt) and starts the walk: the origin, the radius, the block index 0, no object. */
    NearbyObjectIterator *Start(int32_t x, int32_t y, int32_t radius);

    /* 0x51C780 (thiscall, no arguments; ret 0; returns al = 1 when an object was found, else 0): the next object of the walk. The
       first call after Start (or after a found object) continues the chain of the last object found (its nextId). */
    bool Next();

    /* 0x51CF60 (cdecl, four stack arguments: x, y, radius and the player; ret 0; al is the result, the upper bits of eax are not
       written): true when an object of the player (the high nibble of playerAndRace) lies within the radius of (x, y), in the 5 x 5
       blocks around it. Both sector heads of every block are walked, with the same distance as Next. */
    static bool HasObjectOfPlayerWithin(int32_t x, int32_t y, int32_t radius, int32_t player);

    uint8_t blockList[0xE0];       /* +0x00: the game::map::BlockList the Start call fills (its layout is BlockList's) */
    int32_t originX;               /* +0xE0 */
    int32_t originY;               /* +0xE4 */
    int32_t radius;                /* +0xE8 */
    uint32_t rangeIndex;           /* +0xEC */
    uint32_t index;                /* +0xF0: the id of the object found last; 0 when none */
    ObjectBase *object;            /* +0xF4: the object found last; null when none */
};

static_assert(sizeof(NearbyObjectIterator) == 0xF8, "NearbyObjectIterator size");
static_assert(offsetof(NearbyObjectIterator, originX) == 0xE0, "originX");
static_assert(offsetof(NearbyObjectIterator, originY) == 0xE4, "originY");
static_assert(offsetof(NearbyObjectIterator, radius) == 0xE8, "radius");
static_assert(offsetof(NearbyObjectIterator, rangeIndex) == 0xEC, "rangeIndex");
static_assert(offsetof(NearbyObjectIterator, index) == 0xF0, "index");
static_assert(offsetof(NearbyObjectIterator, object) == 0xF4, "object");

}

/* the hook entries (thiscall) */
game::simulation::NearbyObjectIterator *CC_THISCALL S4R_NearbyObjectIterator_Start(game::simulation::NearbyObjectIterator *self, int32_t x, int32_t y, int32_t radius); /* 0x51C730 (ret 0xC) */
uint8_t CC_THISCALL S4R_NearbyObjectIterator_Next(game::simulation::NearbyObjectIterator *self); /* 0x51C780 (ret 0) */
uint8_t CC_CDECL S4R_NearbyObjectIterator_HasObjectOfPlayerWithin(int32_t x, int32_t y, int32_t radius, int32_t player); /* 0x51CF60 (cdecl, ret 0) */

#endif
