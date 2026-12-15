/**
 * @file CWalking_Walk.cpp
 * @brief CWalkingBase::Walk (0x523EA0, slot 3 of all five walker vtables)
 * @details
 *   the walker's state machine: one call runs up to 32 steps; the state is the dword at +0x08 and the jump table 0x5246D8 gives the states 0 to 9 (one function per state: the scan (slot 4) for 0, 2 and 5, the fixed results for 1 and 4, the spread of the job list (SpreadJob 0x523B20) and the back-step for 3 and 6, GoalCheck for 7, FindPath (0x518730) into the path ring for 8, the path ring and the search (slot 17, the CAStar64 wrapper) for 9). The ship's checks (kind 4) are in WalkShip. Checked: romans1, vikings1 and mayans1 seed traces identical with Walk and HexDirection skipped (7 of 7 each); a mutation that swaps state 6's targets changes 3 of 7 romans1 lines; the viking boat test (viking-ship-move.ps1) with the hooks on and off: 8 of 8 tick lines identical, no crash. Counted (temporary logs, removed): the viking boat test runs the ship branch (kind 4) 8 times, in state 6, and the ship also runs states 3, 8 and 9 (1 to 8 times each); romans1 and the boat test together never run states 1, 2, 4 and 5. The sub-branches that depend on the path ring (state 9 with a job list) are verified by reading only.
 */

/*
 * game/movement/CWalking_Walk.cpp - CWalkingBase::Walk (0x523EA0, slot 3 of all five walker vtables): the walker's state
 * machine. A call runs up to 32 steps; the state is the dword at +0x08 (State / SetState) and the jump table at 0x5246D8
 * gives the step of each state (0 to 9). Each step is one function below, named after its state; a step returns true
 * when the call ends with the value it returns (the original's "ret 4" with eax), false when the loop goes on.
 *
 * The states (from the listing):
 *   0  slot 4 (the scan) with the argument, | 0x10          1  state 2, returns 0x48
 *   2  slot 4 | 0x50                                          3  the job list's spread and the flags choose 0, 4 or 5
 *   4  returns 0x28                                           5  slot 4 | 0x30
 *   6  walks towards the waypoint (the back-step buffer gives the next direction, HexDirection the one to the waypoint)
 *   7  GoalCheck, then state 8 unless GoalCheck set another state (the trace text of the original)
 *   8  FindPath from the position to the goal; the result is the path ring; then state 9
 *   9  takes the next position of the path ring, or searches (slot 17) for a path to it
 */
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/map/HexDistance.hpp"
#include "game/map/MapPosition.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/WalkFrame.hpp"
#include "game/movement/WalkKinds.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/map/CellIndex.hpp"
#include "game/CObjectList.hpp"

using game::simulation::CObjectList;

namespace game {
namespace movement {

/* the tables of the cells and of the objects (the same addresses as in CWalking.cpp) */
#define WALK_CELL_FLAGS_TABLE (*(uint8_t **)0x00681CF0)
#define WALK_CELL_COST_TABLE  (*(uint16_t **)0x00681E08)
#define WALK_CELL_RECORD_TABLE (*(uint16_t **)0x00681DFC)
#define WALK_RECORD_BASE  ((uint8_t *)0x009040F8)
#define WALK_RECORD_LISTS ((uint8_t *)0x00904108)   /* +0x10 of a record (20 bytes): a pointer to a list of words */
#define WALK_CELL_WORD    (*(uint16_t **)0x00A094C8)   /* a word per cell (the ship word of game::movement::CAStar64Ship) */
#define WALK_GOAL_STEPS   ((int *)0x005F7FC8)          /* the six packed steps (y << 16 | x) of a direction */

/* the texts of the original's traces (0x660990 and 0x660938) */
static const char kWalkBlockedText[] = ">>>>>> CWalking::Walk(): Waypoint blocked! <<<<<<";
static const char kWalkStateText[] = "### CWalkingBase::Walk(): STATE_EX_GOAL_CHECK has changed walk state! New state %i. ###";


/* the cell of a packed position (x in the low word, y in the high word): y * row width + x */
game::map::CellIndex CWalking::CellOf(game::map::MapPosition at)
{
    return game::map::Landscape::Get().Fine(at);
}

/* the virtual slots (the vtables differ in their overrides, so every call goes through the vtable) */
static int VCallScan(CWalking *w, int a, int b)                /* slot 4, ret 8 */
{
    return ((int (CC_THISCALL *)(void *, int, int))VFUNC(w, 4))(w, a, b);
}
int CWalking::CallCellFlagClear(int cell)           /* slot 5, ret 4: a bool in al, the original tests al */
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(this, 5))(this, cell) & 0xFF;
}
static int VCallRecordValue(CWalking *w, int index)            /* slot 7, ret 4 */
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 7))(w, index);
}
static int VCallSlot13(CWalking *w, int a)                     /* slot 13, ret 4 */
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 13))(w, a);
}
static int VCallRecordIndex(CWalking *w, int cell)             /* slot 16, ret 4 */
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 16))(w, cell);
}
static int VCallSearch(CWalking *w, int start, int goal, uint8_t *out)   /* slot 17, ret 0xC: the search */
{
    return ((int (CC_THISCALL *)(void *, int, int, uint8_t *))VFUNC(w, 17))(w, start, goal, out);
}

/* the waypoint is one step away and the walker on the next cell is entitled to it (0x523F9C to 0x523FFF): true when
   the state becomes 9 (the caller stops the step); false when the waypoint check failed */
static bool WaypointNear(CWalking *w, game::map::MapPosition arg)
{
    const game::map::MapPosition wpAt(w->waypoint);
    const game::map::MapPosition argAt(arg);
    int d = game::map::HexDistance(wpAt.FineX() - argAt.FineX(), wpAt.FineY() - argAt.FineY());
    if (d != 1)
        return false;
    const game::map::CellIndex cell = CWalking::CellOf(w->waypoint);
    if ((WALK_CELL_FLAGS_TABLE[cell] & 1) != 0)
        return false;
    int cost = WALK_CELL_COST_TABLE[cell];
    if (cost == 0)
        return false;
    game::simulation::MovingEntity *entity = static_cast<game::simulation::MovingEntity *>(CObjectList::Instance()[cost]);
    if (entity == 0)
        return false;
    CWalking *other = entity->walker;
    if (other == 0)
        return false;
    if (other->State() != 6)
        return false;
    if (static_cast<int>(other->waypoint) != static_cast<int>(arg))
        return false;
    return true;
}

/* the common end of states 6 (0x5240CA): the waypoint is not a wall (slot 5), else the walker waits or is blocked;
   dir is the direction of the step (edi in the original, the value the call returns) */
static bool WalkCommon(CWalking *w, WalkFrame &f, int &ret, int dir);

static bool WalkCommon(CWalking *w, WalkFrame &f, int &ret, int dir)
{
    if (WalkEndHandler walkEnd = WalkKinds::WalkEnd(w->kind))   /* 0x5240CA: the kind's own end of state 6 (the ship's is 0x5245A7) */
        return walkEnd(w, f, ret, dir);
    const game::map::CellIndex cell = CWalking::CellOf(w->waypoint);
    if (w->CallCellFlagClear(cell) != 0) {   /* 0x5240F4: the waypoint is free: return the direction */
        ret = dir;
        return true;
    }
    if (f.blockedOnce) {                 /* 0x524115: trace it and state 7 */
        S4R_Trace(kWalkBlockedText);
        w->SetState(7);
        return false;
    }
    f.blockedOnce = true;                /* 0x524104 */
    w->SetState(9);
    return false;
}

/* the walker is not at its waypoint (0x52407B): the direction from the position to the waypoint, if one step */
static bool WalkAway(CWalking *w, WalkFrame &f, int &ret)
{
    const game::map::MapPosition wpAt(w->waypoint);
    const game::map::MapPosition argAt(f.arg);
    int dx = wpAt.FineX() - argAt.FineX();
    int dy = wpAt.FineY() - argAt.FineY();
    if (game::map::HexDistance(dx, dy) != 1) {
        w->SetState(9);                  /* 0x5240A1 */
        return false;
    }
    int dir = static_cast<int>(game::map::HexDirection(dx, dy)); /* 0x5240AD */
    return WalkCommon(w, f, ret, dir);
}

/* state 6 at the waypoint or after a failed check (0x524024): the next direction comes from the back-step buffer */
static bool WalkWaypoint(CWalking *w, WalkFrame &f, int &ret)
{
    if (static_cast<int>(w->waypoint) != static_cast<int>(f.arg))
        return WalkAway(w, f, ret);
    w->stepCount = 0;                    /* 0x524031 */
    if (w->backCount == 0) {             /* 0x5241C9 */
        w->SetState(9);
        return false;
    }
    int dir = w->backDirs[w->backIndex]; /* 0x52403C */
    w->waypoint = f.arg.Plus(static_cast<uint32_t>(WALK_GOAL_STEPS[dir]));
    w->backCount = (uint8_t)(w->backCount - 1);
    w->backIndex = (uint8_t)((w->backIndex - 1) & 0xF);
    return WalkCommon(w, f, ret, dir);
}

/* state 6 (0x523F33) */
static bool State6(CWalking *w, WalkFrame &f, int &ret)
{
    if (!f.wayFailed) {
        int count = w->stepCount + 1;    /* 0x523F3F */
        w->stepCount = count;
        if (count > 0x10) {              /* 0x52458A: the scan (slot 4) with state 7 */
            w->stepCount = 0;
            w->SetState(7);
            ret = VCallScan(w, f.arg, 0);
            return true;
        }
        if (count <= 2) {                /* 0x523F9C */
            if (WaypointNear(w, f.arg)) {
                w->SetState(9);          /* 0x5241C9 path via 0x524490 */
                return false;
            }
            f.wayFailed = true;          /* 0x52401F */
        } else {
            /* 0x523F56: the goal's distance: state 3 when the flag bit 0x2000 is set and the distance is 3 or less,
               else state 9 */
            const game::map::MapPosition goalAt(w->goal);
            const game::map::MapPosition argAt(f.arg);
            int d = game::map::HexDistance(goalAt.FineX() - argAt.FineX(), goalAt.FineY() - argAt.FineY());
            int t = ((w->stateFlags >> 13) & 1) != 0 && d <= 3;
            w->SetState(t ? 3 : 9);
            return false;
        }
    }
    return WalkWaypoint(w, f, ret);
}

/* state 8 (0x52415C): FindPath from the position to the goal into the path buffer at +0x48 */
static bool State8(CWalking *w, WalkFrame &f, int &ret)
{
    int r = game::astar::AStarTiling::FindPath(f.arg, w->goal14, reinterpret_cast<uint8_t *>(&w->pathGoal),
                                  (unsigned)w->stateFlags);
    if (r == 0) {                        /* 0x52448D: state 1 */
        w->SetState(1);
        return false;
    }
    int flagBit = (w->stateFlags >> 6) & 1;
    if (r < 0 && flagBit != 0) {         /* 0x52418C: the goal is the path's first position */
        int g = w->pathGoal;
        w->goal = game::map::MapPosition(g);
        w->goal14 = game::map::MapPosition(g);
        w->cell20 = CWalking::CellOf(game::map::MapPosition(g));
    }
    /* 0x5241AA: the next position is the path ring's entry at the index; the ring's count and index step back */
    w->nextPos = game::map::MapPosition(w->pathRing[w->pathIndex]);
    if (w->pathCount > 0) {
        w->pathCount = w->pathCount - 1;
        w->pathIndex = (w->pathIndex - 1) & 0xF;
    }
    w->SetState(9);                      /* 0x5241C9 */
    return false;
}

/* the search for the next position (0x5243A6 to 0x52448D): slot 17 from the position to the target; then the waypoint,
   the spread of the job list and state 6, or state 7 at the first failure and state 1 at the second */
static bool WalkSearch(CWalking *w, WalkFrame &f, int &ret)
{
    const game::map::MapPosition target = (static_cast<int>(w->nextPos) == static_cast<int>(w->goal14)) ? w->goal : w->nextPos;   /* 0x5243A6 */
    int ok = VCallSearch(w, f.arg, target, &w->backCount) & 0xFF;     /* 0x5243C4 */
    if (ok == 0) {                       /* 0x524466 */
        if (f.noPathOnce) {              /* 0x524480 */
            w->SetState(1);
            return false;
        }
        f.noPathOnce = true;
        w->SetState(7);
        return false;
    }
    /* 0x5243CF: the next direction of the search buffer, the waypoint, and one step back in the buffer */
    int dir = w->backDirs[w->backIndex];
    w->waypoint = f.arg.Plus(static_cast<uint32_t>(WALK_GOAL_STEPS[dir]));
    w->backCount = (uint8_t)(w->backCount - 1);
    w->backIndex = (uint8_t)((w->backIndex - 1) & 0xF);
    if (w->linkNext != 0 && w->linkPrev == 0) {   /* 0x524412 */
        int sum = w->waypoint;  /* the waypoint plus the steps of the rest of the buffer */
        int count = w->backCount;
        for (int k = 0; k < count; k++) {
            int idx = (w->backIndex - k) & 0xF;
            sum += WALK_GOAL_STEPS[w->backDirs[idx]];
        }
        w->word44 = sum;                 /* 0x52444E */
        w->SpreadJob(sum, 0x40000);      /* 0x523B20 */
    }
    w->SetState(6);                      /* 0x524459 */
    (void)ret;
    return false;
}

/* state 9 (0x5241D5) */
static bool State9(CWalking *w, WalkFrame &f, int &ret)
{
    if (w->word44 != 0) {                /* 0x5241DA */
        if (w->linkPrev == 0 && w->linkNext != 0) {   /* 0x5241FA */
            bool skipCount = false;
            if (w->word44 >= 0) {        /* 0x524202: the distance of the argument from word44 */
                const game::map::MapPosition wordAt(w->word44);
                const game::map::MapPosition argAt(f.arg);
                int d = game::map::HexDistance(argAt.FineX() - wordAt.FineX(), argAt.FineY() - wordAt.FineY());
                if (d > 2)
                    skipCount = true;    /* 0x52426D */
            }
            if (!skipCount) {            /* 0x524229: count the job list */
                int members = 0;
                int big = 0;
                for (CWalking *m = w->linkNext; m != 0; m = m->linkNext) {
                    if (VCallSlot13(m, 0) >= 6)
                        big++;
                    members++;
                }
                if (big > (members >> 2)) {   /* 0x524251 */
                    w->word44 = -1;      /* 0x5246B6 */
                    ret = VCallScan(w, f.arg, 0) | 0x10;
                    return true;
                }
            }
        } else {
            w->word44 = 0;               /* 0x524266 */
        }
    }
    /* 0x52426D */
    if (static_cast<int>(w->nextPos) == static_cast<int>(w->goal14))         /* 0x524271: the search */
        return WalkSearch(w, f, ret);
    if (w->pathCount == 0) {             /* 0x52427B */
        w->SetState(8);
        return false;
    }
    if (w->pathFlag == 0 && w->pathCount < 2) {   /* 0x524286 */
        w->SetState(8);
        return false;
    }
    /* 0x5242A3: the records of the argument's cell and of the next position's cell */
    const game::map::CellIndex argCell = CWalking::CellOf(f.arg);
    int v1 = VCallRecordValue(w, argCell);      /* slot 7 */
    int v2 = VCallRecordIndex(w, argCell);      /* slot 16 */
    const game::map::CellIndex nextCell = CWalking::CellOf(w->nextPos);
    int v16 = VCallRecordIndex(w, nextCell);
    if (VCallRecordValue(w, nextCell) != v1) {  /* 0x5242F8 */
        w->SetState(8);
        return false;
    }
    for (;;) {
        /* 0x524300: the record of the next position is the argument's record: take the next path position */
        bool hit = (v16 == v2);
        if (!hit) {
            /* the list of the record v16 holds v2 (a count byte, then words); none of them: the search */
            uint8_t *list = *reinterpret_cast<uint8_t **>(WALK_RECORD_LISTS + 20 * v16);
            int count = list[0];
            if (count <= 0)
                return WalkSearch(w, f, ret);
            const uint8_t *words = list + 4;
            bool found = false;
            for (int i = 0; i < count; i++) {
                int word = (int)(words[2 * i] | (words[2 * i + 1] << 8));
                if (word == v2) {
                    found = true;
                    break;
                }
            }
            if (!found)
                return WalkSearch(w, f, ret);
        }
        /* 0x524339: the next position of the path ring, the ring steps back */
        w->nextPos = game::map::MapPosition(w->pathRing[w->pathIndex]);
        if (w->pathCount > 0) {
            w->pathCount = w->pathCount - 1;
            w->pathIndex = (w->pathIndex - 1) & 0xF;
        }
        /* 0x524358 */
        if (static_cast<int>(w->nextPos) == static_cast<int>(w->goal14))
            return WalkSearch(w, f, ret);
        if (w->pathCount <= 0) {
            w->SetState(8);
            return false;
        }
        const game::map::CellIndex nc = CWalking::CellOf(w->nextPos);
        v16 = VCallRecordIndex(w, nc);
        if (VCallRecordValue(w, nc) != v1) {
            w->SetState(8);
            return false;
        }
    }
}

/* the step of the state of the walker (0x523F20: the jump table; a state above 9 is state 1 here) */
static bool WalkStep(CWalking *w, WalkFrame &f, int &ret)
{
    int st = w->State();
    if ((uint32_t)st > 9) {
        w->SetState(1);
        return false;
    }
    switch (st) {
    case 0:                              /* 0x5244B8 */
        ret = VCallScan(w, f.arg, 0) | 0x10;
        return true;
    case 1:                              /* 0x5244CD */
        w->word44 = 0;
        w->SetState(2);
        ret = 0x48;
        return true;
    case 2:                              /* 0x5244E6 */
        ret = VCallScan(w, f.arg, 0) | 0x50;
        return true;
    case 3: {                            /* 0x5244FB */
        CWalking *next = w->linkNext;
        CWalking *prev = w->linkPrev;
        w->word44 = 0;
        if (prev == 0 && next != 0)
            w->SpreadJob(w->goal14, 0);  /* 0x523B20 */
        if ((w->stateFlags & 0x40000) != 0) {   /* 0x524528 */
            w->SetState(0);
            ret = 0x18;
            return true;
        }
        if ((w->stateFlags & 0x4000) != 0) {    /* 0x524544 */
            w->SetState(4);
            ret = 0x28;
            return true;
        }
        w->SetState(5);                  /* 0x52455F */
        ret = 0x28;
        return true;
    }
    case 4:                              /* 0x524659 */
        ret = 0x28;
        return true;
    case 5:                              /* 0x524575 */
        ret = VCallScan(w, f.arg, 0) | 0x30;
        return true;
    case 6:                              /* 0x523F33 */
        return State6(w, f, ret);
    case 7:                              /* 0x52412E: GoalCheck with state 8, then the state it leaves */
        w->SetState(8);
        w->GoalCheck(f.arg);
        {
            int now = w->State();
            if (now != 8)
                S4R_Trace(kWalkStateText, now);
        }
        return false;
    case 8:                              /* 0x52415C */
        return State8(w, f, ret);
    case 9:                              /* 0x5241D5 */
        return State9(w, f, ret);
    }
    return false;
}

/* 0x523EA0 (thiscall, one argument; ret 4) */
int CWalking::Walk(game::map::MapPosition pos)
{
    WalkFrame f;
    f.arg = pos;
    f.wayFailed = false;
    f.blockedOnce = false;
    f.noPathOnce = false;
    /* 0x523EA0: a walker that is in no job list and not at its goal sets its position (slot 2) */
    if (linkHead == 0 && static_cast<int>(this->pos) != static_cast<int>(goal))
        SetPosition(this->pos, stateFlags & 0xFFF43060);
    /* 0x523EDB: a state outside 0 to 5 clears flag 0x20000 and checks the goal */
    int st = State();
    if (st < 0 || st > 5) {
        stateFlags &= 0xFFFDFFFF;
        GoalCheck(f.arg);
    }
    for (int step = 0; step < 0x20; step++) {
        int ret = 0;
        if (WalkStep(this, f, ret))
            return ret;
    }
    SetState(7);                         /* 0x5244A2 */
    return 8;
}

}
}

int CC_THISCALL S4R_CWalkingBase_Walk(game::movement::CWalking *self, int pos)
{
    return self->Walk(game::map::MapPosition(pos));
}
