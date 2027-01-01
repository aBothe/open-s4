/**
 * @file CAStar64SelfTest.cpp
 * @brief the self-test of the search and the costs (synthetic 128x64 map, globals saved and restored, 18 checks)
 * @details
 *   run only in the test build (`build.cmd test`) when `S4REBUILD_SELFTEST=astar` is set; logs "CAStar64 selftest: ..." lines to Exe\S4Rebuild.log
 */

/*
 * game/astar/CAStar64SelfTest.cpp - the self-test of the window search (see CAStar64SelfTest.hpp).
 *
 * The path is written backwards from the goal (BackStep): the k-th written direction is the step into the cell before it,
 * the ring index of the k-th write is k (the start index of the ring is 0x0F, so the first write goes to index 0). Replaying
 * the path from the start therefore uses the written directions in reverse order, each as the index of the neighbour
 * offset (kDelta) from the cell the step starts at.
 */
#ifdef S4R_TESTS

#include "msvc6.h"
#include "util/Log.hpp"
#include "game/astar/CAStar64.hpp"
#include "game/movement/CAStar64Normal.hpp"
#include "game/movement/CAStar64Worker.hpp"
#include "game/movement/CAStar64Catapult.hpp"
#include "game/movement/CAStar64Ship.hpp"
#include "util/MinHeap.hpp"

namespace game::astar {

namespace {

const int kTestWidth = 128;
const int kTestCells = 128 * 64;

/* the synthetic map (the tables are read through the pointers the callbacks use) */
uint8_t g_blocked[kTestCells];
uint16_t g_costWords[kTestCells];
uint8_t g_levels[kTestCells];
uint16_t g_windowClass[kTestCells];   /* 0x681DFC: the window class word of each window cell (Worker) */
uint16_t g_mapClass[kTestCells];      /* 0x9A4124: the class word of each map cell (Worker) */
uint16_t g_catapultWords[kTestCells]; /* 0x68299C: the word of each map cell (Catapult) */
uint16_t g_shipWords[kTestCells];     /* 0xA094C8: the word of each map cell (Ship; the low byte is the cost nibble) */

/* the saved state of the globals the test replaces */
struct SavedState {
    uint8_t *blocked;
    uint16_t *costWords;
    uint8_t *levels;
    int width;
    int heapCount;
    CAStar64::PassableProc passable;
    CAStar64::CostProc cost;
    uint16_t *windowClass;
    uint16_t *mapClass;
    uint16_t *catapultWords;
    uint16_t *shipWords;
    uint32_t recordTen;
    int catapultOffsets[7];
};

/* the record of value 10 in the table of 20-byte records at 0x9040FC (its high word is the class value) */
uint32_t *RecordTen()
{
    return reinterpret_cast<uint32_t *>(0x009040FC + 10 * 20);
}

SavedState Save()
{
    SavedState s;
    s.blocked = CAStar64::BlockedBytes();
    s.costWords = game::map::Landscape::Get().CellWords();
    s.levels = CAStar64::LevelBytes();
    s.width = CAStar64::MapWidth();
    s.heapCount = CAStar64::Open().count;
    s.passable = CAStar64::Passable();
    s.cost = CAStar64::Cost();
    s.windowClass = *reinterpret_cast<uint16_t **>(0x00681DFC);
    s.mapClass = *reinterpret_cast<uint16_t **>(0x009A4124);
    s.catapultWords = *reinterpret_cast<uint16_t **>(0x0068299C);
    s.shipWords = *reinterpret_cast<uint16_t **>(0x00A094C8);
    s.recordTen = *RecordTen();
    for (int i = 0; i < 7; i++)
        s.catapultOffsets[i] = reinterpret_cast<const int *>(0x00681E58)[i];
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
    *reinterpret_cast<uint16_t **>(0x00681DFC) = s.windowClass;
    *reinterpret_cast<uint16_t **>(0x009A4124) = s.mapClass;
    *reinterpret_cast<uint16_t **>(0x0068299C) = s.catapultWords;
    *reinterpret_cast<uint16_t **>(0x00A094C8) = s.shipWords;
    *RecordTen() = s.recordTen;
    for (int i = 0; i < 7; i++)
        reinterpret_cast<int *>(0x00681E58)[i] = s.catapultOffsets[i];
}

/* puts the test tables in place; the caller restores them with Restore */
void UseTestTables()
{
    *reinterpret_cast<uint8_t **>(0x00681CF0) = g_blocked;
    *reinterpret_cast<uint16_t **>(0x00681E08) = g_costWords;
    *reinterpret_cast<uint8_t **>(0x00681E04) = g_levels;
    *reinterpret_cast<int *>(0x006829A8) = kTestWidth;
    *reinterpret_cast<uint16_t **>(0x00681DFC) = g_windowClass;
    *reinterpret_cast<uint16_t **>(0x009A4124) = g_mapClass;
    *reinterpret_cast<uint16_t **>(0x0068299C) = g_catapultWords;
    *reinterpret_cast<uint16_t **>(0x00A094C8) = g_shipWords;
    for (int i = 0; i < 7; i++)
        reinterpret_cast<int *>(0x00681E58)[i] = 0;   /* the catapult's neighbour offsets: none (every neighbour is the cell itself) */
}

/* the open map: nothing blocked, no cost words, no levels; every class table is set so that every cell is passable */
void ClearTables()
{
    for (int i = 0; i < kTestCells; i++) {
        g_blocked[i] = 0;
        g_costWords[i] = 0;
        g_levels[i] = 0;
        g_windowClass[i] = 10;    /* at least 10, and the record of 10 has the class value */
        g_mapClass[i] = 10;
        g_catapultWords[i] = 1;   /* word minus one is below 0xBFFF */
        g_shipWords[i] = 0xC000;  /* bits 0xC300 equal to 0xC000 */
    }
    *RecordTen() = 0x00010000u;  /* the class value 1 */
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
        if (index < 0 || index >= kTestCells)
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

/* a search from the global positions (x low word, y high word) */
bool Search(CAStar64 &search, int sx, int sy, int gx, int gy, uint8_t *path)
{
    unsigned start = (static_cast<unsigned>(sy) << 16) | static_cast<unsigned>(sx);
    unsigned goal = (static_cast<unsigned>(gy) << 16) | static_cast<unsigned>(gx);
    return search.Search(start, goal, path);
}

/* the open-map check of one class: start (10, 10) to goal (14, 12) */
void CheckOpenMap(CAStar64 &search, const char *name)
{
    uint8_t path[18];
    ClearTables();
    bool found = Search(search, 10, 10, 14, 12, path);
    S4R_Log("CAStar64 selftest: %s open map reaches the goal: %s", name, found ? "ok" : "FAILED");
    if (!found) {
        failures++;
        return;
    }
    bool replay = ReplayPath(path, CAStar64::StartCell(), CAStar64::GoalCell());
    S4R_Log("CAStar64 selftest: %s open map path replays to the goal: %s", name, replay ? "ok" : "FAILED");
    if (!replay)
        failures++;
}

/* the check of a wall with a gap: the wall is the column 12 from row 5 to 15, the path from (10, 10) to (14, 10) goes around it */
void CheckWall(CAStar64 &search)
{
    uint8_t path[18];
    ClearTables();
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
void CheckBlockedGoal(CAStar64 &search)
{
    uint8_t path[18];
    ClearTables();
    g_blocked[10 * kTestWidth + 14] = 1;
    bool found = Search(search, 10, 10, 14, 10, path);
    Report("blocked goal is reached (goal test before the passable test, as in the original)", found);
}

/* the check of positions too far apart for the 64x64 window: from column 2 to column 70 (a span of 68) */
void CheckTooFar(CAStar64 &search)
{
    uint8_t path[18];
    ClearTables();
    bool found = Search(search, 2, 2, 70, 2, path);
    Report("positions too far apart give no path", !found);
}

/* the step costs of the classes with values worked out from the disassembly (no settler object is involved: the cost
   words are zero, so the fallback of StepCost gives the level term) */
void CheckCosts()
{
    ClearTables();
    /* Normal: level 0 gives the term (0 & 5) | 2 = 2, so the cost is 2 * 4 + 8 = 16 */
    Report("Normal step cost of a level-0 cell is 16", game::movement::CAStar64Normal::CellCost(100, 0) == 16);
    /* Ship: the byte 0x35 has the low nibble 5, so 4 << 5 = 128; the direction 0 keeps it, plus 0x10 */
    g_shipWords[100] = 0x0035;
    Report("Ship step cost for direction 0 is 144", game::movement::CAStar64Ship::CellCost(100, 0) == 144);
    Report("Ship step cost for direction 7 is 80", game::movement::CAStar64Ship::CellCost(100, 7) == 80);
    /* Catapult: no neighbour has a cost word of 1 to 7 (all zero), so the cost is 0x10 */
    Report("Catapult step cost with no counting neighbour is 16", game::movement::CAStar64Catapult::CellCost(100, 0) == 16);
    Report("Catapult step cost for direction 7 is 16", game::movement::CAStar64Catapult::CellCost(100, 7) == 16);
    /* Worker: the class word of a cell below 10 is not passable */
    g_mapClass[100] = 3;
    Report("Worker cell with a class word below 10 is not passable", game::movement::CAStar64Worker::CellPassable(100) == 0);
}

}

int CAStar64SelfTest()
{
    failures = 0;
    SavedState saved = Save();
    UseTestTables();

    /* the object of each class holds only its vtable: the constructors set it (the same as the game's start-up code) */
    game::movement::CAStar64Normal::Construct();
    game::movement::CAStar64Worker::Construct();
    game::movement::CAStar64Catapult::Construct();
    game::movement::CAStar64Ship::Construct();

    CheckOpenMap(game::movement::CAStar64Normal::Instance(), "Normal");
    CheckOpenMap(game::movement::CAStar64Worker::Instance(), "Worker");
    CheckOpenMap(game::movement::CAStar64Catapult::Instance(), "Catapult");
    CheckOpenMap(game::movement::CAStar64Ship::Instance(), "Ship");
    CheckWall(game::movement::CAStar64Normal::Instance());
    CheckBlockedGoal(game::movement::CAStar64Normal::Instance());
    CheckTooFar(game::movement::CAStar64Normal::Instance());
    CheckCosts();

    Restore(saved);
    S4R_Log("CAStar64 selftest: %d check(s) failed", failures);
    return failures;
}

}

#endif /* S4R_TESTS */
