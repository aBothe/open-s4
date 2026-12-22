/* game/roles/buildings/BuildingConstants.hpp - the original functions that the building roles share (CBigTempleRole,
   CLookoutTowerRole, CResidenceBuildingRole). The per-role values stay in each role's .cpp. */
#ifndef S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP
#define S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP

#include "msvc6.h"
#include "resources/CGfxManager.hpp"
#include "s4.h"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"
#include "util/SUShortVector.hpp"

/* the building image of an object (the rebuilt S4R_GfxGetBuildingImage, 0x586370): the image goes to out (flags 1 the
   building, 2 its construction), and the job counters (ten {job, frame} pairs of the .dil level) to jobs. The roles pass the
   object's tribe nibble as the kind and its word +0x0C as the job. */
inline void GetBuildingImage(resources::CGfxManager *gfx, void *out, uint32_t kind, uint32_t job, uint32_t flags, void *jobs)
{
    S4R_GfxGetBuildingImage(gfx, reinterpret_cast<uintptr_t *>(out),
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

/* the record (0x41A2A0, one stack argument: the record pointer) of one object, by its index in CObjectList: when the
   object's byte +0x49 is 1 it gets a record at the pointer, which then moves 0x10 bytes on */
inline void AddObjectRecord(uint16_t id, uint8_t *&record)
{
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (static_cast<const game::simulation::CPile *>(object)->byte49 == 1) {
        static_cast<game::simulation::CPile *>(object)->WriteImageRecord(reinterpret_cast<int32_t *>(record)); /* 0x41A2A0: the object is this */
        record += 0x10;
    }
}

/* the records of the listed objects (ids are words) */
inline void AddListedRecords(const uint16_t *begin, const uint16_t *end, uint8_t *&record)
{
    if (begin == nullptr)
        return;
    const int32_t count = static_cast<int32_t>(end - begin);
    for (int32_t i = 0; i < count; ++i)
        AddObjectRecord(begin[i], record);
}

/* the common first step of the buildings' slot 6 (0x42A160: thiscall, the role, one argument: the object; ret 4; not rebuilt) */
inline void RoleBaseInit(void *role, game::simulation::ObjectBase *object)
{
    ((void (CC_THISCALL *)(void *, void *))0x0042A160)(role, object);
}

/* 0x41A400 (thiscall, the pile, one argument: an owner's id; ret 4; not rebuilt): calls virtual slot 29 of the object of that id
   with the pile's id */
inline void GivePileToOwner(game::simulation::ObjectBase *pile, uint32_t ownerId)
{
    ((void (CC_THISCALL *)(void *, uint32_t))0x0041A400)(pile, ownerId);
}

/* one id appended at `pos` of a word vector (SUShortVector::InsertN, 0x41E3F0) */
inline void InsertOneWord(void *vec, const void *pos, int id)
{
    const uint16_t value = static_cast<uint16_t>(id);
    S4R_SUShortVector_InsertN(reinterpret_cast<util::SUShortVector *>(vec),
                              reinterpret_cast<uint16_t *>(const_cast<void *>(pos)), 1, &value);
}

#endif
