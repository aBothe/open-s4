/* game/roles/buildings/BuildingConstants.hpp - the original functions that the building roles share (CBigTempleRole,
   CLookoutTowerRole, CResidenceBuildingRole). The per-role values stay in each role's .cpp. */
#ifndef S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP
#define S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP

#include "msvc6.h"
#include "resources/CGfxManager.hpp"
#include "s4.h"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"

/* 0x586370 (thiscall, the graphics manager, the value, the job, the kind, a flag and the job counters; ret 0x14): the job
   counters of a building's graphics */
#define ORIG_GFX_JOBS(gfx, value, kind, word, one, jobs) \
    S4R_GfxGetBuildingImage(reinterpret_cast<resources::CGfxManager *>(gfx), reinterpret_cast<uintptr_t *>(value), static_cast<int>(kind), static_cast<unsigned>(word), static_cast<unsigned>(one), reinterpret_cast<unsigned *>(jobs))

/* the level image (0x586770) of a role whose level (byte +0x164) is set: the image goes to the out block at +0x68 and +0x6C,
   the words at +0x168 and +0x16A (sign-extended) to +0x70 and +0x74. The out block's layout is not named yet. */
inline void StoreLevelImage(resources::CGfxManager *gfx, const game::roles::IBuildingRole &role, uintptr_t *out)
{
    if (role.level == 0)
        return;
    uintptr_t image[2] = {0, 0};
    S4R_GfxGetResourceImage(gfx, image, role.level, 0, role.cycle);
    uint8_t *block = reinterpret_cast<uint8_t *>(out);
    *reinterpret_cast<uintptr_t *>(block + 0x68) = image[0];
    *reinterpret_cast<uintptr_t *>(block + 0x6C) = image[1];
    *reinterpret_cast<int32_t *>(block + 0x70) = static_cast<int32_t>(static_cast<int16_t>(role.word168));
    *reinterpret_cast<int32_t *>(block + 0x74) = static_cast<int32_t>(static_cast<int16_t>(role.word16A));
}

/* the records (0x41A2A0, one stack argument: the record pointer) of the listed objects: the ids are words of the object table
   (0x738A4C); each object whose byte +0x49 is 1 gets a record at the pointer, which then moves 0x10 bytes on */
inline void AddListedRecords(const uint16_t *begin, const uint16_t *end, uint8_t *&record)
{
    if (begin == nullptr)
        return;
    const int32_t count = static_cast<int32_t>(end - begin);
    for (int32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *listed = reinterpret_cast<game::simulation::ObjectBase **>(0x00738A4C)[begin[i]];
        if (reinterpret_cast<const uint8_t *>(listed)[0x49] == 1) {
            ((void (CC_STDCALL *)(void *))0x0041A2A0)(record);
            record += 0x10;
        }
    }
}

#endif
