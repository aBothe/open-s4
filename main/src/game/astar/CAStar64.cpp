/**
 * @file CAStar64.cpp
 * @brief CAStar64 (base, namespace game::astar; the four classes CAStar64Normal, CAStar64Worker, CAStar64Catapult and CAStar64Ship are in `src/game/movement/` (walker policies, namespace game::movement); the four classes CAStar64Normal 0x5F7CCC, CAStar64Worker 0x5F7CD4, CAStar64Catapult 0x5F7CDC, CAStar64Ship 0x5F7CE4, one file each)
 * @details
 *   The 64x64 window search: Search 0x5194B0 (thiscall, ret 0xC), SetupWindow 0x519920, VisitedTest 0x519B70, BackStep 0x519B10 and the shared step cost (StepCost, 0x519CB0 and 0x519DE0). The four objects are at 0x81FE00, 0x81FDF0, 0x81FE04 and 0x8079D8 (vtable only); their constructors 0x5186C0, 0x5186E0, 0x518700, 0x518720 and setups 0x519C80, 0x519D50, 0x519E80, 0x519F20 (slot 0) and the eight callbacks (0x519CA0 to 0x519F60) are rebuilt. Shared: game::map::HexDistance (0x51BCA0, many callers), util::MinHeap (open list at 0x8079E0). Boundaries (original, outside the family): 0x402D70 (the settler id of an object id, object table); the caller of the window search is CWalkingBase (0x523A14, 0x524EF4, 0x52512A, 0x5254AF). Not part of this class: AStarTiling::FindPath 0x518730 and its wrapper 0x519F80 (their own heaps 0x51A010 and 0x51A060; a separate non-RTTI class, not rebuilt here). Checked: 2036 hooks, checkrets 0 mismatches; romans1 seed trace identical with the family's hooks on and off (7 of 7 lines), and the search is called in romans1 (checked with a temporary counter, removed). Self-test on a synthetic map (`S4REBUILD_SELFTEST=astar`, game/movement/CAStar64SelfTest.cpp): 18 of 18 checks ok: an open map and its replay for each of the four classes, a wall detour and its replay, a blocked goal accepted as in the original, a span of 68 refused, and the step costs of Ship, Catapult and Normal and the Worker passable test against values worked out from the disassembly. Not reached by the self-test: the object-table lookup (0x402D70, original) that the cost of a cell with a settler word uses.
 */

/*
 * game/astar/CAStar64.cpp - the window search of the CAStar64 classes (CAStar64.hpp): Search (0x5194B0), SetupWindow
 * (0x519920), VisitedTest (0x519B70), BackStep (0x519B10) and the step cost of 0x519CB0 and 0x519DE0 (StepCost).
 * The code follows the original's order of the tests and the same integer arithmetic, so that the path and the costs
 * are the same, cell by cell.
 */
#include "game/objects/MovingEntity.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/map/MapPosition.hpp"
#include "game/astar/CAStar64.hpp"
#include "game/map/HexDistance.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::astar {

const int CAStar64::kDelta[12] = { 1, 129, 128, -1, -129, -128, 1, 129, 128, -1, -129, -128 };
const int CAStar64::kTurnCost[6] = { 0, 1, 2, 3, 3, 2 };

/* the window bits: a cell is inside the 64x64 window when these bits are zero (the column is 6 bits, the row above it) */
#define CAStar64_OUTSIDE_MASK  0xFFFFE040u

/* 0x402D70 (cdecl, one argument: the id; ret 0): the id when the object of the id is a settler (kind 1), else 0. The object
   table is not part of the search, so the original function is called at its address. */
static unsigned SettlerIdOf(unsigned id)
{
    return reinterpret_cast<unsigned(CC_CDECL *)(unsigned)>(0x00402D70)(id);
}

/* the open list helpers: a push writes the item at count + 1 and sifts it up (the inline loop of the original is SiftUp) */
static void OpenPush(unsigned key, unsigned value)
{
    util::MinHeap &open = CAStar64::Open();
    int n = open.count + 1;
    open.count = n;
    open.At(n).key = static_cast<int>(key);
    open.At(n).value = static_cast<int>(value);
    open.SiftUp(n);
}

/* the pop of the search: the top item is taken (its key and value are returned), the last item moves to the top and the top
   sifts down (the original writes the top with the last item and decrements the count, then calls SiftDown(1)) */
static void OpenPop(unsigned &key, unsigned &value)
{
    util::MinHeap &open = CAStar64::Open();
    key = static_cast<unsigned>(open.At(1).key);
    value = static_cast<unsigned>(open.At(1).value);
    int count = open.count;
    open.At(1).key = open.At(count).key;
    open.At(1).value = open.At(count).value;
    open.count = count - 1;
    open.SiftDown(1);
}

/* the window coordinates of a cell from the packed form */
static inline int RowOf(unsigned cell) { return static_cast<int>(cell >> 7); }
static inline int ColOf(unsigned cell) { return static_cast<int>(cell & 0x3F); }

/* 0x519920 (cdecl, two arguments: start and goal packed positions, x in the low word, y in the high word; ret 0) */
bool CAStar64::SetupWindow(game::map::MapPosition start, game::map::MapPosition goal)
{
    const unsigned startRaw = start;
    const unsigned goalRaw = goal;
    int sx = start.X();
    int gx = goal.X();
    int sy = start.Y();
    int gy = goal.Y();
    int dx = gx - sx;
    int dy = gy - sy;
    int adx = dx < 0 ? -dx : dx;
    int ady = dy < 0 ? -dy : dy;
    int minX = sx < gx ? sx : gx;
    int minY = sy < gy ? sy : gy;
    if ((ady | adx) >= 0x40)
        return false;
    int x0 = (adx >> 1) + minX - 0x20;
    int y0 = (ady >> 1) + minY - 0x20;
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    WindowBase() = y0 * MapWidth() + x0;
    unsigned origin = (static_cast<unsigned>(y0) << 16) + static_cast<unsigned>(x0);

    unsigned startRel = startRaw - origin;
    unsigned startPacked = ((startRel >> 9) & 0xFFFFFF80u) | (startRel & 0xFFFF);
    unsigned goalRel = goalRaw - origin;
    unsigned goalPacked = ((goalRel >> 9) & 0xFFFFFF80u) | (goalRel & 0xFFFF);
    GoalCell() = goalPacked;

    for (int i = 0; i < 0x100; i++)
        VisitedBits()[i] = 0;

    StartCell() = startPacked;
    VisitedBits()[startPacked >> 5] |= 1u << (startPacked & 0x1F);
    Records()[startPacked] = 8;

    int dist = game::map::HexDistance(ColOf(goalPacked) - ColOf(startPacked), RowOf(goalPacked) - RowOf(startPacked));
    Open().count = 0;
    unsigned key = (static_cast<unsigned>(dist) << 15) | (startPacked >> 8);
    unsigned value = startPacked << 24;
    OpenPush(key, value);
    return true;
}

/* 0x519B70 (cdecl, two arguments: the cell, the new cost; ret 0) */
bool CAStar64::VisitedTest(unsigned cell, unsigned newCost)
{
    uint32_t bit = 1u << (cell & 0x1F);
    if ((VisitedBits()[cell >> 5] & bit) == 0)
        return true;

    uint32_t record = Records()[cell];
    unsigned oldCost = record >> 8;
    if (static_cast<int>(newCost) >= static_cast<int>(oldCost))
        return false;
    if ((record & 0x80) != 0)
        return true;   /* closed: not in the open list, the caller pushes it again */

    util::MinHeap &open = Open();
    int count = open.count;
    if (count < 1)
        return true;

    /* find the open item of the cell (scan from the last one down to the first) */
    int i = count;
    for (; i >= 1; i--) {
        unsigned itemCell = (static_cast<unsigned>(open.At(i).value) >> 24) | ((static_cast<unsigned>(open.At(i).key) & 0xFF) << 8);
        if (itemCell == cell)
            break;
    }
    if (i < 1)
        return true;

    /* the item is replaced by the last item, which sifts down from i; the caller pushes the cell with its new cost */
    open.At(i).key = open.At(count).key;
    open.At(i).value = open.At(count).value;
    open.count = count - 1;
    int half = (count - 1) >> 1;
    int index = i;
    int movingKey = open.At(i).key;
    int movingValue = open.At(i).value;
    while (index <= half) {
        int child = 2 * index;
        if (child < count - 1 && open.At(child).key > open.At(child + 1).key)
            child++;
        if (movingKey <= open.At(child).key)
            break;
        open.At(index).key = open.At(child).key;
        open.At(index).value = open.At(child).value;
        index = child;
    }
    open.At(index).key = movingKey;
    open.At(index).value = movingValue;
    return true;
}

/* 0x519B10 (cdecl, one argument: the path buffer; ret 0): from the goal back along the directions of the records */
void CAStar64::BackStep(uint8_t *path)
{
    unsigned cell = GoalCell();
    unsigned dir = Records()[cell] & 0x7F;
    while (dir < 6) {
        uint8_t count = path[0];
        path[0] = static_cast<uint8_t>(count + (count < 0x10 ? 1 : 0));
        uint8_t ring = static_cast<uint8_t>((path[1] + 1) & 0xF);
        path[1] = ring;
        path[2 + ring] = static_cast<uint8_t>(dir);
        cell = cell + kDelta[dir + 3];
        dir = Records()[cell] & 0x7F;
    }
}

/* the step cost (0x519CB0 for Normal with mask 5 and or 2, 0x519DE0 for Worker with mask 7 and or 0) */
int CAStar64::StepCost(unsigned cell, unsigned dir, unsigned mask, unsigned orBits)
{
    if (dir < 7) {
        uint32_t w = ::game::map::Landscape::Get().CellWords()[cell];
        if (w != 0) {
            unsigned id = SettlerIdOf(w);
            if (id != 0) {
                const auto *object = static_cast<const game::simulation::MovingEntity *>(game::simulation::CObjectList::Instance()[id]);
                uint8_t shift = static_cast<uint8_t>(object->action);
                uint32_t value = 1u << (shift & 0x1F);
                value >>= (dir >> 1);
                if (static_cast<int>(value) > 0x100)
                    value = 0x100;
                uint32_t term = (LevelBytes()[cell] & mask) | orBits;
                return static_cast<int>(value + term * 4 + 8);
            }
        }
    }
    uint32_t term = (LevelBytes()[cell] & mask) | orBits;
    return static_cast<int>(term * 4 + 8);
}

/* 0x5194B0 (thiscall, three arguments; ret 0xC): the search. The loop body is the same for the six neighbours of the start
   (the entry, which pushes without the visited test) and for the three neighbours of each popped cell (the step). */
bool CAStar64::Search(game::map::MapPosition start, game::map::MapPosition goal, uint8_t *path)
{
    path[0] = 0;
    path[1] = 0x0F;
    if (!SetupWindow(start, goal))
        return false;
    if (!Setup())
        return false;

    /* entry: the start is popped; its six neighbours are pushed (no visited test, the bitmap bit is set) */
    unsigned key, value;
    OpenPop(key, value);
    unsigned cell = (value >> 24) | ((key & 0xFF) << 8);
    for (unsigned k = 0; k < 6; k++) {
        unsigned cand = cell + kDelta[k];
        if ((cand & CAStar64_OUTSIDE_MASK) != 0)
            continue;
        if (cand == GoalCell()) {
            Records()[cand] = (value << 8) | k;
            BackStep(path);
            return true;
        }
        int row = RowOf(cand);
        int col = ColOf(cand);
        int idx = row * MapWidth() + col + WindowBase();
        if (Passable()(static_cast<unsigned>(idx)) == 0)
            continue;
        int cost = Cost()(static_cast<unsigned>(idx), 0);
        unsigned newCost = (0u /* the start's cost base */) + static_cast<unsigned>(cost) * 8 + 1;
        VisitedBits()[cand >> 5] |= 1u << (cand & 0x1F);
        Records()[cand] = (newCost << 8) | k;
        int dist = game::map::HexDistance(ColOf(GoalCell()) - col, RowOf(GoalCell()) - row);
        unsigned pushKey = ((static_cast<unsigned>(dist) << 7) + newCost) << 8 | (cand >> 8);
        unsigned pushValue = (cand << 24) | newCost;
        OpenPush(pushKey, pushValue);
    }

    /* steps: pop a cell, expand three of its six directions, until the goal or an empty open list */
    for (;;) {
        if (Open().count == 0)
            return false;
        OpenPop(key, value);
        cell = (value >> 24) | ((key & 0xFF) << 8);
        uint32_t record = Records()[cell] | 0x80;
        Records()[cell] = record;
        unsigned dir = record & 0x7F;
        unsigned d7 = dir & 7;
        int ebp = (d7 != 0 ? 0 : 6) + static_cast<int>(d7) - 1;
        int counter = 3;
        do {
            unsigned cand = cell + kDelta[ebp];
            bool skip = (cand & CAStar64_OUTSIDE_MASK) != 0;
            if (!skip && cand == GoalCell()) {
                Records()[cand] = (value << 8) | static_cast<unsigned>(ebp);
                BackStep(path);
                return true;
            }
            if (!skip) {
                int row = RowOf(cand);
                int col = ColOf(cand);
                int idx = row * MapWidth() + col + WindowBase();
                if (Passable()(static_cast<unsigned>(idx)) != 0) {
                    unsigned pdir = value & 7;
                    int turn = ebp - static_cast<int>(dir);
                    if (turn < 0)
                        turn += 6;
                    int tc = kTurnCost[turn];
                    int cb = Cost()(static_cast<unsigned>(idx), pdir);
                    unsigned newCost = (value & 0xFFFFFF) + static_cast<unsigned>(cb + tc) * 8 + (pdir < 7 ? 1u : 0u);
                    if (VisitedTest(cand, newCost)) {
                        VisitedBits()[cand >> 5] |= 1u << (cand & 0x1F);
                        Records()[cand] = (newCost << 8) | static_cast<unsigned>(ebp);
                        int dist = game::map::HexDistance(ColOf(GoalCell()) - col, RowOf(GoalCell()) - row);
                        unsigned pushKey = ((static_cast<unsigned>(dist) << 7) + newCost) << 8 | (cand >> 8);
                        unsigned pushValue = (cand << 24) | newCost;
                        OpenPush(pushKey, pushValue);
                    }
                }
            }
            counter--;
            ebp = ebp == 5 ? 0 : ebp + 1;
        } while (counter > 0);
    }
}

/* 0x5194A0 (cdecl, no arguments, ret 0): the open list is emptied: the count (0x8079E0) and the sentinel's key (0x8079E4) are 0 */
void CAStar64::ResetOpen()
{
    util::MinHeap &open = Open();
    open.count = 0;
    open.At(0).key = 0;
}

}

/* the hook entries */
bool CC_THISCALL S4R_CAStar64_Search(game::astar::CAStar64 *self, unsigned start, unsigned goal, uint8_t *path)
{
    return self->Search(game::map::MapPosition(static_cast<int>(start)), game::map::MapPosition(static_cast<int>(goal)), path);
}
bool CC_CDECL S4R_CAStar64_SetupWindow(unsigned start, unsigned goal)
{
    return game::astar::CAStar64::SetupWindow(game::map::MapPosition(static_cast<int>(start)),
                                              game::map::MapPosition(static_cast<int>(goal)));
}
bool CC_CDECL S4R_CAStar64_VisitedTest(unsigned cell, unsigned newCost) { return game::astar::CAStar64::VisitedTest(cell, newCost); }
void CC_CDECL S4R_CAStar64_BackStep(uint8_t *path) { game::astar::CAStar64::BackStep(path); }
/* 0x5194A0: thunk to CAStar64::ResetOpen (cdecl, ret 0) */
void CC_CDECL S4R_CAStar64_ResetOpen_5194A0(void)
{
    game::astar::CAStar64::ResetOpen();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}
