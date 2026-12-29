/* game/astar/PathSearchState.hpp - the variables of the two path searches (CAStar64 and AStarTiling), 0x81F9E8 to 0x81FE44
 * in the original, one block: AStarTiling::FindPath reads a table through modeSlotPointer, which can point at modeSlot and
 * then runs on into the members behind it. */
#ifndef S4R_GAME_ASTAR_PATHSEARCHSTATE_HPP
#define S4R_GAME_ASTAR_PATHSEARCHSTATE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::astar {

struct PathSearchState {
    /* CAStar64: the window search */
    uint32_t goalCell;
    int32_t  windowBase;
    uint32_t visitedBits[0x100];
    uint8_t  worker[4];             /* the CAStar64Worker object */
    uint32_t unknown40C;
    uint32_t workerClassValue;
    uint32_t unknown414;
    uint8_t  normal[4];             /* the CAStar64Normal object */
    uint8_t  catapult[4];           /* the CAStar64Catapult object */
    /* AStarTiling: the tile search; see its accessors */
    uint32_t modeCostFn;
    uint32_t cellTableBase;
    uint32_t goalTile;
    uint32_t searchPlayerMask;
    uint32_t modePathFn;
    uint32_t modeSlot;
    uint32_t modeSlotPointer;
    uint32_t modeDistanceFn;
    uint32_t distanceMode;
    uint32_t goalPosition;
    uint32_t levelMask;
    uint32_t startPosition;
    uint32_t startTile;
    /* CAStar64: the callbacks of the running search */
    uint32_t passable;
    uint32_t cost;

    static PathSearchState &Instance() { static PathSearchState state{}; return state; } /* 0x81F9E8 */
};

static_assert(sizeof(PathSearchState) == 0x45C, "PathSearchState size");
static_assert(offsetof(PathSearchState, worker) == 0x408, "worker");
static_assert(offsetof(PathSearchState, modeCostFn) == 0x420, "modeCostFn");
static_assert(offsetof(PathSearchState, modeSlot) == 0x434, "modeSlot");
static_assert(offsetof(PathSearchState, startTile) == 0x450, "startTile");
static_assert(offsetof(PathSearchState, cost) == 0x458, "cost");

} // namespace game::astar

#endif
