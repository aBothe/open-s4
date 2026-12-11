/* game/roles/buildings/BuildingConstants.hpp - the original functions that the building roles share (CBigTempleRole,
   CLookoutTowerRole, CResidenceBuildingRole). The per-role values stay in each role's .cpp. */
#ifndef S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP
#define S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP

#include "msvc6.h"

/* 0x586370 (thiscall, the graphics manager, the value, the job, the kind, a flag and the job counters; ret 0x14): the job
   counters of a building's graphics */
#define ORIG_GFX_JOBS(gfx, value, kind, word, one, jobs) \
    ((void (CC_THISCALL *)(void *, int, unsigned, unsigned, int, void *))0x00586370)(gfx, value, kind, word, one, jobs)

#endif
