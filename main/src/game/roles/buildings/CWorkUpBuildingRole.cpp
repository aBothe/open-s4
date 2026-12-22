/* CWorkUpBuildingRole.cpp - CWorkUpBuildingRole (CWorkUpBuildingRole.hpp): 0x425610 (TypeId), 0x425620 (ScalarDeleting), 0x41CF40
   (DestroyBody), 0x425600 (Kind), 0x444030 (SetTableEntry), 0x41CF20 and 0x4449D0 (ReturnTrue, ReturnTrue11), 0x444340 (NoOp),
   0x41CF30 (NoOp23), 0x444730 and 0x4446A0 (FindIdSlot13, FindIdSlot14), 0x444970 (SetFlag10ForAll), 0x444500 (StepAndDraw).
   The debug dump 0x443F40 (Dump) is rebuilt too. Not rebuilt (original code): slot 3 0x444350, slot 6 0x444070, slot 19 0x4441F0,
   slot 22 0x444790 (see the header). */
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and constants */
#define WORKUP_TYPE_ID        GAME_VAR(int, 0x00629478)   /* the role's type id (slot 0) */
#define WORKUP_KIND           2                            /* the constant of slot 28 (its meaning is not known) */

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
        const game::simulation::CPile *pile = static_cast<const game::simulation::CPile *>(CObjectList::Instance()[idsBegin[i]]);
        if (!(pile->amountByte > pile->byte46))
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
    uint32_t kindPart = (uint32_t)(static_cast<unsigned>(object->Race()));
    uint32_t index = kindPart * kBuildingTypeKindStep + object->type;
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
void game::roles::buildings::CWorkUpBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    const uint32_t player = building.Player();
    StorePlayerColour(record, player);
    StoreLevelImage(record);
    StoreBaseImages(record, player);
    StoreTargetImage(record.targets[0]);
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddObjectRecord(word17E, next);
    AddListedRecords(idsBegin, idsEnd, next);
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
            object->AddFlag(ObjectFlags::Marked);
        else
            object->RemoveFlag(ObjectFlags::Marked);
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

/* 0x444070 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the work-up building. The base init (0x42A160),
   the flag byte and the word at +0x17C and +0x17E are cleared, and the id list is emptied (the original's copy 0x434940 of the empty
   range gives the list's begin as its end). Then, for each item of the type entry (the count at +0x39, items of 16 bytes from +0x3C),
   a pile is created at the object's cell plus the item's offsets (CPileManager::Create), the pile gets the object's id (0x41A400),
   it is hidden when the item's byte +0x41 is 1, and by the item's kind: kind 0 stores the id in the word +0x17E, kind 1 adds it to the
   id list. Then the role is active, slot 22 runs when the object is selected, and the object is registered for the logic update with 2. */
void game::roles::buildings::CWorkUpBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);
    byte17C = 0;
    word17E = 0;
    idsEnd = idsBegin;

    const uint8_t *tbl = reinterpret_cast<const uint8_t *>(tableEntry);
    int32_t count = static_cast<int8_t>(tbl[0x39]);
    int32_t width = GAME_VAR(int32_t, 0x006829A8);
    for (int32_t i = 0; i < count; ++i) {
        const uint8_t *item = tbl + 16 * i;
        int32_t cell = static_cast<int32_t>(obj->CellIndex());
        int32_t x = cell % width;
        int32_t y = cell / width;
        int id = game::simulation::CPileManager::Instance()->Create(
            x + static_cast<int8_t>(item[0x3C]),
            y + static_cast<int8_t>(item[0x3D]),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x3E])),
            0,
            static_cast<unsigned>(static_cast<int8_t>(item[0x3F])),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x40])),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x41])),
            static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(item + 0x44)),
            static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(item + 0x48)));
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[id];
        GivePileToOwner(pile, obj->id);
        if (item[0x41] == 1)
            pile->RemoveFlag(game::simulation::ObjectFlags::Visible);

        int8_t kind = static_cast<int8_t>(item[0x3F]);
        if (kind == 0)
            word17E = static_cast<uint16_t>(id);
        else if (kind == 1)
            InsertOneWord(&listWord180, idsEnd, id);
    }
    active = 1;

    if (obj->HasFlag(game::simulation::ObjectFlags::Selected))
        reinterpret_cast<void (CC_THISCALL *)(void *, void *, int)>(VFUNC(this, 22))(this, obj, 0);
    obj->RegisterForLogicUpdate(2);
}

CC_THISCALL void S4R_CWorkUpBuildingRole_Slot6(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkUpBuildingRole_StepAndDraw(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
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

/* the count of a uint16 list as the original computes it: 0 for a null begin, else (end - begin) shifted right by one (signed) */
static uint32_t WorkUpListCount(const uint16_t *begin, const uint16_t *end)
{
    if (begin == nullptr)
        return 0;
    const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin));
    return static_cast<uint32_t>(bytes >> 1);
}

/* 0x443F40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump (see the header) */
void game::roles::buildings::CWorkUpBuildingRole::Dump(msvc6::OStream &os)
{
    game::roles::IBuildingRole::Dump(os);
    os << ' '; os << 2u; os << ' ';
    os << ' '; os << static_cast<int>(byte17C); os << ' ';
    os << ' '; os << word17E; os << ' ';
    const uint32_t count = WorkUpListCount(idsBegin, idsEnd);
    os << ' '; os << static_cast<unsigned>(count); os << ' ';
    for (uint32_t i = 0; i < count; ++i) {
        os << ' '; os << idsBegin[i]; os << ' ';
    }
}

void CC_THISCALL S4R_CWorkUpBuildingRole_Dump(game::roles::buildings::CWorkUpBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
