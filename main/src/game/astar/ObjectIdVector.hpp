/* game/astar/ObjectIdVector.hpp - the list of 16-bit object ids that 0x4679E0 reads: begin at +0x04, end (one past the last id) at
   +0x08. The name is a guess from the use; the original's vector has no RTTI name in this pass. The word at +0x00 is not read by
   0x4679E0. Namespace game::astar. */
#ifndef S4R_GAME_ASTAR_OBJECTIDVECTOR_HPP
#define S4R_GAME_ASTAR_OBJECTIDVECTOR_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::astar {

struct ObjectIdVector {
    uint32_t headerWord; /* +0x00: not read by 0x4679E0 */
    uint16_t *first;     /* +0x04: the first id */
    uint16_t *end;       /* +0x08: one past the last id */
};

static_assert(offsetof(ObjectIdVector, first) == 0x04, "first");
static_assert(offsetof(ObjectIdVector, end) == 0x08, "end");

}

#endif
