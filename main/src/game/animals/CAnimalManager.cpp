/*
 * CAnimalManager.cpp - CAnimalManager (CAnimalManager.hpp): the teardown 0x4157E0. The manager is the global at
 * 0x68CDB8; the init 0x415340 is still original. The loader 0x416390 is in CAnimalManager_Load.cpp.
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "util/DwordVector.hpp"

namespace game {
namespace animals {

/* frees one list (its buffer, then the object); the pointer is cleared by the caller */
static void FreeList(util::DwordVector *list)
{
    game_delete(list->first);
    list->first = 0;
    list->last = 0;
    list->end = 0;
    game_delete(list);
}

/* 0x4157E0 (fastcall): the quota object first (its random block, then the object), then the 17 lists of each of
   the two tables, interleaved as the original runs them: table A entry i, then table B entry i */
void CAnimalManager::Clear()
{
    if (quotas != 0) {
        quotas->ReleaseRandom();
        game_delete(quotas);
        quotas = 0;
    }
    for (int i = 0; i < 17; i++) {
        if (tableA[i] != 0) {
            FreeList(tableA[i]);
            tableA[i] = 0;
        }
        if (tableB[i] != 0) {
            FreeList(tableB[i]);
            tableB[i] = 0;
        }
    }
}

}
}

/* the fastcall hook entry of 0x4157E0 */
void CC_FASTCALL S4R_CAnimalManager_Clear(game::animals::CAnimalManager *self)
{
    self->Clear();
}
