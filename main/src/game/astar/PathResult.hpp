/* game/astar/PathResult.hpp - the answer of the path search (0x58 bytes): a ring of the last 16 path positions */
#ifndef S4R_PATHRESULT_HPP
#define S4R_PATHRESULT_HPP

#include "msvc6.h"

namespace game::astar {

struct PathResult {
    int32_t  unknown00;
    int32_t  cost;        /* +0x04: what PathCost returns when above 0 */
    int32_t  unknown08;
    int32_t  count;       /* +0x0C: the positions left */
    int32_t  ring;        /* +0x10: the index of the next one */
    uint32_t entries[16]; /* +0x14: packed positions */
    uint32_t unknown54;
};
static_assert(offsetof(PathResult, cost) == 0x04, "cost");
static_assert(offsetof(PathResult, count) == 0x0C, "count");
static_assert(offsetof(PathResult, ring) == 0x10, "ring");
static_assert(offsetof(PathResult, entries) == 0x14, "entries");
static_assert(sizeof(PathResult) == 0x58, "PathResult is 0x58 bytes");

}

#endif
