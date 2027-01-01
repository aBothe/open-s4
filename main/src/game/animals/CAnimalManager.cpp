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
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "util/DwordVector.hpp"
#include "UnwindGuard.hpp"

game::animals::CAnimalManager game::animals::CAnimalManager::s_instance;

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

/* 0x417DB0 (thiscall, no arguments) for each list, from cells164 down to cells124: the buffer is deleted (also when null, as the
   original does) and first, last and end are zeroed; the allocator byte is kept */
void CAnimalManager::FreeCellLists()
{
    util::DwordVector *const lists[5] = {&cells164, &cells154, &cells144, &cells134, &cells124};
    for (util::DwordVector *list : lists) {
        game_delete(list->first);
        list->first = nullptr;
        list->last = nullptr;
        list->end = nullptr;
    }
}

/* 0x414C80 (thiscall, no arguments; ret 0; returns this): the constructor. See the header. The order of the original: the pool
   (blocks of 0xAC, 0x20 per chunk), the five lists, ClearBlocks, the 2 x 17 table entries, the quota object, the random state. */
CAnimalManager *CAnimalManager::Construct()
{
    pool.Init(0xAC, 0x20, 0);
    msvc6::UnwindGuard releasePool([this] { pool.ReleaseChunks(); });
    msvc6::UnwindGuard freeLists([this] { FreeCellLists(); });

    cells124.alloc = 0; cells124.first = nullptr; cells124.last = nullptr; cells124.end = nullptr;
    cells134.alloc = 0; cells134.first = nullptr; cells134.last = nullptr; cells134.end = nullptr;
    cells144.alloc = 0; cells144.first = nullptr; cells144.last = nullptr; cells144.end = nullptr;
    cells154.alloc = 0; cells154.first = nullptr; cells154.last = nullptr; cells154.end = nullptr;
    cells164.alloc = 0; cells164.first = nullptr; cells164.last = nullptr; cells164.end = nullptr;

    ClearBlocks();
    for (int i = 0; i < 17; ++i) {
        tableA[i] = nullptr;
        tableB[i] = nullptr;
    }
    quotas = nullptr;
    viewRandom.seed = 0x29061971u;
    viewRandom.counter = 0;

    freeLists.Dismiss();
    releasePool.Dismiss();
    return this;
}

/* 0x414DA0 (thiscall, no arguments; ret 0): the destructor body. See the header. */
void CAnimalManager::Destruct()
{
    msvc6::UnwindGuard releasePool([this] { pool.ReleaseChunks(); });
    msvc6::UnwindGuard freeLists([this] { FreeCellLists(); });
    Clear();
    freeLists.Dismiss();
    FreeCellLists();
    releasePool.Dismiss();
    pool.ReleaseChunks();
}

/* 0x415FE0 (thiscall, four arguments; ret 0x10): the quota object (+0x184) gets the four arguments in order
   (0x413FB0, ContinueAnimalMove). No null check, as the original. The callee leaves no defined value in eax and the
   only caller (the future event 0x4A53D0) does not read it, so 0 is returned. */
int CAnimalManager::CountQuota4(int effect, int unusedFirstArgument, int unusedSecondArgument, int stepAndDirection)
{
    quotas->ContinueAnimalMove(effect, unusedFirstArgument, unusedSecondArgument, static_cast<uint32_t>(stepAndDirection));
    return 0;
}

/* 0x416230 (thiscall, two arguments: x, y; ret 8): the key is (y << 16) + x, compared dword by dword with cells154
   (first at +0x158, last at +0x15C); the count is the byte span divided by four, as the original's sar 2 */
bool CAnimalManager::IsInCells154(int x, int y)
{
    uint32_t key = ((uint32_t)y << 16) + (uint32_t)x;
    if (cells154.first == 0)
        return false;
    uint32_t count = (uint32_t)(cells154.last - cells154.first);
    for (uint32_t i = 0; i < count; ++i) {
        if (cells154.first[i] == key)
            return true;
    }
    return false;
}

}
}

/* the fastcall hook entry of 0x4157E0 */
void CC_FASTCALL S4R_CAnimalManager_Clear(game::animals::CAnimalManager *self)
{
    self->Clear();
}

/* 0x414C80 (thiscall, no arguments; ret 0; returns this) */
game::animals::CAnimalManager *CC_THISCALL S4R_CAnimalManager_Construct(game::animals::CAnimalManager *self)
{
    return self->Construct();
}

/* 0x414DA0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAnimalManager_Destruct(game::animals::CAnimalManager *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

/* 0x415870 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAnimalManager_ClearBlocks(game::animals::CAnimalManager *self)
{
    self->ClearBlocks();
    S4R_NO_TAIL_JUMP();
}

/* 0x416230 (thiscall, two arguments; ret 8) */
bool CC_THISCALL S4R_CAnimalManager_IsInCells154(game::animals::CAnimalManager *self, int x, int y)
{
    return self->IsInCells154(x, y);
}

/* 0x415FE0 (thiscall, four arguments; ret 0x10) */
int CC_THISCALL S4R_CAnimalManager_CountQuota4(game::animals::CAnimalManager *self, int effect, int unusedFirstArgument, int unusedSecondArgument, int stepAndDirection)
{
    const int result = self->CountQuota4(effect, unusedFirstArgument, unusedSecondArgument, stepAndDirection);
    S4R_NO_TAIL_JUMP();
    return result;
}
