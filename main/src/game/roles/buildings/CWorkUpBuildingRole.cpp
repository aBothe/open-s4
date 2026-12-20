/* CWorkUpBuildingRole.cpp - CWorkUpBuildingRole (CWorkUpBuildingRole.hpp): 0x425610 (TypeId), 0x425620 (ScalarDeleting), 0x41CF40
   (DestroyBody), 0x425600 (Kind), 0x444030 (SetTableEntry), 0x41CF20 and 0x4449D0 (ReturnTrue, ReturnTrue11), 0x444340 (NoOp),
   0x41CF30 (NoOp23), 0x444730 and 0x4446A0 (FindIdSlot13, FindIdSlot14), 0x444970 (SetFlag10ForAll), 0x444500 (Slot5).
   Not rebuilt (original code): the debug dump 0x443F40, slot 3 0x444350, slot 6 0x444070, slot 19 0x4441F0,
   slot 22 0x444790 (see the header). */
#include "s4.h"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"

using game::simulation::CObjectList;

/* game globals and constants */
#define WORKUP_TYPE_ID        GAME_VAR(int, 0x00629478)   /* the role's type id (slot 0) */
#define WORKUP_GFX()          static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))  /* the graphics manager */
#define WORKUP_KIND           2                            /* the constant of slot 28 (its meaning is not known) */
#define WORKUP_FLAG_10        0x10                         /* the flag bit set on the objects of the list (slot 18) */

/* the object's flags (+0x14) and the test of the value (slot 15 of the object) */
#define WORKUP_OBJECT_VSLOT_15 15

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

/* the destructor body and the scalar deleting destructor use the IBuildingRole vptr (0x5C4244) and the game's free (0x5AFEF6) */

namespace game {
namespace roles {
namespace buildings {

/* the count of the id list: (end - begin) / 2, zero for a null begin */
int CWorkUpBuildingRole::ListCount() const
{
    return idsBegin ? (int)(idsEnd - idsBegin) : 0;
}

/* 0x444650 (thiscall, one argument, unused; ret 4): see the header. The result starts true and is cleared by an object whose
   byte +0x45 is not above its byte +0x46 (unsigned); the walk does not stop there. The object is read without a null check,
   as the original does. */
bool CWorkUpBuildingRole::AllIdsAmountAboveByte46(game::simulation::ObjectBase *unused)
{
    (void)unused;
    bool result = true;
    if (idsBegin == nullptr)
        return result;
    const int count = ListCount();
    for (unsigned i = 0; i < static_cast<unsigned>(count); ++i) {
        const uint8_t *object = reinterpret_cast<const uint8_t *>(CObjectList::Instance()[idsBegin[i]]);
        if (!(object[0x45] > object[0x46]))
            result = false;
    }
    return result;
}

/* 0x425610 (thiscall, no arguments; ret 0) */
int CWorkUpBuildingRole::TypeId()
{
    return WORKUP_TYPE_ID;
}

/* 0x425620 (thiscall, one argument: the flags; ret 4) */
CWorkUpBuildingRole *CWorkUpBuildingRole::ScalarDeleting(unsigned flags)
{
    DestroyBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x41CF40 (thiscall, no arguments; ret 0) */
void CWorkUpBuildingRole::DestroyBody()
{
    game_delete(idsBegin);
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsCap = 0;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x425600 (thiscall, no arguments; ret 0) */
int CWorkUpBuildingRole::Kind()
{
    return WORKUP_KIND;
}

/* 0x444030 (thiscall, one argument: the object; ret 4) */
void CWorkUpBuildingRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(object->byte20 & 0xF);
    uint32_t index = kindPart * kBuildingTypeKindStep + object->word0C;
    tableEntry = BuildingTypeEntry(index);
}

/* 0x41CF20 (thiscall, no arguments; ret 0) */
bool CWorkUpBuildingRole::ReturnTrue()
{
    return true;
}

/* 0x4449D0 (thiscall, no arguments; ret 0) */
bool CWorkUpBuildingRole::ReturnTrue11()
{
    return true;
}

/* 0x444340 (thiscall, one argument, unused; ret 4) */
void CWorkUpBuildingRole::NoOp(int unused)
{
}

/* 0x41CF30 (thiscall, two arguments, unused; ret 8) */
/* 0x444500 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5, shared with CAnimalRanchRole. The
   base step (slot 4) on the object; the building image (0x586370, the job counters at +0x4C); the group record's byte (the table
   0x7D19C4) at out+0x2CB; the level image (StoreLevelImage, when the level is not zero); the base's 0x429930; when the target
   (targetId) has byte +0x49 equal to 1 and the role's byte +0x1D is 1, the record 0x4544B0 at out+0xC8; then the found object
   (word +0x17E): one record (0x41A2A0) at out+0x218 when its byte +0x49 is 1; then the listed ids (+0x184 to +0x188), one each. */
void CWorkUpBuildingRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    void **vt = *reinterpret_cast<void ***>(this);
    ((void (CC_THISCALL *)(void *, void *))vt[4])(this, obj);
    GetBuildingImage(WORKUP_GFX(), out, obj->byte20 & 0xF, obj->word0C, 1, &jobs[0]);
    const uint32_t group = obj->byte20 >> 4;
    reinterpret_cast<uint8_t *>(out)[0x2CB] = static_cast<uint8_t>(*reinterpret_cast<const uint32_t *>(0x007D19C4u + group * 48u));
    StoreLevelImage(WORKUP_GFX(), *this, out);
    ((void (CC_THISCALL *)(void *, void *, uint32_t))0x00429930)(this, out, group);
    if (byte1D == 1) {
        game::simulation::ObjectBase *target = reinterpret_cast<game::simulation::ObjectBase **>(0x00738A4C)[targetId];
        ((void (CC_THISCALL *)(void *, void *))0x004544B0)(target, reinterpret_cast<uint8_t *>(out) + 0xC8);
    }
    uint8_t *record = reinterpret_cast<uint8_t *>(out) + 0x218;
    game::simulation::ObjectBase *found = reinterpret_cast<game::simulation::ObjectBase **>(0x00738A4C)[word17E];
    if (reinterpret_cast<const uint8_t *>(found)[0x49] == 1) {
        ((void (CC_STDCALL *)(void *))0x0041A2A0)(record);
        record += 0x10;
    }
    AddListedRecords(idsBegin, idsEnd, record);
}

void CWorkUpBuildingRole::NoOp23(int a, int b)
{
}

/* the loop of 0x444730 and 0x4446A0: the objects of the list in order, the first one whose slot 15 answers the value gives its id */
bool CWorkUpBuildingRole::FindListedId(int value, int &id)
{
    for (int i = 0; i < ListCount(); ++i) {
        game::simulation::ObjectBase *object = CObjectList::Instance()[idsBegin[i]];
        int answer = ((int (CC_THISCALL *)(void *))VFUNC(object, WORKUP_OBJECT_VSLOT_15))(object);
        if (answer == value) {
            id = idsBegin[i];
            return true;
        }
    }
    return false;
}

/* 0x444730 (thiscall, one argument: the value; ret 4): slot 13. Without a match the answer is 0. */
int CWorkUpBuildingRole::FindIdSlot13(int value)
{
    int id;
    return FindListedId(value, id) ? id : 0;
}

/* 0x4446A0 (thiscall, one argument: the value; ret 4): slot 14. Without a match (0x4446F2) the object of the id in word17E
   is asked the same way; its id is the answer when it gives the value, else 0. No null check, as the original. */
int CWorkUpBuildingRole::FindIdSlot14(int value)
{
    int id;
    if (FindListedId(value, id))
        return id;
    game::simulation::ObjectBase *main = CObjectList::Instance()[word17E];
    int answer = ((int (CC_THISCALL *)(void *))VFUNC(main, WORKUP_OBJECT_VSLOT_15))(main);
    return answer == value ? word17E : 0;
}

/* 0x444970 (thiscall, two arguments: the flag, one unused; ret 8) */
void CWorkUpBuildingRole::SetFlag10ForAll(uint8_t set, int unused)
{
    for (int i = 0; i < ListCount(); ++i) {
        game::simulation::ObjectBase *object = CObjectList::Instance()[idsBegin[i]];
        if (set)
            object->field14 |= WORKUP_FLAG_10;
        else
            object->field14 &= ~WORKUP_FLAG_10;
    }
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL int S4R_CWorkUpBuildingRole_TypeId(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CWorkUpBuildingRole *S4R_CWorkUpBuildingRole_ScalarDeleting(game::roles::buildings::CWorkUpBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_DestroyBody(game::roles::buildings::CWorkUpBuildingRole *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkUpBuildingRole_Kind(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_SetTableEntry(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CWorkUpBuildingRole_ReturnTrue(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CWorkUpBuildingRole_ReturnTrue11(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_NoOp(game::roles::buildings::CWorkUpBuildingRole *self, int unused)
{
    self->NoOp(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkUpBuildingRole_Slot5(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkUpBuildingRole_NoOp23(game::roles::buildings::CWorkUpBuildingRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkUpBuildingRole_FindIdWithValue13(game::roles::buildings::CWorkUpBuildingRole *self, int value)
{
    auto result = self->FindIdSlot13(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CWorkUpBuildingRole_FindIdWithValue14(game::roles::buildings::CWorkUpBuildingRole *self, int value)
{
    auto result = self->FindIdSlot14(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_SetFlag10ForAll(game::roles::buildings::CWorkUpBuildingRole *self, uint8_t set, int unused)
{
    self->SetFlag10ForAll(set, unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CWorkUpBuildingRole_AllIdsAmountAboveByte46(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *unused)
{
    const bool result = self->AllIdsAmountAboveByte46(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
