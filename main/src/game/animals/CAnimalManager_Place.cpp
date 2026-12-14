/**
 * @file CAnimalManager_Place.cpp
 * @brief spawn
 * @details
 *   `src/game/animals/CAnimalManager_Place.cpp` (update)
 *   also 0x415890 (`PlaceAnimal`: the cell must be free, the creation is the original's 0x417240 (called by address), the counts +0xF8, and +0xFC and the kind's count +0x1C for kinds not huntable) and 0x415C70 (`PlaceInBlock`: the first free cell of the 14x14 inner cells of a block gets the animal). Checked: `PlaceAnimal` runs 17 times in a Romans 1 start, identical trace with and without the hooks; Vikings 1 and Mayans 1 identical too. Re-checked after the table access through `GAME_VAR` (0x681CF0, 0x681E08, 0x681E0C are pointer variables): Romans 1 seed trace identical with `PlaceAnimal` and `PlaceNearObjects` installed and left out (7 of 7 lines, `seedrun.ps1 -Skip`). `PlaceInBlock` is reached now: in `dark01` it runs 8 times in 15 s (kind 2), called by the rebuilt `CAnimalManager::Spawn` (case 8, see CAnimalManager_Update.cpp). Not in the Romans 1, Vikings 1, Mayans 1 or ao_maya1 starts. A seed-trace check of `dark01` with and without the rebuilt Spawn is identical (16 of 16 lines; `seedrun.ps1 -Mission dark01 -Fast -Skip CAnimalManager::Spawn`). Its hook is not installed: only the rebuilt Spawn calls it. The case 8 dispatcher was at 0x417070 (jump table at 0x417214, before the rewrite). Case 8 is taken when the cell has no object id (word at 0x9A4698 is 0) and the cell record byte at +0x20 (records of 0x2A bytes at 0x7DB3A8) is above 100. The dispatcher's entry is 0x417070 (its body is 0x417075 on, after the prologue bytes), called only from 0x415EF6 in `CAnimalManager::Update` (0x415E80), which the game tick calls every frame from 0x4E515F (`CGameRun.cpp`). Case 8 needs a cell record byte +0x20 above 100 with no object id. In Romans 1, Vikings 1 and Mayans 1 (fast starts, about 105 ticks each, a temporary per-tick count over all cells, removed) no cell ever had +0x20 above 0, so case 8 was not taken in these missions. The add-on mission "1. Mayamission" (ao_maya1, Add On â†’ Mayakampagne, reached by clicks: the add-on campaign is not in the fast path and its briefing is not `CStateBriefing`) has animals at the start and ran 77 ticks with the same count: no cell above 0, so case 8 was not taken there either. A longer run (390 ticks, about 28 s, past the first spawns at about 20 in-game seconds: F7 shows the elapsed time) stayed at 0 throughout. Other maps (fast starts, probe per tick): `dark01` had 59 cells above 100 without an object id from tick 1 to tick 204 (constant), `AO_trojan01` 3 cells, `MD_roman1` 119 cells; `roman01`, `viking01`, `maya01`, `AO_settle1` and `MD_maya1` had none. The dispatcher's random pick and table decide whether the case is taken; that was not checked on these maps. Its caller `PlaceRandomInBlock` (0x4159E0) is installed now (see the random start row below).
 *
 *   `src/game/animals/CAnimalManager_Place.cpp` (midpoint)
 *   when the cell has more than two cell groups (CountCellGroups), the building of the record (flag 8) and its chain partner (or a neighbour's record) give the midpoint; the cell takes an animal if free, of terrain 0x10 and flags 5 clear. Checked: 2 calls in a Romans 1 start, identical trace with and without the hook (low coverage: the placement itself was not seen).
 *
 *   `src/game/animals/CAnimalManager_Place.cpp` (random start)
 *   Installed. Its earlier divergence (the random counter off by 8 draws from tick 10 of Romans 1) is gone after the table access through `GAME_VAR` (0x681E0C is a pointer variable), most likely the cause (not isolated). Checked: Romans 1 seed trace identical with and without it (7 of 7 lines, `seedrun.ps1 -Skip CAnimalManager::PlaceRandomInBlock`); each call makes exactly two draws, matching the original's counter at each tick (temporary log, removed).
 *
 *   six neighbours (offsets at 0x5F7F68), the first in bounds and of the kind test ends it. Bounds as in the original: y is checked against cellsX (+0x11C) and x against cellsY (+0x120), inclusive, so the y bound is the map's width; correct only on square maps (not verified whether maps are square). The initialiser that calls it is in CAnimalManager_Init.cpp.
 */

/*
 * CAnimalManager_Place.cpp - the placement of the animals (CAnimalManager.hpp): the neighbour test 0x4177F0.
 * The initialiser 0x415340 is still original.
 */
#include "s4.h"
#include "game/Landscape.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/AnimalCreate.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"
#include "game/objects/ObjectKind.hpp"

using game::simulation::CObjectList;

namespace game {
namespace animals {
#define CELL_FLAGS(i)      (GAME_VAR(uint8_t *, 0x00681CF0)[i])   /* 0x681CF0 and 0x681E08 are pointer variables */
#define CELL_IDS_681E08(i) (GAME_VAR(int16_t *, 0x00681E08)[i])
}
}

namespace game {
namespace animals {

/* 0x4177F0 (thiscall, three arguments): six neighbour offsets (dx, dy as ints at 0x5F7F68, the pairs eight bytes
   apart). The first neighbour whose cell is in the bounds and of the kind test ends the search. The bounds are
   the original's: y against cellsX, x against cellsY, both inclusive. */
bool CAnimalManager::HasNearCell(int test, int x, int y)
{
    const int *offsets = (const int *)0x005F7F68;
    for (int p = 0; p < 6; p++) {
        int dx = offsets[p * 2];
        int dy = offsets[p * 2 + 1];
        int cx = x + dx;
        int cy = y + dy;
        if (cy >= 0 && cy <= cellsX && cx >= 0 && cx <= cellsY && MatchesCell(test, cx, cy))
            return true;
    }
    return false;
}


/* 0x415890 (thiscall, three arguments) */
int CAnimalManager::PlaceAnimal(int x, int y, int kind)
{
    int W = game::Landscape::Get().Size();
    if (!CellIsFree(W * y + x))
        return 0;
    /* the creation stays the original's (0x417240): it is not rebuilt yet */
    int result = S4R_CreateAnimal(x, y, kind);
    animalCount++;
    AnimalKind *k = FindKind(kind);
    if (k->huntable == 0) {
        nonHuntCount++;
        if (k->race >= 0)
            k->placed++;
    }
    return result;
}

/* 0x415C70 (thiscall, three arguments): the cells 1..14 of the block, row by row; the first one that is kept
   (flag bit 2 set, free, the id table empty) takes the animal */
void CAnimalManager::PlaceInBlock(int kind, int blockX, int blockY)
{
    int W = game::Landscape::Get().Size();
    int base = (W * blockY + blockX) * 0x10 + 1 + W;
    for (int row = 1; row <= 14; row++) {
        for (int col = 1; col <= 14; col++) {
            int idx = base + (row - 1) * W + (col - 1);
            if ((CELL_FLAGS(idx) & 4) != 0 && CellIsFree(idx) && (CELL_FLAGS(idx) & 1) == 0 && CELL_IDS_681E08(idx) == 0) {
                PlaceAnimal(blockX * 0x10 + col, blockY * 0x10 + row, kind);
                return;
            }
        }
    }
}


/* 0x4159E0 (thiscall, three arguments) */
void CAnimalManager::PlaceRandomInBlock(int kind, int blockX, int blockY)
{
    int W = game::Landscape::Get().Size();
    int base = (W * blockY + blockX) * 0x10;
    uint8_t *gen = *(uint8_t **)0x00A32A04;

    /* two draws (each one counts) give the start column and row */
    *(int *)(gen + 0x50) = *(int *)(gen + 0x50) + 1;
    uint32_t s1 = *(uint32_t *)(gen + 0x4C) * 0x6C078965u + 1;
    *(uint32_t *)(gen + 0x4C) = s1;
    int uc = (int)((s1 >> 16) & 0xF);
    *(int *)(gen + 0x50) = *(int *)(gen + 0x50) + 1;
    uint32_t s2 = *(uint32_t *)(gen + 0x4C) * 0x6C078965u + 1;
    *(uint32_t *)(gen + 0x4C) = s2;
    int ur = (int)((s2 >> 16) & 0xF);

    uint8_t *terrain = GAME_VAR(uint8_t *, 0x00681E0C); /* a pointer variable (the map's level bytes, see CLogic g_mapLevel) */
    for (int r = 0; r < 14; r++) {
        if (ur < 16) {
            if (ur < 2)
                ur = 2;
        } else {
            ur -= 16;
        }
        for (int c = 1; c < 16; c++) {
            if (uc < 16) {
                if (uc < 1)
                    uc = 1;
            } else {
                uc -= 16;
            }
            int idx = ur * W + uc + base;
            uint8_t t = terrain[idx];
            if ((t & 0xF0) == 0x70 && (t & 0xF) != 0 && CellIsFree((ur - 2) * W + uc - 1 + base)) {
                int cx = blockX * 0x10 - 1 + uc;
                int cy = blockY * 0x10 - 2 + ur;
                int cell = cy * W + cx;
                if ((CELL_FLAGS(cell) & 1) == 0 && CELL_IDS_681E08(cell) == 0) {
                    PlaceAnimal(cx, cy, kind);
                    return;
                }
            }
            uc++;
        }
        ur++;
    }
}


/* 0x415D50 (thiscall, three arguments) */
void CAnimalManager::PlaceNearObjects(int kind, int x, int y)
{
    int W = game::Landscape::Get().Size();
    if (CountCellGroups(x, y) <= 2)
        return;
    uint16_t *records = (uint16_t *)0x009A4698; /* 0x14 bytes per cell; the id is the first short */
    int recIdx = y * 0x40 + x;
    uint16_t id = records[recIdx * 0x14 / 2];
    game::simulation::ObjectBase *first = CObjectList::Instance()[id];
    if (first == 0 || first->kind != game::simulation::ObjectKind::Building)
        return;
    uint16_t nextId = (uint16_t)(first->field1C >> 16);   /* the high half of field1C: the next object's id */
    if (nextId == 0) {
        const int *offsets = (const int *)0x005F7F68;
        for (int p = 0; p < 6; p++) {
            int dx = offsets[p * 2];
            int dy = offsets[p * 2 + 1];
            nextId = records[((dy + y) * 0x40 + dx + x) * 0x14 / 2];
            if (nextId != 0)
                break;
        }
        if (nextId == 0)
            return;
    }
    game::simulation::ObjectBase *second = CObjectList::Instance()[nextId];
    if (second == 0 || second->kind != game::simulation::ObjectKind::Building)
        second = 0;
    int x1 = first->pos.FineX();
    int y1 = first->pos.FineY();
    int x2 = second->pos.FineX();
    int y2 = second->pos.FineY();
    int mx = x1 + (x2 - x1) / 2;
    int my = y1 + (y2 - y1) / 2;
    int cell = W * my + mx;
    uint8_t *terrain = game::Landscape::Get().Bytes(); /* the map's cells */
    if (CellIsFree(cell) && (terrain[cell * 4 + 1] & 0xF0) == 0x10 && (CELL_FLAGS(cell) & 5) == 0 &&
        CELL_IDS_681E08(cell) == 0)
        PlaceAnimal(mx, my, kind);
}

}
}

/* the hook entry (thiscall, three arguments) */
bool CC_THISCALL S4R_CAnimalManager_HasNearCell(game::animals::CAnimalManager *self, int test, int x, int y)
{
    return self->HasNearCell(test, x, y);
}

int CC_THISCALL S4R_CAnimalManager_PlaceAnimal(game::animals::CAnimalManager *self, int x, int y, int kind)
{
    return self->PlaceAnimal(x, y, kind);
}

void CC_THISCALL S4R_CAnimalManager_PlaceInBlock(game::animals::CAnimalManager *self, int kind, int blockX, int blockY)
{
    self->PlaceInBlock(kind, blockX, blockY);
}

void CC_THISCALL S4R_CAnimalManager_PlaceRandomInBlock(game::animals::CAnimalManager *self, int kind, int blockX, int blockY)
{
    self->PlaceRandomInBlock(kind, blockX, blockY);
}

void CC_THISCALL S4R_CAnimalManager_PlaceNearObjects(game::animals::CAnimalManager *self, int kind, int x, int y)
{
    self->PlaceNearObjects(kind, x, y);
}
