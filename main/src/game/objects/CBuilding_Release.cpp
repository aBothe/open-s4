/**
 * @file CBuilding_Release.cpp
 * @brief CBuilding (the building object, RTTI)
 * @details
 *   `src/game/objects/CBuilding_Release.cpp` (with `CBuilding.hpp`)
 *   `CBuilding::ReleaseSettler` (0x462AE0): a building gives back one settler of its table index: the settler's cell word is cleared, its flags get bit 15, the selection removal 0x4AF230 (original) runs when bit 9 is set, the task is cleared, the settler pool update (`CObjectManager::ReleaseId`) runs, the building's flags lose bits 16 and 17, and its update 0x469AF0 (original) runs. Checked: checkrets 0 mismatches (2111 hooks); romans1 seed trace identical with the two hooks skipped and on (7 of 7). Not reached in game: its only caller is 0x448F20 (not run in the tests).
 */

/* game/objects/CBuilding_Release.cpp - CBuilding::ReleaseSettler (0x462AE0): a building gives one of its settlers back.
   The settler is the object of the table at the index. Its flags and task are released; the settler leaves the
   selection (0x4AF230, kept original: the selection list is outside this group) and the settler pool (0x455550, rebuilt
   as CObjectManager::ReleaseId); the building's flags are cleared and its update 0x469AF0 runs (kept original: the
   building role's update, outside this group). */
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/CObjectManager.hpp"
#include "game/CSelection.hpp"
#include "game/movement/CWalking.hpp"

namespace game::simulation {

#define RELEASE_OBJECT_TABLE   ((ObjectBase **)0x00738A4C)
#define RELEASE_CELL_WORDS     (*(uint16_t **)0x00681E08)     /* one word per cell: the object id of the cell */
#define RELEASE_SELECTION      ((void *)0x00794B98)           /* the selection object (CLogic.cpp g_selection) */

/* 0x462AE0 (thiscall, one stack argument: the table index; ret 4) */
void CBuilding::ReleaseSettler(unsigned index)
{
    ObjectBase *settler = RELEASE_OBJECT_TABLE[index];

    /* 0x526040 (cdecl, the settler as the argument): CWalking::UnregisterIfListed, rebuilt and hooked elsewhere */
    S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler));

    /* the settler's cell: its object word is cleared */
    unsigned cell = settler->CellIndex();
    RELEASE_CELL_WORDS[cell] = 0;

    /* the settler is marked (bit 15 of its flags at +0x14); with bit 9 set it leaves the selection (0x4AF230, original) */
    settler->field14 = (int)((uint32_t)settler->field14 | 0x8000u);
    if (((uint32_t)settler->field14 & 0x200u) != 0)
        S4R_CSelection_RemoveId(reinterpret_cast<game::CSelection *>(RELEASE_SELECTION), (int)settler->id);

    /* the call above may have changed the flags of the settler: they are read again (the original does the same) */
    settler->field14 = (int)((uint32_t)settler->field14 & 0xFFFFFEFFu);
    settler->ClearTaskByManager();

    /* the settler leaves the settler pool: the object manager's update of the index with 0 */
    CObjectManager::ReleaseId((int)index);

    /* this building: bits 16 and 17 of its flags are cleared, then its update runs (0x469AF0, fastcall, original) */
    field14 = (int)((uint32_t)field14 & 0xFFFCFFFFu);
    ((void (CC_FASTCALL *)(void *))0x00469AF0)(this);
}

}

void CC_THISCALL S4R_CBuilding_ReleaseSettler(game::simulation::CBuilding *self, unsigned index)
{
    self->ReleaseSettler(index);
}
