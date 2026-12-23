/* game/map/NeighbourWalk.hpp - the neighbour walk 0x434140: the state of a walk over the neighbours of a cell (the state is the
   object, the original's ecx). Two stack arguments: the x and y outputs; thiscall, ret 8.
   The state is four dwords. Each step reads the offset pair (signed bytes dx, dy) at index i of the table at 0x66E6EC (4 bytes
   per index), stores i + 1 back into the state, and tests the cell (baseX + dx, baseY + dy): it is taken when both coordinates
   are below the map size (unsigned). The walk ends with false when the index passes the end (signed compare). The callers are
   CSoldierRole (its state is the same four dwords) and CAIAgentPioneers (its state has more fields after these four). */
#ifndef S4R_GAME_MAP_NEIGHBOURWALK_HPP
#define S4R_GAME_MAP_NEIGHBOURWALK_HPP

#include "msvc6.h"

namespace game::map {

class NeighbourWalk {
public:
    /* 0x434140 (thiscall, two stack arguments: the x and the y outputs; ret 8): the next neighbour that is on the map. On a hit the
       outputs get the cell's x and y, the state keeps the index after the tested one, and true is returned. Otherwise the index
       runs to the end and false is returned. A start index above the end returns false without a change. */
    bool Step(int32_t *x, int32_t *y);

    int32_t index; /* +0x00: the next neighbour index (stored back after each try) */
    int32_t baseX; /* +0x04: the cell's x, the offsets are added to it */
    int32_t baseY; /* +0x08: the cell's y */
    int32_t end;   /* +0x0C: the last index that is tried (signed compare) */
};

static_assert(sizeof(NeighbourWalk) == 0x10, "NeighbourWalk size");
static_assert(offsetof(NeighbourWalk, index) == 0x00, "index");
static_assert(offsetof(NeighbourWalk, baseX) == 0x04, "baseX");
static_assert(offsetof(NeighbourWalk, baseY) == 0x08, "baseY");
static_assert(offsetof(NeighbourWalk, end) == 0x0C, "end");

}

/* the hook entry of NeighbourWalk::Step (0x434140, thiscall, two stack arguments; ret 8) */
bool CC_THISCALL S4R_NeighbourWalk_Step(game::map::NeighbourWalk *self, int32_t *x, int32_t *y);

#endif
