/*
 * CAnimalManager_Init.cpp - the initialiser of the animals of a map: CAnimalManager::Initialise (0x415340).
 *
 * The map is square here: the initialiser takes both cell counts from the map width (0x6829A8) divided by 16.
 * The loops visit every 16x16 block (x, y): a block with test 12 is listed (packed as x | y << 16); inside it, every
 * cell (x*16 + i, y*16 + j) with an animal object whose neighbour test holds is listed in cells124 (packed the
 * same way). Tests 2, 7 and 0xD list the block in cells144 and cells154.
 * The original's SEH frame is not reproduced: nothing in the function throws.
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "game/animals/CAnimalKind.hpp"
#include "game/animals/AnimalSpots.hpp"

namespace game {
namespace animals {

#define MAP_WIDTH        (*(int *)0x006829A8)
#define MAP_OBJECT_IDS   (*(uint16_t **)0x006829A4)  /* the object id of each map cell, MAP_WIDTH cells per row */
#define OBJECT_TABLE_TAB ((uint8_t **)0x00738A4C)    /* object pointers by id */
#define OBJECT_LAST      (*(int *)0x00778A50)
#define OBJECT_LIST      ((uint8_t **)0x00738A50)    /* the objects from index 1 */
#define TILING_OBJECT_I  (*(void **)0x005F916C)
#define CONFIG_OBJECT_I  (*(void **)0x00A32A34)

static int InitConfigInt(const char *key, int def)
{
    void *cfg = CONFIG_OBJECT_I;
    return ((int (CC_THISCALL *)(void *, const char *, const char *, int))VFUNC(cfg, 13))(cfg, "ANIMAL_DATA", key, def);
}

/* a packed cell position: x in the low word, y in the high word */
static uint32_t Packed(int x, int y)
{
    return (uint32_t)(x & 0xFFFF) | ((uint32_t)(y & 0xFFFF) << 16);
}

/* 0x415340 (fastcall) */
void CAnimalManager::Initialise()
{
    int width = MAP_WIDTH;
    cellsX = width >> 4;
    cellsY = width >> 4;
    counter174 = 0;
    animalCount = 0;
    nonHuntCount = 0;
    fishMin = 2;

    LoadAnimalData();

    /* the factor: the tiling value times 100 over the square of the map width (at least 1) */
    void *tiling = TILING_OBJECT_I;
    int tilingValue = ((int (CC_THISCALL *)(void *))VFUNC(tiling, 13))(tiling);
    int factor = (tilingValue * 100) / (width * width);
    if (factor == 0)
        factor = 1;

    int blocks = cellsY * cellsX;
    int cap = (landPop * factor * blocks) / 10000;
    if (cap < maxAnimals)
        maxAnimals = cap;

    int huntPercent = InitConfigInt("HUNT_PERCENT", 50);
    huntMax = (maxAnimals * (100 - huntPercent)) / 100;

    /* the five vectors start empty (end = begin) */
    util::DwordVector *vectors[5] = { &cells124, &cells134, &cells144, &cells154, &cells164 };
    for (int v = 0; v < 5; v++)
        vectors[v]->end = vectors[v]->begin;

    for (int x = 0; x < cellsX; x++) {
        for (int y = 0; y < cellsY; y++) {
            uint32_t block = Packed(x, y);

            if (MatchesCell(12, x, y)) {
                cells134.InsertN(cells134.end, 1, &block);
                for (int i = 0; i < 0x10; i++) {
                    for (int j = 0; j < 0x10; j++) {
                        int cx = x * 0x10 + i;
                        int cy = y * 0x10 + j;
                        uint16_t id = MAP_OBJECT_IDS[cy * width + cx];
                        if (id == 0)
                            continue;
                        uint8_t *obj = OBJECT_TABLE_TAB[id];
                        if (obj == 0)
                            continue;
                        uint16_t type = *(uint16_t *)(obj + 0x0C);
                        if (!IsAnimalTypeId(type))
                            continue;
                        if (!HasNeighbourCell10(cx, cy))
                            continue;
                        uint32_t cell = Packed(cx, cy);
                        cells124.InsertN(cells124.end, 1, &cell);
                    }
                }
            }

            if (MatchesCell(2, x, y))
                cells144.InsertN(cells144.end, 1, &block);

            bool listed = (MatchesCell(7, x, y) && HasNearCell(0xD, x, y)) || MatchesCell(0xD, x, y);
            if (listed)
                cells154.InsertN(cells154.end, 1, &block);
        }
    }

    /* the quota object: a new one with its three limits from the amounts (plus one each) */
    void *mem = game_new(0x38);
    quotas = (mem != 0) ? ((CAnimalQuotas *)mem)->Construct() : 0;
    if (quotas != 0) {
        quotas->SetLimit(1, amountButterfly + 1);
        quotas->SetLimit(2, amountBirds + 1);
        quotas->SetLimit(3, amountSeagull + 1);
    }

    /* the animal objects: those of the animal flag (0x80) and not of the flag 0x4000000 */
    for (int k = 0; k < OBJECT_LAST; k++) {
        uint8_t *obj = OBJECT_LIST[k];
        if (obj == 0)
            continue;
        if (obj[0x0A] != 0x80)
            continue;
        if ((*(uint32_t *)(obj + 0x14) & 0x4000000) != 0)
            continue;
        animalCount++;
        uint16_t type = *(uint16_t *)(obj + 0x0C);
        if (!KindFlag(type))
            nonHuntCount++;
    }
}

}
}

/* the fastcall hook entry of 0x415340 */
void CC_FASTCALL S4R_CAnimalManager_Initialise(game::animals::CAnimalManager *self)
{
    self->Initialise();
}
