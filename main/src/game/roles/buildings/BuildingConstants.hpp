/* game/roles/buildings/BuildingConstants.hpp - the original functions that the building roles share (CBigTempleRole,
   CLookoutTowerRole, CResidenceBuildingRole). The per-role values stay in each role's .cpp. */
#ifndef S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP
#define S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP

#include "msvc6.h"
#include "resources/CGfxManager.hpp"
#include "s4.h"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"
#include "game/objects/CPile.hpp"

/* the building image of an object (the rebuilt S4R_GfxGetBuildingImage, 0x586370): the image goes to out (flags 1 the
   building, 2 its construction), and the job counters (ten {job, frame} pairs of the .dil level) to jobs. The roles pass the
   object's tribe nibble as the kind and its word +0x0C as the job. */
inline void GetBuildingImage(void *gfx, void *out, uint32_t kind, uint32_t job, uint32_t flags, void *jobs)
{
    S4R_GfxGetBuildingImage(reinterpret_cast<resources::CGfxManager *>(gfx), reinterpret_cast<uintptr_t *>(out),
                            static_cast<int>(kind), job, flags, reinterpret_cast<unsigned *>(jobs));
}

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

/* the records (0x41A2A0, one stack argument: the record pointer) of the listed objects: the ids are words indexing
   CObjectList; each object whose byte +0x49 is 1 gets a record at the pointer, which then moves 0x10 bytes on */
inline void AddListedRecords(const uint16_t *begin, const uint16_t *end, uint8_t *&record)
{
    if (begin == nullptr)
        return;
    const int32_t count = static_cast<int32_t>(end - begin);
    for (int32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *listed = game::simulation::CObjectList::Instance()[begin[i]];
        if (static_cast<const game::simulation::CPile *>(listed)->byte49 == 1) {
            ((void (CC_STDCALL *)(void *))0x0041A2A0)(record);
            record += 0x10;
        }
    }
}

#endif
