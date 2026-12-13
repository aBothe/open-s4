/**
 * @file CAnimalManager_Update.cpp
 * @brief CAnimalManager::Update (0x415E80, the animal step of each tick, called from `CGameRun.cpp`) and CAnimalManager::Spawn (0x417070, a guess at the name: the placement step for one cell of the 64-wide grid: the mode from the cell's record (8, 9, or 1..4 by the tree value), a kind from the mode's list (kind 9 becomes 16 half of the time), the quota tests of the kind's record, then PlaceRandomInBlock / PlaceInBlock / PlaceNearObjects)
 * @details
 *   The view spawns it calls (every 11th tick 0x4172D0 and every 3rd tick 0x417590, in `CAnimalManager_View.cpp`, with 0x4173C0 and 0x415910 as their helpers) are rewritten too. Boundary: the method at slot 8 of `CEffects` (vtable 0x5D6F74, method 0x4A38F0; the effects object at +0x24 of the logic object at 0xA32A28; it works on the effects table at +0x4226), a separate subsystem, is still the original's, and so are the graphics engine calls. Checked: `checkrets.py` 0 mismatches of 861 hooks; Romans 1 and ao_maya1 seed traces identical with both hooks, with `Update` only and with `Spawn` only left out (6 of 6 lines each); after the view spawns: identical with `Update` left out (original Update calls the rebuilt view spawns) and with the whole chain left out (6 of 6 lines each). The mode 8 path (PlaceInBlock) is not reached in these runs.
 */

/*
 * game/animals/CAnimalManager_Update.cpp - CAnimalManager::Update (0x415E80, the animal step of each game tick, called
 * from CGameRun.cpp) and CAnimalManager::Spawn (0x417070, the placement step it runs for a random cell; the name is a
 * guess, no RTTI). Spawn picks the placement mode from the cell's record and the quotas, draws a kind from the mode's
 * list and calls one of the placement functions (CAnimalManager_Place.cpp). The original's random draws are kept in
 * their order: the seed trace of a mission depends on them.
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "util/DwordVector.hpp"

namespace game {
namespace animals {

/* the game's values */
#define LCG_MUL               0x6C078965u     /* the generator's multiplier: seed * LCG_MUL + 1 */
#define MAP_LEVEL_LIMIT       100             /* a cell's level above this (with no object) takes MODE_IN_BLOCK */
#define LAND_POP_SCALE        100             /* the object count times this against the land population */
#define NEAR_OBJECT_KIND      9               /* a kind 9 becomes KIND_REPLACEMENT half of the time */
#define KIND_REPLACEMENT      16
#define TICKS_PER_VIEW_CELLS  10              /* the counter above this: ViewSpawnCells (every 11th tick) */
#define TICKS_PER_VIEW_BLOCK  3               /* every third tick: ViewSpawnBlock */

/* the modes of Spawn */
#define MODE_TREES_NONE       1
#define MODE_TREES_PLAIN      2
#define MODE_TREES_LIGHT      3
#define MODE_TREES_DEEP       4
#define MODE_IN_BLOCK         8               /* PlaceInBlock */
#define MODE_NEAR_OBJECTS     9               /* PlaceNearObjects */

/* the game's random state (the generator object at 0xA32A04), the cell tables and the kinds */
#define RANDOM_GEN()          (*(uint8_t **)0x00A32A04)
#define CELL_RECORDS          ((uint8_t *)0x007DB3A8)  /* the cell records (0x2A bytes each), see AnimalSpots.cpp */
#define CELL_IDS_9A4          ((uint16_t *)0x009A4698) /* the 0x14-byte entries per cell; the object id is the first short */
#define KIND_RECORDS          ((uint8_t *)0x0068C9A4)  /* the animal kinds (0x28 bytes each) */

/* one step of the game's random generator: the draw counter goes up, the seed moves on; returns the new seed */
static uint32_t DrawSeed(uint8_t *gen)
{
    *(uint32_t *)(gen + 0x50) += 1;
    uint32_t seed = *(uint32_t *)(gen + 0x4C) * LCG_MUL + 1;
    *(uint32_t *)(gen + 0x4C) = seed;
    return seed;
}

/* 0x415E80 (thiscall, no arguments): the step of one tick. Every tick the counter goes up; while the animals are
   below the maximum, two draws give a cell (x in the map's width in blocks, y in its height) and Spawn is run for it;
   every 11th tick the view-centred spawn ViewSpawnCells runs (the counter is reset), and every third tick ViewSpawnBlock */
void CAnimalManager::Update()
{
    counter174 = counter174 + 1;
    if (animalCount < maxAnimals) {
        uint8_t *gen = RANDOM_GEN();
        int x = (int)((DrawSeed(gen) >> 16) % (uint32_t)cellsX);
        int y = (int)((DrawSeed(gen) >> 16) % (uint32_t)cellsY);
        Spawn(x, y);
    }
    if (counter174 > TICKS_PER_VIEW_CELLS) {
        counter174 = 0;
        ViewSpawnCells();
    }
    if (counter174 % TICKS_PER_VIEW_BLOCK == 0)
        ViewSpawnBlock();
}

/* 0x417070 (thiscall, two arguments: x, y): the cell (x, y) of the 64-wide grid. Its record gives the placement mode:
   MODE_IN_BLOCK when the record's byte at +0x20 is above MAP_LEVEL_LIMIT and no object is on the cell; MODE_NEAR_OBJECTS
   when the cell has an object id; otherwise MODE_TREES_* by the record's tree value (+0x0E) against the three
   thresholds. Modes 1 (plain), 5..7 place nothing. The mode's list (tableA[mode]) gives the kind: a NEAR_OBJECT_KIND
   becomes KIND_REPLACEMENT half of the time. The kind's record decides the quotas (its flag byte zero: the
   non-huntable count and the mystic limit are tested). */
void CAnimalManager::Spawn(int x, int y)
{
    int cell = (y << 6) + x;

    /* the object count of the cell (+6 of its entry) against the land population, times LAND_POP_SCALE */
    int count = *(uint16_t *)((uint8_t *)CELL_IDS_9A4 + cell * 20 + 6);
    if (count * LAND_POP_SCALE > landPop)
        return;

    uint8_t *rec = CELL_RECORDS + cell * 42;
    int mode;
    if (CELL_IDS_9A4[cell * 10] != 0) {
        mode = MODE_NEAR_OBJECTS;
    } else if (rec[0x20] > MAP_LEVEL_LIMIT) {
        mode = MODE_IN_BLOCK;
    } else if (rec[0x21] <= MAP_LEVEL_LIMIT) {
        return;
    } else {
        int trees = *(uint16_t *)(rec + 0x0E);
        if (trees >= deepTrees)
            mode = MODE_TREES_DEEP;
        else if (trees >= lightTrees)
            mode = MODE_TREES_LIGHT;
        else
            mode = trees >= plainTrees ? MODE_TREES_PLAIN : MODE_TREES_NONE;
    }

    util::DwordVector *list = tableA[mode];
    if (list->first == 0)
        return;
    int n = (int)(list->last - list->first);   /* the element count (the dwords of the list) */
    if (n == 0)
        return;

    uint8_t *gen = RANDOM_GEN();
    int kind = (int)list->first[(DrawSeed(gen) >> 16) % (uint32_t)n];
    if (kind == NEAR_OBJECT_KIND) {
        /* the kind becomes KIND_REPLACEMENT when a draw of 0..9 gives 0..4 */
        uint32_t r = (DrawSeed(gen) >> 16) % 10;
        if (r < 5)
            kind = KIND_REPLACEMENT;
    }

    uint8_t *k = KIND_RECORDS + kind * 40;
    if (k[0] == 0) {
        if (nonHuntCount >= huntMax)
            return;
        if (*(int *)(k + 0x10) >= 0 && *(int *)(k + 0x18) >= maxMystic)
            return;
    }

    switch (mode) {
    case MODE_TREES_PLAIN:
    case MODE_TREES_LIGHT:
    case MODE_TREES_DEEP:
        PlaceRandomInBlock(kind, x, y);
        break;
    case MODE_IN_BLOCK:
        PlaceInBlock(kind, x, y);
        break;
    case MODE_NEAR_OBJECTS:
        PlaceNearObjects(kind, x, y);
        break;
    default:
        break;
    }
}

}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CAnimalManager_Update(game::animals::CAnimalManager *self) { self->Update(); }
void CC_THISCALL S4R_CAnimalManager_Spawn(game::animals::CAnimalManager *self, int x, int y) { self->Spawn(x, y); }
