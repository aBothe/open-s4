/*
 * game/animals/CAnimalManager_Update.cpp - CAnimalManager::Update (0x415E80, the animal step of each game tick, called
 * from CGameRun.cpp) and CAnimalManager::Spawn (0x417070, the placement step it runs for a random cell; the name is a
 * guess, no RTTI). Spawn picks the placement mode from the cell's record and the quotas, draws a kind from the mode's
 * list and calls one of the placement functions (CAnimalManager_Place.cpp). The original's random draws are kept in
 * their order: the seed trace of a mission depends on them.
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"

namespace game {
namespace animals {

/* the game's random state (the generator object at 0xA32A04): the seed at +0x4C, the draw counter at +0x50 */
#define RANDOM_GEN()    (*(uint8_t **)0x00A32A04)
#define CELL_RECORDS    ((uint8_t *)0x007DB3A8)    /* 0x2A-byte cell records, 64 cells per row (see AnimalSpots.cpp) */
#define CELL_IDS_9A4    ((uint16_t *)0x009A4698)   /* 0x14-byte entries per cell: the object id is the first short */
#define KIND_RECORDS    ((uint8_t *)0x0068C9A4)    /* the animal kinds: 0x28-byte records (flag byte at +0, count at +0x10, limit at +0x18) */

/* the original's functions called by Update (thiscall, no arguments): the view-centred spawns, not rebuilt yet */
#define FUN_004172D0_ViewSpawn ((void (CC_THISCALL *)(CAnimalManager *))0x004172D0)
#define FUN_00417590_ViewSpawn ((void (CC_THISCALL *)(CAnimalManager *))0x00417590)

/* one step of the game's random generator: the draw counter goes up, the seed moves on; returns the new seed */
static uint32_t DrawSeed(uint8_t *gen)
{
    *(uint32_t *)(gen + 0x50) += 1;
    uint32_t seed = *(uint32_t *)(gen + 0x4C) * 0x6C078965u + 1;
    *(uint32_t *)(gen + 0x4C) = seed;
    return seed;
}

/* 0x415E80 (thiscall, no arguments): the step of one tick. Every tick the counter goes up; while the animals are
   below the maximum, two draws give a cell (x in the map's width in blocks, y in its height) and Spawn is run for it;
   every 11th tick the view-centred spawn 0x4172D0 runs (the counter is reset), and every third tick 0x417590 */
void CAnimalManager::Update()
{
    counter174 = counter174 + 1;
    if (animalCount < maxAnimals) {
        uint8_t *gen = RANDOM_GEN();
        int x = (int)((DrawSeed(gen) >> 16) % (uint32_t)cellsX);
        int y = (int)((DrawSeed(gen) >> 16) % (uint32_t)cellsY);
        Spawn(x, y);
    }
    if (counter174 > 10) {
        counter174 = 0;
        FUN_004172D0_ViewSpawn(this);
    }
    if (counter174 % 3 == 0)
        FUN_00417590_ViewSpawn(this);
}

/* 0x417070 (thiscall, two arguments: x, y): the cell (x, y) of the 64-wide grid. Its record gives the placement mode:
   8 when the record's byte at +0x20 is above 100 and no object is on the cell; 9 (near objects) when the cell has an
   object id; otherwise 1..4 by the record's tree value (+0x0E) against the three tree thresholds. Mode 1 and 5..7
   place nothing. The mode's list (tableA[mode]) gives the kind: a kind 9 becomes kind 16 half of the time. The kind's
   record decides the quotas (its flag byte zero: the non-huntable count and the mystic limit are tested). */
void CAnimalManager::Spawn(int x, int y)
{
    int cell = (y << 6) + x;

    /* the object count of the cell (+6 of its entry) against the land population (+0xF4), times 100 */
    int count = *(uint16_t *)((uint8_t *)CELL_IDS_9A4 + cell * 20 + 6);
    if (count * 100 > landPop)
        return;

    uint8_t *rec = CELL_RECORDS + cell * 42;
    int mode;
    if (CELL_IDS_9A4[cell * 10] != 0) {
        mode = 9;
    } else if (rec[0x20] > 100) {
        mode = 8;
    } else if (rec[0x21] <= 100) {
        return;
    } else {
        int trees = *(uint16_t *)(rec + 0x0E);
        if (trees >= deepTrees)
            mode = 4;
        else if (trees >= lightTrees)
            mode = 3;
        else
            mode = trees >= plainTrees ? 2 : 1;
    }

    util::DwordVector *list = tableA[mode];
    if (list->begin == 0)
        return;
    int n = (int)(list->end - list->begin);   /* the element count (the dwords of the list) */
    if (n == 0)
        return;

    uint8_t *gen = RANDOM_GEN();
    int kind = (int)list->begin[(DrawSeed(gen) >> 16) % (uint32_t)n];
    if (kind == 9) {
        /* kind 9 becomes kind 16 when a draw of ten gives 0..4 */
        uint32_t r = (DrawSeed(gen) >> 16) % 10;
        if (r < 5)
            kind = 16;
    }

    uint8_t *k = KIND_RECORDS + kind * 40;
    if (k[0] == 0) {
        if (nonHuntCount >= huntMax)
            return;
        if (*(int *)(k + 0x10) >= 0 && *(int *)(k + 0x18) >= maxMystic)
            return;
    }

    switch (mode) {
    case 2:
    case 3:
    case 4:
        PlaceRandomInBlock(kind, x, y);
        break;
    case 8:
        PlaceInBlock(kind, x, y);
        break;
    case 9:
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
