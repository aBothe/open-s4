/**
 * @file CAnimalManager_Init.cpp
 * @brief CAnimalManager::Initialise (0x415340, the initialiser of the animals of a map)
 * @details
 *   the cell sizes (the map width / 16, both: the map is square here), the loader call, the factor (tiling value x 100 / width squared) and the cap of the animals (land population x factor x blocks / 10000), the hunt cap (+0x104), the five lists cleared, the loops over the 16x16 blocks (lists 0x134, 0x144, 0x154 for the blocks; 0x124 for the animal cells), the quota object with its three limits (amount + 1), and the counts of the animal objects (+0xF8, +0xFC). The SEH frame of the original is not reproduced (nothing in it throws). Deviation: when the allocation of the quota object fails, the limits are not set (the original would write to NULL). Checked: Romans 1 seed trace identical with and without the hook; the results (cell sizes, counts, caps, the five list sizes, the three limits and a hash of the list contents) are identical with and without it. The animal counter at +0x174 differs between two runs only by the time the game was closed.
 */

/*
 * CAnimalManager_Init.cpp - the initialiser of the animals of a map: CAnimalManager::Initialise (0x415340).
 *
 * The map is square here: the initialiser takes both cell counts from the map width (0x6829A8) divided by 16.
 * The loops visit every 16x16 block (x, y): a block with test 12 is listed (packed as x | y << 16); inside it, every
 * cell (x*16 + i, y*16 + j) with an animal object whose neighbour test holds is listed in cells124 (packed the
 * same way). Tests 2, 7 and 0xD list the block in cells144 and cells154.
 * The original's SEH frame is not reproduced: nothing in the function throws.
 */
#include "game/Landscape.hpp"
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "util/DwordVector.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/CObjectList.hpp"

using game::simulation::CObjectList;

namespace game {
namespace animals {


#define OBJECT_LAST      (*(int *)0x00778A50)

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
    int width = game::Landscape::Get().Size();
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
        vectors[v]->last = vectors[v]->first;

    for (int x = 0; x < cellsX; x++) {
        for (int y = 0; y < cellsY; y++) {
            uint32_t block = Packed(x, y);

            if (MatchesCell(12, x, y)) {
                cells134.InsertN(cells134.last, 1, &block);
                for (int i = 0; i < 0x10; i++) {
                    for (int j = 0; j < 0x10; j++) {
                        int cx = x * 0x10 + i;
                        int cy = y * 0x10 + j;
                        uint16_t id = ::game::Landscape::Get().ObjectStore()[cy * width + cx];
                        if (id == 0)
                            continue;
                        game::simulation::ObjectBase *obj = CObjectList::Instance()[id];
                        if (obj == 0)
                            continue;
                        uint16_t type = obj->word0C;
                        if (!IsAnimalTypeId(type))
                            continue;
                        if (!HasNeighbourCell10(cx, cy))
                            continue;
                        uint32_t cell = Packed(cx, cy);
                        cells124.InsertN(cells124.last, 1, &cell);
                    }
                }
            }

            if (MatchesCell(2, x, y))
                cells144.InsertN(cells144.last, 1, &block);

            bool listed = (MatchesCell(7, x, y) && HasNearCell(0xD, x, y)) || MatchesCell(0xD, x, y);
            if (listed)
                cells154.InsertN(cells154.last, 1, &block);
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
        game::simulation::ObjectBase *obj = CObjectList::Instance()[k + 1];   /* the table from index 1 */
        if (obj == 0)
            continue;
        if (obj->kind != game::simulation::ObjectKind::Animal)
            continue;
        if (((uint32_t)obj->field14 & 0x4000000u) != 0)
            continue;
        animalCount++;
        uint16_t type = obj->word0C;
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
