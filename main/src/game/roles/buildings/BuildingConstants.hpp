/* game/roles/buildings/BuildingConstants.hpp - the original functions that the building roles share (CBigTempleRole,
   CLookoutTowerRole, CResidenceBuildingRole). The per-role values stay in each role's .cpp. */
#ifndef S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP
#define S4R_ROLES_BUILDINGS_BUILDINGCONSTANTS_HPP

#include "msvc6.h"
#include "game/RaceKind.hpp"
#include "resources/CGfxManager.hpp"
#include "s4.h"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"
#include "util/SUShortVector.hpp"
#include "game/EntityConstants.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CSettler.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/ai/CAIMain.hpp"

/* the building image of an object (the rebuilt S4R_GfxGetBuildingImage, 0x586370): the image goes to out (flags 1 the
   building, 2 its construction), and the job counters (ten {job, frame} pairs of the .dil level) to jobs. The roles pass the
   object's race and its word +0x0C as the job. */
inline void GetBuildingImage(resources::CGfxManager *gfx, void *out, game::RaceKind race, uint32_t job, uint32_t flags, void *jobs)
{
    S4R_GfxGetBuildingImage(gfx, reinterpret_cast<uintptr_t *>(out),
                            static_cast<int>(race), job, flags, reinterpret_cast<unsigned *>(jobs));
}

/* the record (0x41A2A0, one stack argument: the record pointer) of one object, by its index in CObjectList: when the
   object's byte +0x49 is 1 it gets the next pile image of the draw record */
inline void AddObjectRecord(uint16_t id, game::simulation::DrawRecord::PileImage *&next)
{
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (static_cast<const game::simulation::CPile *>(object)->byte49 == 1) {
        static_cast<game::simulation::CPile *>(object)->WriteImageRecord(next->words); /* 0x41A2A0: the object is this */
        ++next;
    }
}

/* the records of the listed objects (ids are words) */
inline void AddListedRecords(const uint16_t *begin, const uint16_t *end, game::simulation::DrawRecord::PileImage *&next)
{
    if (begin == nullptr)
        return;
    const int32_t count = static_cast<int32_t>(end - begin);
    for (int32_t i = 0; i < count; ++i)
        AddObjectRecord(begin[i], next);
}

/* the common first step of the buildings' slot 6 (0x42A160, IBuildingRole::BaseInit: the role, one argument: the object) */
inline void RoleBaseInit(void *role, game::simulation::ObjectBase *object)
{
    static_cast<game::roles::IBuildingRole *>(role)->BaseInit(object);
}

/* 0x41A400 (thiscall, the pile, one argument: an owner's id; ret 4; CPile::GivePileToOwner): calls virtual slot 29 of the object of that id
   with the pile's id */
inline void GivePileToOwner(game::simulation::ObjectBase *pile, uint32_t ownerId)
{
    static_cast<game::simulation::CPile *>(pile)->GivePileToOwner(ownerId);
}

/* one id appended at `pos` of a word vector (SUShortVector::InsertN, 0x41E3F0) */
inline void InsertOneWord(void *vec, const void *pos, int id)
{
    const uint16_t value = static_cast<uint16_t>(id);
    S4R_SUShortVector_InsertN(reinterpret_cast<util::SUShortVector *>(vec),
                              reinterpret_cast<uint16_t *>(const_cast<void *>(pos)), 1, &value);
}

/* ---- virtual slot 19 of the building roles (a settler enters the building) ---- */

/* the event 8 with the owner id as data0, posted to the building through its virtual slot 31 */
inline void PostSettlerEnteredEvent(game::simulation::ObjectBase &building, int ownerId)
{
    game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 8, 0, ownerId, 0, 0};
    ((void (CC_THISCALL *)(void *, game::tasks::CEntityEvent *))VFUNC(&building, 31))(&building, &event);
}

// Origin (inferred): compiler-generated from ordinary C++: the float chain of the Slot19 functions (0x4351A0, same in 0x4441F0)
// Float to int: none
/* the walk target of the settler's role from the owner's footprint point (+0x48) relative to its position:
   walkX = (dx - dy * 0.5f) * 24.0f and walkY = dy * 24.0f * 0.5. The x87 chain of the listing, one instruction for one (the
   constants are the exe's: 0x5C5D24 float 0.5, 0x5C5D20 float 24.0, 0x5C5D18 double 0.5); fsubp is written as its bytes
   DE E9 (st1 = st1 - st0, pop), so that the assembler's operand order cannot reverse it. */
inline void SetWalkTargetFromFootprint(game::simulation::CSettler &settler, const game::simulation::CBuilding &owner)
{
    const int32_t dy = (owner.point48 >> 16) - owner.pos.Y();
    const int32_t dx = static_cast<int32_t>(owner.point48 & 0xFFFF) - static_cast<uint16_t>(owner.pos.X());
    __asm__ __volatile__(
        "fildl (%[dy])\n\t"
        "fildl (%[dx])\n\t"
        "fld %%st(1)\n\t"
        "fmuls _S4R_ExeImage+0x1C5D24\n\t"
        ".byte 0xDE, 0xE9\n\t"
        "fmuls _S4R_ExeImage+0x1C5D20\n\t"
        "fstps (%[x])\n\t"
        "fmuls _S4R_ExeImage+0x1C5D20\n\t"
        "fmull _S4R_ExeImage+0x1C5D18\n\t"
        "fstps (%[y])\n\t"
        :
        : [dy] "r"(&dy), [dx] "r"(&dx), [x] "r"(&settler.role->walkX), [y] "r"(&settler.role->walkY)
        : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

/* a settler not yet noted by the role (hasTarget) is noted as the role's target; a building with the flag 0x1000 then gets the
   event. Returns false when the role already had one. */
inline bool NoteEnteredSettler(game::roles::IBuildingRole &role, game::simulation::ObjectBase &building, uint32_t id)
{
    if (role.hasTarget != 0)
        return false;
    role.hasTarget = 1;
    role.targetId = static_cast<uint16_t>(id);
    if (building.HasFlag(game::simulation::ObjectFlags::Working))
        PostSettlerEnteredEvent(building, role.ownerId);
    return true;
}

/* the settler inside: not drawn, doing something on the spot */
inline void HideEnteredSettler(game::simulation::CSettler &settler)
{
    settler.RemoveFlag(game::simulation::ObjectFlags::Visible);
    settler.AddFlag(game::simulation::ObjectFlags::Hidden);
    settler.action = game::EntityAction::InPlace;
}

/* the next step of the role: the task 0x0E and the role running when the type entry's byte +0x1E0 is set, else the task 0x1F */
inline void StartEnteredWork(game::roles::IBuildingRole &role, game::simulation::ObjectBase &building, const void *typeEntry)
{
    if (static_cast<const uint8_t *>(typeEntry)[0x1E0] != 0) {
        role.flag05 = 0;
        building.RegisterForLogicUpdate(0x0E);
        role.active = 2;
    } else {
        building.RegisterForLogicUpdate(0x1F);
    }
}

#endif
