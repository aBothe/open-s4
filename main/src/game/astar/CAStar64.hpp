/* game/astar/CAStar64.hpp - the 64x64 window path search of the walking objects (RTTI CAStar64Normal, CAStar64Worker,
   CAStar64Catapult, CAStar64Ship; the vtables 0x5F7CCC, 0x5F7CD4, 0x5F7CDC, 0x5F7CE4). This is the base: the search (0x5194B0),
   the window setup (0x519920), the visited test (0x519B70), the back-step (0x519B10), the cost of a step shared by the
   Normal, Worker and Catapult classes, and the search state, which is kept in fixed globals (not in the objects: the four
   objects are empty, they hold only the vtable, at 0x81FE00, 0x81FDF0, 0x81FE04 and 0x8079D8).
   The search state and the open list are read and written at fixed addresses, so the accessors below own them.
   Cells are packed positions: row * 128 + column, with the column in the low 6 bits (a cell is inside the 64x64 window
   when the bits 6 and 13 and up are zero). The open list is the min-heap util::MinHeap at 0x8079E0; an item's key is
   ((distance << 7) + cost) << 8 | (cell >> 8), its value is (cell << 24) | cost. */
#ifndef S4R_CASTAR64_HPP
#define S4R_CASTAR64_HPP

#include "game/astar/WindowSearchState.hpp"
#include "game/astar/PathSearchState.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "util/MinHeap.hpp"

namespace game::astar {

class CAStar64 {
public:
    /* the callbacks of a class: fastcall; passable(cell) is nonzero for a cell the walker may enter (0x81FE3C),
       cost(cell, dir) is the step cost into the cell (0x81FE40) */
    typedef int (CC_FASTCALL *PassableProc)(unsigned cell);
    typedef int (CC_FASTCALL *CostProc)(unsigned cell, unsigned dir);

    /* slot 0 of the vtable: the class's own setup (it installs its two callbacks); returns false when the search may not run.
       0x519C80 (Normal), 0x519D50 (Worker), 0x519E80 (Catapult), 0x519F20 (Ship). */
    virtual bool Setup() = 0;

    /* 0x5194B0 (thiscall, three arguments: the start and the goal packed positions, the path buffer; ret 0xC): the search.
       The path buffer gets its count at [0], a ring index at [1] and up to 16 directions from [2]. Returns true when the goal
       is reached. */
    bool Search(game::map::MapPosition start, game::map::MapPosition goal, uint8_t *path);

    /* 0x519920 (cdecl, two arguments: start, goal; ret 0): the 64x64 window of the two positions; sets the window base, the
       goal in window coordinates, clears the visited bitmap and pushes the start. Returns false when the two are too far apart. */
    static bool SetupWindow(game::map::MapPosition start, game::map::MapPosition goal);

    /* 0x519B70 (cdecl, two arguments: the cell, the new cost; ret 0): the visited test. Returns true when the cell is accepted
       with that cost (new, or cheaper than before); an open item of the cell is removed from the open list then. */
    static bool VisitedTest(unsigned cell, unsigned newCost);

    /* 0x519B10 (cdecl, one argument: the path buffer; ret 0): writes the directions from the goal back to the start. */
    static void BackStep(uint8_t *path);

    /* the cost of a step shared by the Normal, Worker and Catapult classes (0x519CB0 and 0x519DE0): the settler table entry of
       the cell's cost word, the level bits of the cell, the mask of the level bits (5 for Normal, 7 for Worker) and the bits
       or-ed in (2 for Normal, 0 for Worker). */
    static int StepCost(unsigned cell, unsigned dir, unsigned mask, unsigned orBits);

    /* the callbacks and the setup helpers of the classes */
    static PassableProc &Passable() { return reinterpret_cast<PassableProc &>(::game::astar::PathSearchState::Instance().passable); }
    static CostProc &Cost() { return reinterpret_cast<CostProc &>(::game::astar::PathSearchState::Instance().cost); }

    /* the search state (0x81F9E8 goal in window coordinates, 0x81F9EC window base, 0x81F9F0 visited bitmap, 0x8179E4 the start,
       0x8179E8 the record of each cell: cost << 8 | direction, bit 7 is "closed") */
    static unsigned &GoalCell() { return reinterpret_cast<unsigned &>(::game::astar::PathSearchState::Instance().goalCell); }
    static int &WindowBase() { return reinterpret_cast<int &>(::game::astar::PathSearchState::Instance().windowBase); }
    static uint32_t *VisitedBits() { return ::game::astar::PathSearchState::Instance().visitedBits; }
    static unsigned &StartCell() { return ::game::astar::WindowSearchState::Instance().startCell; }
    static uint32_t *Records() { return ::game::astar::WindowSearchState::Instance().records; }
    static util::MinHeap &Open() { return reinterpret_cast<util::MinHeap &>(::game::astar::WindowSearchState::Instance().open); }
    /* 0x5194A0 (cdecl, no arguments, ret 0): empties the open list: its count (+0) and the key of the sentinel (+4) become 0. Static. */
    static void ResetOpen();

    /* the map tables the callbacks read (the map's data; not owned by this class) */
    static uint8_t *BlockedBytes() { return game::map::Landscape::Get().CellFlags(); }
    
    static uint8_t *LevelBytes() { return game::map::Landscape::Get().StepFlags(); }
    static int MapWidth() { return game::map::Landscape::Get().Size(); }

    /* the 6 neighbour offsets in packed form (the table repeats, so index 6 to 11 are the same); the back-step uses the
       same table three entries on (the opposite direction); the turn costs by the difference of two directions */
    static const int kDelta[12];
    static const int kTurnCost[6];
};

}

/* the hook entries of the base (the search is thiscall with three arguments; the helpers are cdecl) */
bool CC_THISCALL S4R_CAStar64_Search(game::astar::CAStar64 *self, unsigned start, unsigned goal, uint8_t *path);
bool CC_CDECL S4R_CAStar64_SetupWindow(unsigned start, unsigned goal);
bool CC_CDECL S4R_CAStar64_VisitedTest(unsigned cell, unsigned newCost);
void CC_CDECL S4R_CAStar64_BackStep(uint8_t *path);
void CC_CDECL S4R_CAStar64_ResetOpen_5194A0(void);

#endif
