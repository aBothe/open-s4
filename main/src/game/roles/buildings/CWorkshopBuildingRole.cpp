/* CWorkshopBuildingRole.cpp - CWorkshopBuildingRole (CWorkshopBuildingRole.hpp): 0x442980 (slot 2, the scalar deleting
   destructor), 0x4429A0 (its body), 0x442950 (slot 0), 0x442960 (slot 10), 0x443100 (slot 17), 0x442970 (slot 23),
   0x442940 (slot 28), 0x442B40 (slot 1, the dump), 0x443630 (slot 5). Not rebuilt: see the header. */
#include "game/objects/CBuilding.hpp"
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/CObjectList.hpp"
#include "game/objects/CPile.hpp"

/* game globals and original functions */
#define WORKSHOP_TYPE_ID       GAME_VAR(int, 0x00629474)                /* the role's type id (slot 0) */
#define WORKSHOP_GFX()         static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))  /* the graphics manager */
#define WORKSHOP_KIND          5                                        /* the kind number of the workshop (slot 28) */
#define WORKSHOP_OBJECT_FLAG_10 0x10                                    /* bit 0x10 of the object's field14 (slot 18) */

namespace game {
namespace roles {
namespace buildings {

/* 0x443630 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object; the building image (0x586370, the job counters at +0x4C; the job is the object's byte +0x44, whose meaning is not
   known); the group record's byte (the table 0x7D19C4) at out+0x2CB; the level image (StoreLevelImage, when the level is not
   zero); the base's 0x429930; when the role's byte +0x1D is 1, the record 0x4544B0 for the target (targetId) at
   out+0xC8 + 16 * (the signed byte +0x1DC of the table entry); then the listed ids (the vector begin and end), one record each
   at out+0x218. */
void CWorkshopBuildingRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    void **vt = *reinterpret_cast<void ***>(this);
    ((void (CC_THISCALL *)(void *, void *))vt[4])(this, obj);
    GetBuildingImage(WORKSHOP_GFX(), out, obj->byte20 & 0xF, static_cast<game::simulation::CBuilding *>(obj)->buildingType, 1, &jobs[0]);
    const uint32_t group = obj->byte20 >> 4;
    reinterpret_cast<uint8_t *>(out)[0x2CB] = static_cast<uint8_t>(*reinterpret_cast<const uint32_t *>(0x007D19C4u + group * 48u));
    StoreLevelImage(WORKSHOP_GFX(), *this, out);
    ((void (CC_THISCALL *)(void *, void *, uint32_t))0x00429930)(this, out, group);
    if (byte1D == 1) {
        const int offset = static_cast<int8_t>(reinterpret_cast<const uint8_t *>(tableEntry)[0x1DC]) * 16;
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
        ((void (CC_THISCALL *)(void *, void *))0x004544B0)(target, reinterpret_cast<uint8_t *>(out) + 0xC8 + offset);
    }
    uint8_t *record = reinterpret_cast<uint8_t *>(out) + 0x218;
    AddListedRecords(ids, idsEnd, record);
}

/* 0x4429A0 (thiscall, no arguments; ret 0): the destructor body */
void CWorkshopBuildingRole::DestructorBody()
{
    CALL_OPERATOR_DELETE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x442980 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CWorkshopBuildingRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x442950 (thiscall, no arguments; ret 0): virtual slot 0 */
int CWorkshopBuildingRole::TypeId()
{
    return WORKSHOP_TYPE_ID;
}

/* 0x442960 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CWorkshopBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x443100 (thiscall, one argument; ret 4): virtual slot 17 */
void CWorkshopBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x442970 (thiscall, two arguments; ret 8): virtual slot 23 */
void CWorkshopBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x442B40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 1 ", the byte +0x17D, the byte +0x17C, the word +0x17E, the dword +0x180 (unsigned), the id vector (begin +0x188, end +0x18C:
   its count, unsigned, (end - begin) / 2, 0 for a null begin, and its values), " 5 " and the five bytes at +0x194. */
void CWorkshopBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)field17D << (char)(' ');
    s << (char)(' ') << (int)field17C << (char)(' ');
    s << (char)(' ') << (unsigned short)field17E << (char)(' ');
    s << (char)(' ') << (unsigned)field180 << (char)(' ');
    int32_t n = ids ? (int32_t)(idsEnd - ids) : 0;
    s << (char)(' ') << (unsigned)n << (char)(' ');
    for (int32_t i = 0; i < n; i++)
        s << (char)(' ') << (unsigned short)ids[i] << (char)(' ');
    s << (char)(' ') << (unsigned)(5) << (char)(' ');
    for (int i = 0; i < 5; i++)
        s << (char)(' ') << (int)field194[i] << (char)(' ');
}

/* 0x442940 (thiscall, no arguments; ret 0): virtual slot 28 */
int CWorkshopBuildingRole::KindSlot28()
{
    return WORKSHOP_KIND;
}

/* 0x442CB0 (thiscall, one argument: the object; ret 4): virtual slot 7, the table entry setter. */
void CWorkshopBuildingRole::SetTableEntry(game::simulation::ObjectBase *obj)
{
    const uint32_t kind = obj->byte20 & 0xFu;
    const uint32_t job = static_cast<game::simulation::CBuilding *>(obj)->buildingType;
    const uint32_t index = 83u * kind + job;
    const uint8_t *entry = reinterpret_cast<const uint8_t *>(0x0068CFB0u + 848u * index);
    tableEntry = const_cast<uint8_t *>(entry);
    if (entry[6] == 0)
        return;
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&obj->pos);
    const int32_t x = (int32_t)(pos & 0xFFFFu);
    const int32_t y = (int32_t)pos >> 16;
    const int32_t cell = (y + (int8_t)entry[0x2B]) * GAME_VAR(int32_t, 0x006829A8) + (int8_t)entry[0x2A] + x;
    uint16_t *cells = GAME_VAR(uint16_t *, 0x00A094C8);
    if (cells[cell] < 0xC000)
        return;
    if (((uint8_t (CC_CDECL *)(uint32_t))0x00426340)(job) == 0)
        return;
    reinterpret_cast<uint8_t *>(GAME_VAR(uint16_t *, 0x00A094C8))[cell * 2 + 1] |= 0x10;
}

/* 0x443950 (thiscall, no arguments; ret 0): virtual slot 11. A set id (+0x17E) is released: the object of that id gets the
   message (type 0x3E, subtype 3, its position, three zeros) on the logic object's sub-object (virtual slot 4), 0x46C350 releases
   the id from the table at 0x731EF8, and +0x17E is cleared. Returns true. */
bool CWorkshopBuildingRole::Slot11()
{
    const uint16_t id = field17E;
    if (id != 0) {
        void *logic = GAME_VAR(void *, 0x00A32A28);
        void *sub = *(void **)((uint8_t *)logic + 0x24);
        const game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[id];
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(target->pos));
        const int x = (int)(pos & 0xFFFFu);
        const int y = (int)pos >> 16;
        ((void (CC_THISCALL *)(void *, int, int, int, int, int, int, int))VFUNC(sub, 4))(sub, 0x3E, 3, x, y, 0, 0, 0);
        ((void (CC_THISCALL *)(void *, unsigned))0x0046C350)(reinterpret_cast<void *>(0x00731EF8), static_cast<unsigned>(id));
        field17E = 0;
    }
    return true;
}

/* the id walk of slots 14, 15 and 16: the vector entries, in order; the object of each id is in the table, and its slot 15
   (no arguments) gives the value that the key is compared with */
static inline int32_t WorkshopSlot15Of(game::simulation::ObjectBase *obj)
{
    void **vt = *reinterpret_cast<void ***>(obj);
    return ((int32_t (CC_THISCALL *)(void *))vt[15])(obj);
}

/* 0x443770 (thiscall, one argument: the key; ret 4): virtual slot 14. */
uint32_t CWorkshopBuildingRole::FindIdWhereValue(int key)
{
    if (ids == nullptr)
        return 0;
    const uint32_t count = (uint32_t)(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (WorkshopSlot15Of(object) == key)
            return ids[i];
    }
    return 0;
}

/* 0x4437D0 (thiscall, one argument: the key; ret 4): virtual slot 15. */
bool CWorkshopBuildingRole::HasIdWhereValue(int key)
{
    if (ids == nullptr)
        return false;
    const uint32_t count = (uint32_t)(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (WorkshopSlot15Of(object) == key)
            return true;
    }
    return false;
}

/* 0x443820 (thiscall, one argument: the key; ret 4): virtual slot 16. The byte +0x45 and the byte +0x47 of the object (both
   unsigned, their sum is compared with 8; the names of the two bytes are not known yet). */
uint32_t CWorkshopBuildingRole::FindIdWhereValueAndByteSum(int key)
{
    if (ids == nullptr)
        return 0;
    const uint32_t count = (uint32_t)(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (WorkshopSlot15Of(object) != key)
            continue;
        const game::simulation::CPile *pile = static_cast<const game::simulation::CPile *>(object);
        const uint32_t sum = (uint32_t)pile->byte47 + (uint32_t)pile->amountByte;
        if (sum < 8)
            return ids[i];
    }
    return 0;
}

/* 0x4438F0 (thiscall, two arguments: an unused int, the flag; ret 8; void): virtual slot 18. The loop reads the vector's
   count and begin again on every pass; the same values, so it is read once here. */
void CWorkshopBuildingRole::SetIdsFlag10(int unused, uint8_t set)
{
    (void)unused;
    if (ids == nullptr)
        return;
    /* the original compares the index unsigned (cmp edx, ebp; jae): an end before the begin gives a huge count */
    const uint32_t count = (uint32_t)(idsEnd - ids);
    for (uint32_t i = 0; i < count; i++) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (set != 0)
            object->field14 |= WORKSHOP_OBJECT_FLAG_10;
        else
            object->field14 &= ~WORKSHOP_OBJECT_FLAG_10;
    }
}

}
}
}

/* the hook thunks end in their own ret N (a forwarding call is followed by the barrier, so no tail jump is made) */
CC_THISCALL game::roles::IBuildingRole *S4R_CWorkshopBuildingRole_ScalarDeleting(game::roles::buildings::CWorkshopBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_DestructorBody(game::roles::buildings::CWorkshopBuildingRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkshopBuildingRole_TypeId(game::roles::buildings::CWorkshopBuildingRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CWorkshopBuildingRole_ReturnTrueSlot10(game::roles::buildings::CWorkshopBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_Slot5(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_NoOpSlot17(game::roles::buildings::CWorkshopBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_NoOpSlot23(game::roles::buildings::CWorkshopBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_Dump(game::roles::buildings::CWorkshopBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkshopBuildingRole_KindSlot28(game::roles::buildings::CWorkshopBuildingRole *self)
{
    int r = self->KindSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_SetTableEntry(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SetTableEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CWorkshopBuildingRole_Slot11(game::roles::buildings::CWorkshopBuildingRole *self)
{
    auto result = self->Slot11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CWorkshopBuildingRole_FindIdWhereValue(game::roles::buildings::CWorkshopBuildingRole *self, int key)
{
    auto result = self->FindIdWhereValue(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CWorkshopBuildingRole_HasIdWhereValue(game::roles::buildings::CWorkshopBuildingRole *self, int key)
{
    auto result = self->HasIdWhereValue(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CWorkshopBuildingRole_FindIdWhereValueAndByteSum(game::roles::buildings::CWorkshopBuildingRole *self, int key)
{
    auto result = self->FindIdWhereValueAndByteSum(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_SetIdsFlag10(game::roles::buildings::CWorkshopBuildingRole *self, int unused, uint8_t set)
{
    self->SetIdsFlag10(unused, set);
    S4R_NO_TAIL_JUMP();
}
