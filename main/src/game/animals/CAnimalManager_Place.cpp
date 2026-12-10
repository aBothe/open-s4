/*
 * CAnimalManager_Place.cpp - the placement of the animals (CAnimalManager.hpp): the neighbour test 0x4177F0.
 * The initialiser 0x415340 is still original.
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/AnimalCreate.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "game/animals/CAnimalKind.hpp"
#include "game/ObjectBase.hpp"
#include "game/ObjectIds.hpp"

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
    int W = *(int *)0x006829A8;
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
    int W = *(int *)0x006829A8;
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
    int W = *(int *)0x006829A8;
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
    int W = *(int *)0x006829A8;
    if (CountCellGroups(x, y) <= 2)
        return;
    uint16_t *records = (uint16_t *)0x009A4698; /* 0x14 bytes per cell; the id is the first short */
    int recIdx = y * 0x40 + x;
    uint16_t id = records[recIdx * 0x14 / 2];
    game::simulation::ObjectBase *first = g_objects[id];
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
    game::simulation::ObjectBase *second = g_objects[nextId];
    if (second == 0 || second->kind != game::simulation::ObjectKind::Building)
        second = 0;
    int x1 = (uint32_t)first->pos & 0xFFFF;
    int y1 = first->pos >> 16;
    int x2 = (uint32_t)second->pos & 0xFFFF;
    int y2 = second->pos >> 16;
    int mx = x1 + (x2 - x1) / 2;
    int my = y1 + (y2 - y1) / 2;
    int cell = W * my + mx;
    uint8_t *terrain = *(uint8_t **)0x006829A0; /* the map's cells (a pointer variable) */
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
