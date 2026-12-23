/**
 * @file CAnimalManager.cpp
 * @brief CAnimalManager (guess, no RTTI; the global at 0x68CDB8)
 * @details
 *   the teardown 0x4157E0 (`Clear`): frees the quota object at +0x184 and the two tables of 17 entries (+0x60, +0xA4). Called from 0x4E5331 and 0x414DC6. The init 0x415340 is still original. Checked: Romans 1 seed trace identical with and without the hooks; the teardown runs twice in that run (with and without a quota object, temporary log, removed).
 */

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

/* 0x415870 (thiscall, no arguments; ret 0): the listing clears nine dwords at +0x18 (rep stosd) and nine at +0x3C */
void CAnimalManager::ClearBlocks()
{
    for (int i = 0; i < 9; ++i)
        block18[i] = 0;
    for (int i = 0; i < 9; ++i)
        block3C[i] = 0;
}

}
}

/* the fastcall hook entry of 0x4157E0 */
void CC_FASTCALL S4R_CAnimalManager_Clear(game::animals::CAnimalManager *self)
{
    self->Clear();
}

/* 0x415870 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAnimalManager_ClearBlocks(game::animals::CAnimalManager *self)
{
    self->ClearBlocks();
    S4R_NO_TAIL_JUMP();
}
