/**
 * @file CBuilding_Release.cpp
 * @brief CBuilding (the building object, RTTI)
 * @details
 *   `src/game/objects/CBuilding_Release.cpp` (with `CBuilding.hpp`)
 *   `CBuilding::ReleaseSettler` (0x462AE0): a building gives back one settler of its table index: the settler's cell word is cleared, its flags get bit 15, the selection removal 0x4AF230 (original) runs when bit 9 is set, the task is cleared, the settler pool update (`CMapObjectMgr::ReleaseId`) runs, the building's flags lose bits 16 and 17, and its update 0x469AF0 (original) runs. Checked: checkrets 0 mismatches (2111 hooks); romans1 seed trace identical with the two hooks skipped and on (7 of 7). Not reached in game: its only caller is 0x448F20 (not run in the tests).
 */

/* game/objects/CBuilding_Release.cpp - CBuilding::ReleaseSettler (0x462AE0): a building gives one of its settlers back.
   The settler is the object of the table at the index. Its flags and task are released; the settler leaves the
   selection (0x4AF230, kept original: the selection list is outside this group) and the settler pool (0x455550, rebuilt
   as CMapObjectMgr::ReleaseId); the building's flags are cleared and its update 0x469AF0 runs (kept original: the
   building role's update, outside this group). */
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "CInputProcessor.hpp"
#include "game/movement/CWalking.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CVehicle.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

/* 0x462AE0 (thiscall, one stack argument: the table index; ret 4) */
void CBuilding::ReleaseSettler(unsigned index)
{
    ObjectBase *settler = CObjectList::Instance()[index];

    /* 0x526040 (cdecl, the settler as the argument): CWalking::UnregisterIfListed, rebuilt and hooked elsewhere */
    S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler));

    /* the settler's cell: its object word is cleared */
    unsigned cell = settler->CellIndex();
    ::game::map::Landscape::Get().CellWords()[cell] = 0;

    /* the settler is marked (bit 15 of its flags at +0x14); with bit 9 set it leaves the selection (0x4AF230, original) */
    settler->AddFlag(ObjectFlags::Held);
    if ((uint32_t)settler->HasFlag(ObjectFlags::Selected))
        game::CInputProcessor::Instance().RemoveId((int)settler->id);

    /* the call above may have changed the flags of the settler: they are read again (the original does the same) */
    settler->RemoveFlag(ObjectFlags::Visible);
    settler->UnregisterFromLogicUpdate();

    /* the settler leaves the settler pool: the object manager's update of the index with 0 */
    CMapObjectMgr::ReleaseId((int)index);

    /* this building: bits 16 and 17 of its flags are cleared, then its update runs (CVehicle::RelinkRoleAndNotify, 0x469AF0; the
       original is called on the building object as it is, through the same this) */
    this->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    reinterpret_cast<game::simulation::CVehicle *>(this)->RelinkRoleAndNotify();
}

}

void CC_THISCALL S4R_CBuilding_ReleaseSettler(game::simulation::CBuilding *self, unsigned index)
{
    self->ReleaseSettler(index);
}
