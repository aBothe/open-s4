/*
 * game/movement/CAStar64SelfTest.cpp - the self-test of the window search (see CAStar64SelfTest.hpp).
 *
 * The path is written backwards from the goal (BackStep): the k-th written direction is the step into the cell before it,
 * the ring index of the k-th write is k (the start index of the ring is 0x0F, so the first write goes to index 0). Replaying
 * the path from the start therefore uses the written directions in reverse order, each as the index of the neighbour
 * offset (kDelta) from the cell the step starts at.
 */
#include "s4.h"
#include "game/movement/CAStar64.hpp"
#include "game/movement/CAStar64Normal.hpp"
#include "util/MinHeap.hpp"

namespace game::movement {

namespace {

const int kTestWidth = 128;

/* the synthetic map (the tables are read through the pointers the callbacks use) */
uint8_t g_blocked[128 * 64];
uint16_t g_costWords[128 * 64];
uint8_t g_levels[128 * 64];

/* the saved state of the globals the test replaces */
struct SavedState {
    uint8_t *blocked;
    uint16_t *costWords;
    uint8_t *levels;
    int width;
    int heapCount;
    CAStar64::PassableProc passable;
    CAStar64::CostProc cost;
};

SavedState Save()
{
    SavedState s;
    s.blocked = CAStar64::BlockedBytes();
    s.costWords = CAStar64::CostWords();
    s.levels = CAStar64::LevelBytes();
    s.width = CAStar64::MapWidth();
    s.heapCount = CAStar64::Open().count;
    s.passable = CAStar64::Passable();
    s.cost = CAStar64::Cost();
    return s;
}

void Restore(const SavedState &s)
{
    *reinterpret_cast<uint8_t **>(0x00681CF0) = s.blocked;
    *reinterpret_cast<uint16_t **>(0x00681E08) = s.costWords;
    *reinterpret_cast<uint8_t **>(0x00681E04) = s.levels;
    *reinterpret_cast<int *>(0x006829A8) = s.width;
    CAStar64::Open().count = s.heapCount;
    CAStar64::Passable() = s.passable;
    CAStar64::Cost() = s.cost;
}

/* the packed cell of (x, y) in the window of the search (row * 128 + column) */
unsigned Packed(int x, int y)
{
    return (static_cast<unsigned>(y) << 7) | static_cast<unsigned>(x);
}

/* the start and goal are given as global positions (x low word, y high word) */
unsigned Global(int x, int y)
{
    return (static_cast<unsigned>(y) << 16) | static_cast<unsigned>(x);
}

/* replays the path of the last search from the start packed cell; returns true when it reaches the goal through passable
   cells in at most 16 steps */
bool ReplayPath(const uint8_t *path, unsigned startCell, unsigned goalCell)
{
    int count = path[0];
    if (count < 1 || count > 16)
        return false;
    unsigned cell = startCell;
    for (int k = count - 1; k >= 0; k--) {
        unsigned dir = path[2 + k];
        if (dir >= 6)
            return false;
        cell += CAStar64::kDelta[dir];
        unsigned row = cell >> 7;
        unsigned col = cell & 0x3F;
        if (col >= 64 || row >= 64)
            return false;
        int index = CAStar64::WindowBase() + static_cast<int>(row) * kTestWidth + static_cast<int>(col);
        if (index < 0 || index >= 128 * 64)
            return false;
        if ((g_blocked[index] & 1) != 0)
            return false;
    }
    return cell == goalCell;
}

int failures = 0;

void Report(const char *name, bool ok)
{
    if (!ok)
        failures++;
    S4R_Log("CAStar64 selftest: %s: %s", name, ok ? "ok" : "FAILED");
}

/* a search from the global positions; the path buffer is filled, the search result returned */
bool Search(CAStar64 &search, int sx, int sy, int gx, int gy, uint8_t *path)
{
    return search.Search(Global(sx, sy), Global(gx, gy), path);
}

}

/* the check of an open map: start (10, 10) to goal (14, 12) */
static void CheckOpenMap(CAStar64 &search)
{
    uint8_t path[18];
    for (int i = 0; i < 128 * 64; i++) {
        g_blocked[i] = 0;
        g_costWords[i] = 0;
        g_levels[i] = 0;
    }
    bool found = Search(search, 10, 10, 14, 12, path);
    Report("open map reaches the goal", found);
    if (found) {
        unsigned start = CAStar64::StartCell();
        unsigned goal = CAStar64::GoalCell();
        Report("open map path replays to the goal", ReplayPath(path, start, goal));
    }
}

/* the check of a wall with a gap: the wall is the column 12 from row 5 to 15, the path from (10, 10) to (14, 10) goes around it */
static void CheckWall(CAStar64 &search)
{
    uint8_t path[18];
    for (int i = 0; i < 128 * 64; i++) {
        g_blocked[i] = 0;
        g_costWords[i] = 0;
        g_levels[i] = 0;
    }
    for (int y = 5; y <= 15; y++)
        g_blocked[y * kTestWidth + 12] = 1;
    bool found = Search(search, 10, 10, 14, 10, path);
    Report("wall reaches the goal", found);
    if (found) {
        Report("wall path replays around the wall", ReplayPath(path, CAStar64::StartCell(), CAStar64::GoalCell()));
        Report("wall path is longer than the straight line", path[0] > 4);
    }
}

/* the check of a blocked goal: the original tests the goal cell before its passable test, so a blocked goal is reached
   (the callers check the goal themselves); the rebuild keeps that order */
static void CheckBlockedGoal(CAStar64 &search)
{
    uint8_t path[18];
    for (int i = 0; i < 128 * 64; i++) {
        g_blocked[i] = 0;
        g_costWords[i] = 0;
        g_levels[i] = 0;
    }
    g_blocked[10 * kTestWidth + 14] = 1;
    bool found = Search(search, 10, 10, 14, 10, path);
    Report("blocked goal is reached (goal test before the passable test, as in the original)", found);
}

/* the check of positions too far apart for the 64x64 window: from column 2 to column 70 (a span of 68) */
static void CheckTooFar(CAStar64 &search)
{
    uint8_t path[18];
    for (int i = 0; i < 128 * 64; i++) {
        g_blocked[i] = 0;
    }
    bool found = Search(search, 2, 2, 70, 2, path);
    Report("positions too far apart give no path", !found);
}

int CAStar64SelfTest()
{
    failures = 0;
    SavedState saved = Save();

    *reinterpret_cast<uint8_t **>(0x00681CF0) = g_blocked;
    *reinterpret_cast<uint16_t **>(0x00681E08) = g_costWords;
    *reinterpret_cast<uint8_t **>(0x00681E04) = g_levels;
    *reinterpret_cast<int *>(0x006829A8) = kTestWidth;

    /* the Normal class: its setup installs the callbacks (through the search's virtual setup call) */
    CAStar64Normal::Construct();
    CAStar64Normal &search = CAStar64Normal::Instance();
    CheckOpenMap(search);
    CheckWall(search);
    CheckBlockedGoal(search);
    CheckTooFar(search);

    Restore(saved);
    S4R_Log("CAStar64 selftest: %d check(s) failed", failures);
    return failures;
}

}
