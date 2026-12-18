/* CFarmBuildingRole.cpp - CFarmBuildingRole (CFarmBuildingRole.hpp): 0x4256C0 (slot 2, the scalar deleting destructor),
   0x4256E0 (its body), 0x425680 (slot 0), 0x425690 (slot 10), 0x4256A0 (slot 11), 0x425640 (slot 13), 0x425650 (slot 14),
   0x425660 (slot 17), 0x430480 (slot 18), 0x4256B0 (slot 23), 0x425670 (slot 28), 0x42FD70 (slot 1, the dump), 0x42FDD0
   (slot 7, the footprint lookup), slot 5 (0x4302A0, below). Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CFarmBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"

#define FARM_GFX()               static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))  /* the graphics manager */

using game::simulation::CObjectList;

/* game globals and original functions */
#define FARM_FOOTPRINTS           ((uint8_t *)0x0068CFB0)                  /* the footprint table, 848-byte records (as CBarrackRole) */
#define FARM_FOOTPRINT_SIZE       848u                                     /* the size of a footprint record */
#define FARM_FOOTPRINT_KIND       83u                                      /* the index step of the object's kind (byte +0x20 & 0xF) */
#define FARM_TYPE_ID              GAME_VAR(int, 0x00628AAC)                /* the role's type id (slot 0) */
#define FARM_SLOT28_VALUE         8                                        /* the value of slot 28 */
#define FARM_OBJECT_FLAG_BIT      0x10                                     /* bit of the object's flags set or cleared by slot 18 */

namespace game {
namespace roles {
namespace buildings {

/* 0x4302A0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The same body as the gather role's
   slot 5 (0x430A20): the base step (slot 4), the building image (0x586370), the base's 0x429930, and one record (0x41A2A0 at
   out+0x218) when the object (objectId, +0x17C) has byte +0x49 equal to 1. The out block's layout is not named yet. */
void CFarmBuildingRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    void **vt = *reinterpret_cast<void ***>(this);
    ((void (CC_THISCALL *)(void *, void *))vt[4])(this, obj);
    GetBuildingImage(FARM_GFX(), out, obj->byte20 & 0xF, obj->word0C, 1, &jobs[0]);
    ((void (CC_THISCALL *)(void *, void *, uint32_t))0x00429930)(this, out, obj->byte20 >> 4);
    game::simulation::ObjectBase *listed = reinterpret_cast<game::simulation::ObjectBase **>(0x00738A4C)[objectId];
    if (reinterpret_cast<const uint8_t *>(listed)[0x49] == 1)
        ((void (CC_STDCALL *)(void *))0x0041A2A0)(reinterpret_cast<uint8_t *>(out) + 0x218);
}

/* 0x4256E0 (thiscall, no arguments; ret 0): the destructor body */
void CFarmBuildingRole::DestructorBody()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x4256C0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CFarmBuildingRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x425680 (thiscall, no arguments; ret 0): virtual slot 0 */
int CFarmBuildingRole::TypeId()
{
    return FARM_TYPE_ID;
}

/* 0x425690 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CFarmBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x4256A0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CFarmBuildingRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x42FD70 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 1 " and the word objectId (+0x17C, unsigned). */
/* 0x430480 (thiscall, two arguments: an unused int, the flag byte; ret 8): virtual slot 18. The object of the table entry
   objectId gets the bit 0x10 of its flags (field14) set when the byte is not zero, cleared otherwise. */
void CFarmBuildingRole::SetObjectFlag10(int unused, uint8_t set)
{
    (void)unused;
    game::simulation::ObjectBase *object = CObjectList::Instance()[objectId];
    if (set != 0)
        object->field14 |= FARM_OBJECT_FLAG_BIT;
    else
        object->field14 &= ~FARM_OBJECT_FLAG_BIT;
}
/* 0x42FDD0 (thiscall, one argument: the object; ret 4): virtual slot 7. The index is 83 * (byte +0x20 & 0xF) + the word at
   +0xC of the object; the record is 848 bytes. The two object fields are read as bytes (ObjectBase does not name them). */
void CFarmBuildingRole::SelectFootprint(game::simulation::ObjectBase *obj)
{
    uint8_t kind = obj->byte20 & 0xF;
    uint16_t word0C = *reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(obj) + 0x0C);
    uint32_t index = FARM_FOOTPRINT_KIND * kind + word0C;
    footprint = FARM_FOOTPRINTS + FARM_FOOTPRINT_SIZE * index;
}

void CFarmBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (unsigned short)objectId << (char)(' ');
}

/* 0x425640 (thiscall, one argument; ret 4): virtual slot 13 */
int CFarmBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425650 (thiscall, one argument; ret 4): virtual slot 14 */
unsigned CFarmBuildingRole::ObjectId(int unused)
{
    (void)unused;
    return objectId;
}

/* 0x425660 (thiscall, one argument; ret 4): virtual slot 17 */
void CFarmBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x4256B0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CFarmBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x425670 (thiscall, no arguments; ret 0): virtual slot 28 */
int CFarmBuildingRole::ReturnConstSlot28()
{
    return FARM_SLOT28_VALUE;
}

}
}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

CC_THISCALL void S4R_CFarmBuildingRole_Dump(game::roles::buildings::CFarmBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_CFarmBuildingRole_ScalarDeleting(game::roles::buildings::CFarmBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CFarmBuildingRole_DestructorBody(game::roles::buildings::CFarmBuildingRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CFarmBuildingRole_TypeId(game::roles::buildings::CFarmBuildingRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CFarmBuildingRole_ReturnTrueSlot10(game::roles::buildings::CFarmBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CFarmBuildingRole_ReturnTrueSlot11(game::roles::buildings::CFarmBuildingRole *self)
{
    bool r = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CFarmBuildingRole_ReturnZeroSlot13(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL unsigned S4R_CFarmBuildingRole_ObjectId(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    unsigned r = self->ObjectId(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CFarmBuildingRole_Slot5(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFarmBuildingRole_NoOpSlot17(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFarmBuildingRole_NoOpSlot23(game::roles::buildings::CFarmBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFarmBuildingRole_SetObjectFlag10(game::roles::buildings::CFarmBuildingRole *self, int unused, uint8_t set)
{
    self->SetObjectFlag10(unused, set);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CFarmBuildingRole_ReturnConstSlot28(game::roles::buildings::CFarmBuildingRole *self)
{
    int r = self->ReturnConstSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CFarmBuildingRole_SelectFootprint(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SelectFootprint(obj);
    S4R_NO_TAIL_JUMP();
}
