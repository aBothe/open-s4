/* game/astar/RangeTally.hpp - RangeTally (the name is a guess): the tally of the objects around a position within a radius, by owner
   relation to a player (own, not allied, and the sum of their weights). Namespace game::astar. The class holds no state: the
   function is a static member because the original is a plain cdecl routine with no object. */
#ifndef S4R_RANGETALLY_HPP
#define S4R_RANGETALLY_HPP

#include "msvc6.h"

namespace game::astar {

class RangeTally {
public:
    /* 0x51D530 (cdecl, five arguments: the out pointer (six dwords), x, y, the radius and the player; ret 0): Count. Fills the six
       out dwords from the objects of the block records of the range cells (see game::map::BlockList::Collect) whose tile is in the same sector as
       the position: out[0] and out[2] are the count of idx 1, out[1] the count of idx 0, out[3] the weight sum of idx 0, out[4] the
       count of idx 2 and out[5] the weight sum of idx 1. idx = (owner is the player ? 1 : 0) + (owner's team bit not set ? 2 : 0). */
    static void Count(uint32_t *out, int32_t x, int32_t y, int32_t radius, int32_t player);

    /* 0x51D740 (cdecl, five arguments: the out pointer (four dwords), x, y, the radius and the player; ret 0): CountLinked. The same
       range walk as Count, but only for objects of type 0xC. It counts them per relation index idx (as Count does) and, for objects
       with the flag 0x2000000, walks the list at the object's +0x58 block (+0x1A8, begin at +4, end at +8) and adds the counts of
       the type-2 and type-3 objects of that list and their weights. Out: out[0] = the count of idx 1, out[1] = the type-2 count
       of idx 1, out[2] = the type-3 count of idx 1, out[3] = the weight sum of idx 1 plus its kind increments. */
    static void CountLinked(uint32_t *out, int32_t x, int32_t y, int32_t radius, int32_t player);
};

}

void CC_CDECL S4R_RangeTally_Count(uint32_t *out, int32_t x, int32_t y, int32_t radius, int32_t player); /* 0x51D530 (ret 0) */
void CC_CDECL S4R_RangeTally_CountLinked(uint32_t *out, int32_t x, int32_t y, int32_t radius, int32_t player); /* 0x51D740 (ret 0) */

#endif
