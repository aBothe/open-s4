/* game/astar/AStarTiling.hpp - the general path finder over the tiles of the map (AStarTiling::FindPath, 0x518730, and its
   wrapper 0x519F80 that calls the callback for each cell of the path). Not an RTTI class: the name comes from the error
   messages of the original ("AStarTiling::FindPath() failed: ...").

   The rebuild is a literal translation: the original keeps its state in a 0x81080-byte stack frame, with the candidate
   list, the heap, the visited bits and the result buffer at fixed offsets (the offsets are the original's, named in
   AStarTiling.cpp). The callbacks are the function pointers the mode code stores at 0x81FE08, 0x81FE18 and 0x81FE24.
   The heap of the frame uses the same code as the game's heap helpers (util::MinHeap::SiftUp and SiftDown, 0x51A010 and
   0x51A060 are the same instructions as 0x51A0D0 and 0x51A120). */
#ifndef S4R_ASTARTILING_HPP
#define S4R_ASTARTILING_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"

namespace game::astar {

class AStarTiling {
public:
    /* 0x518730 (cdecl, four arguments: the start, the goal and the mode flags as packed positions, the result buffer; ret 0):
       the path search. Returns nonzero when a path is found. */
    static int FindPath(game::map::MapPosition start, game::map::MapPosition goal, uint8_t *result, unsigned flags);

    /* the path search's state at fixed addresses (the literal translation keeps them there; the names are guesses from the uses) */
    /* 0x81FE08: the cost callback of the mode (the function address; the names are guesses from the uses) */
    static uint32_t &ModeCostFn() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE08u)); }
    /* 0x81FE10: the goal tile (the tile index of the goal, read by the costs and the path callbacks) */
    static uint32_t &GoalTile() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE10u)); }
    /* 0x81FE18: the path callback of the mode (the function address; the end-of-search and path builders are called through it) */
    static uint32_t &ModePathFn() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE18u)); }
    /* 0x81FE1C: the mode slot (a dword: the mode code stores the mask or the level word here) */
    static uint32_t &ModeSlot() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE1Cu)); }
    /* 0x81FE20: the address of the mode slot 0x81FE1C (a pointer, stored by the mode code) */
    static uint32_t &ModeSlotPointer() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE20u)); }
    /* 0x81FE24: the distance callback of the mode (the function address) */
    static uint32_t &ModeDistanceFn() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE24u)); }
    /* 0x81FE2C: the goal position as a packed position */
    static uint32_t &GoalPosition() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE2Cu)); }
    /* 0x81FE30: the level-bit mask of the mode (stored as a dword; the level tests read its low byte) */
    static uint32_t &LevelMask() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE30u)); }
    /* 0x81FE38: the start tile */
    static uint32_t &StartTile() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0081FE38u)); }
};

/* 0x519F80 (cdecl, four arguments: the start, the goal, the callback (stdcall, ret 8, x and y), the flags; ret 0): the path search,
   then the callback for the start and for each cell of the path. Returns 1 when a path is found, else 0. */
int EnumeratePath(game::map::MapPosition start, game::map::MapPosition goal, void *callback, unsigned flags);

/* 0x509650 (cdecl, three arguments: the mode, the goal and the start as packed positions; ret 0): FindPathCost. Runs FindPath with
   the mode OR 0x2C000600 and a 0x58-byte result; returns the dword at +4 of the result when FindPath succeeds and it is positive
   (signed), otherwise 0. */
int FindPathCost(unsigned mode, unsigned goal, unsigned start);

}

/* the hook entries */
int CC_CDECL S4R_AStarTiling_FindPath(unsigned start, unsigned goal, uint8_t *result, unsigned flags);
int CC_CDECL S4R_EnumeratePath(unsigned start, unsigned goal, void *callback, unsigned flags);
int CC_CDECL S4R_FindPathCost(unsigned mode, unsigned goal, unsigned start); /* 0x509650 (ret 0) */
/* the path-building callbacks (fastcall, AStarTilingPaths.cpp) */
int CC_FASTCALL S4R_AStarTiling_PathDefaultConstruct(uint8_t *cand, uint8_t *out);
int CC_FASTCALL S4R_AStarTiling_PathGoalOnly(uint8_t *cand, uint8_t *out);
int CC_FASTCALL S4R_AStarTiling_PathSkipFlagged(uint8_t *cand, uint8_t *out);
int CC_FASTCALL S4R_AStarTiling_PathCoastConstruct(uint8_t *cand, uint8_t *out);
int CC_FASTCALL S4R_AStarTiling_PathBudgetConstruct(uint8_t *cand, uint8_t *out);
/* the callbacks (fastcall) of AStarTilingCosts.cpp */
int CC_FASTCALL S4R_AStarTiling_DistanceFast(unsigned a, unsigned b);
int CC_FASTCALL S4R_AStarTiling_DistanceScaled(unsigned a, unsigned b);
int CC_FASTCALL S4R_AStarTiling_DistanceMode(unsigned a, unsigned b);
int CC_FASTCALL S4R_AStarTiling_DistanceQuarter(unsigned a, unsigned b);
int CC_FASTCALL S4R_AStarTiling_ZeroCost(unsigned a, unsigned b);
int CC_FASTCALL S4R_AStarTiling_KindCost(unsigned kind, unsigned tile);
int CC_FASTCALL S4R_AStarTiling_DirectionCost(unsigned dir, unsigned tile);

#endif
