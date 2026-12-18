/* CDarkTempleRole.cpp - CDarkTempleRole (CDarkTempleRole.hpp): 0x42E900 (TypeId), 0x42E8F0 (Kind), 0x42E940 (ScalarDeleting),
   0x42E960 (Destruct, the body of the scalar deleting destructor), 0x42EC30 (SetTypeEntry, slot 7), 0x42E910 and 0x42E920
   (slots 10 and 11), 0x42E8B0 and 0x42E8C0 (slots 13 and 14), 0x42E8D0 (slot 17), 0x42E8E0 and 0x42E930 (slots 22 and 23).
   0x42EAF0 (Dump, slot 1).
   Also rebuilt: slot 5 (0x42F540, the base step and the building image; see Slot5) and slot 6 (0x42EC90; see Slot6).
   Not rebuilt (original code): 0x42ED30 (slot 3), 0x42F440
   (slot 19), the constructor 0x42E7F0 and the stream constructor 0x42E9A0 (the istream reads). */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"

/* game globals and original functions */
#define DARK_TYPE_ID        GAME_VAR(int, 0x00628AA4)   /* the role's type id (slot 0) */
#define DARK_KIND           0x12                        /* the kind number (slot 28), a guess */
#define DARK_GFX()          static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))  /* the graphics manager */

namespace game {
namespace roles {
namespace buildings {

/* 0x42E900 (thiscall, no arguments; ret 0) */
int CDarkTempleRole::TypeId()
{
    return DARK_TYPE_ID;
}

/* 0x42E8F0 (thiscall, no arguments; ret 0) */
int CDarkTempleRole::Kind()
{
    return DARK_KIND;
}

/* 0x42E960 (thiscall, no arguments; ret 0): the destructor body */
void CDarkTempleRole::Destruct()
{
    CALL_OPERATOR_DELETE(itemsBegin);
    itemsBegin = nullptr;
    itemsEnd = nullptr;
    itemsCap = nullptr;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x42E940 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CDarkTempleRole *CDarkTempleRole::ScalarDeleting(unsigned flags)
{
    CDarkTempleRole *self = this;
    self->Destruct();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(self);
    return self;
}

/* 0x42EAF0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070,
   rebuilt); then " 1 ", the six counters (+0x180), the fields +0x198, +0x19C and +0x1A0, the count of the int vector at +0x1A8
   (unsigned, (end - begin) / 4; 0 when the vector is null) and each of its ints. */
void CDarkTempleRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    for (int i = 0; i < 6; i++)
        s << (char)(' ') << (int)counters[i] << (char)(' ');
    s << (char)(' ') << (int)field198 << (char)(' ');
    s << (char)(' ') << (int)field19C << (char)(' ');
    s << (char)(' ') << (int)field1A0 << (char)(' ');
    unsigned count = itemsBegin ? (unsigned)(itemsEnd - itemsBegin) : 0u;
    s << (char)(' ') << count << (char)(' ');
    for (unsigned i = 0; i < count; i++)
        s << (char)(' ') << (int)itemsBegin[i] << (char)(' ');
}

/* 0x42F540 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object, then the building image (0x586370, the job counters at +0x4C) with the object's tribe nibble (byte +0x20 & 0xF),
   its word +0x0C and the value 1. The out block's layout is not named yet. */
void CDarkTempleRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    void **vt = *reinterpret_cast<void ***>(this);
    ((void (CC_THISCALL *)(void *, void *))vt[4])(this, obj);
    GetBuildingImage(DARK_GFX(), out, obj->byte20 & 0xF, obj->word0C, 1, &jobs[0]);
}

/* 0x42EC30 (thiscall, one argument: the building; ret 4): virtual slot 7. The index t = 83 * (byte20 & 0xF) + word0C; the entry is
   0x68CFB0 + 848 * t. The key is (the high word of point48 as a signed value << 16) + the low word + 0x10001. */
void CDarkTempleRole::SetTypeEntry(game::simulation::CBuilding *building)
{
    uint32_t low = building->byte20 & 0xF;
    uint32_t index = low * 83u + building->word0C;
    typeEntry = BuildingTypeEntry(index);

    uint32_t point = static_cast<uint32_t>(building->point48);
    uint32_t high = static_cast<uint32_t>(static_cast<int32_t>(point) >> 16) << 16;
    typeKey = high + (point & 0xFFFF) + 0x10001u;
}

/* 0x42E910 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CDarkTempleRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x42E920 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CDarkTempleRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x42E8B0 (thiscall, one argument; ret 4): virtual slot 13 */
bool CDarkTempleRole::ReturnFalseSlot13(int unused)
{
    (void)unused;
    return false;
}

/* 0x42E8C0 (thiscall, one argument; ret 4): virtual slot 14 */
bool CDarkTempleRole::ReturnFalseSlot14(int unused)
{
    (void)unused;
    return false;
}

/* 0x42E8D0 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CDarkTempleRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x42E8E0 (thiscall, two arguments; ret 8): virtual slot 22, empty */
void CDarkTempleRole::NoOpSlot22(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x42E930 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CDarkTempleRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL int S4R_CDarkTempleRole_TypeId(game::roles::buildings::CDarkTempleRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDarkTempleRole_Kind(game::roles::buildings::CDarkTempleRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CDarkTempleRole *S4R_CDarkTempleRole_ScalarDeleting(game::roles::buildings::CDarkTempleRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDarkTempleRole_Dump(game::roles::buildings::CDarkTempleRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_Destruct(game::roles::buildings::CDarkTempleRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_SetTypeEntry(game::roles::buildings::CDarkTempleRole *self, game::simulation::CBuilding *building)
{
    self->SetTypeEntry(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnTrueSlot10(game::roles::buildings::CDarkTempleRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnTrueSlot11(game::roles::buildings::CDarkTempleRole *self)
{
    bool r = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnFalseSlot13(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    bool r = self->ReturnFalseSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnFalseSlot14(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    bool r = self->ReturnFalseSlot14(unused);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot17(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot22(game::roles::buildings::CDarkTempleRole *self, int a, int b)
{
    self->NoOpSlot22(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot23(game::roles::buildings::CDarkTempleRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x42EC90 (thiscall, one argument: the object; ret 4): virtual slot 6, the reset of the building's state. */
void game::roles::buildings::CDarkTempleRole::Slot6(game::simulation::ObjectBase *obj)
{
    ((void (CC_THISCALL *)(void *, void *))0x0042A160)(this, obj);
    byte1D = 1;
    const uint32_t first = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x48);
    typeKey = first + 0x10001u;
    for (int i = 0; i < 6; ++i)
        counters[i] = 0;
    field198 = 0;
    field19C = -1024;
    field1A0 = 0;
    /* the original copies the list from its end to its end, which copies nothing, and then sets the end to the begin */
    itemsEnd = itemsBegin;
    ((void (CC_THISCALL *)(void *, int32_t))0x00470C70)(obj, 0x1F);
}

CC_THISCALL void S4R_CDarkTempleRole_Slot6(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_Slot5(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}
