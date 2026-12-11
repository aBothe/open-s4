/* CDarkTempleRole.cpp - CDarkTempleRole (CDarkTempleRole.hpp): 0x42E900 (TypeId), 0x42E8F0 (Kind), 0x42E940 (ScalarDeleting),
   0x42E960 (Destruct, the body of the scalar deleting destructor), 0x42EC30 (SetTypeEntry, slot 7), 0x42E910 and 0x42E920
   (slots 10 and 11), 0x42E8B0 and 0x42E8C0 (slots 13 and 14), 0x42E8D0 (slot 17), 0x42E8E0 and 0x42E930 (slots 22 and 23).
   Not rebuilt (original code): 0x42EAF0 (slot 1, the dump), 0x42ED30 (slot 3), 0x42F540 (slot 5), 0x42EC90 (slot 6), 0x42F440
   (slot 19), the constructor 0x42E7F0 and the stream constructor 0x42E9A0 (the istream reads). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/CBuilding.hpp"

/* game globals and original functions */
#define DARK_TYPE_ID        GAME_VAR(int, 0x00628AA4)   /* the role's type id (slot 0) */
#define DARK_KIND           0x12                        /* the kind number (slot 28), a guess */
#define DARK_TYPE_TABLE     0x0068CFB0u                 /* the building type table of SetTypeEntry, 848 bytes per entry */
#define DARK_TYPE_ENTRY     848u
#define DARK_ORIG_FREE      ((void (CC_CDECL *)(void *))0x005AFEF6)   /* the block free (cdecl, one argument) */
#define DARK_IBUILDING_VTABLE ((void *)0x005C4244)      /* the vptr of IBuildingRole, stored by the destructor body */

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
    DARK_ORIG_FREE(itemsBegin);
    itemsBegin = nullptr;
    itemsEnd = nullptr;
    itemsCap = nullptr;
    vtable = DARK_IBUILDING_VTABLE;
}

/* 0x42E940 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CDarkTempleRole *CDarkTempleRole::ScalarDeleting(unsigned flags)
{
    CDarkTempleRole *self = this;
    self->Destruct();
    if ((flags & 1) != 0)
        DARK_ORIG_FREE(self);
    return self;
}

/* 0x42EC30 (thiscall, one argument: the building; ret 4): virtual slot 7. The index t = 83 * (byte20 & 0xF) + word0C; the entry is
   0x68CFB0 + 848 * t. The key is (the high word of point48 as a signed value << 16) + the low word + 0x10001. */
void CDarkTempleRole::SetTypeEntry(game::simulation::CBuilding *building)
{
    uint32_t low = building->byte20 & 0xF;
    uint32_t index = low * 83u + building->word0C;
    typeEntry = reinterpret_cast<void *>(DARK_TYPE_TABLE + index * DARK_TYPE_ENTRY);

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
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL int S4R_CDarkTempleRole_TypeId(game::roles::buildings::CDarkTempleRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CDarkTempleRole_Kind(game::roles::buildings::CDarkTempleRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CDarkTempleRole *S4R_CDarkTempleRole_ScalarDeleting(game::roles::buildings::CDarkTempleRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDarkTempleRole_Destruct(game::roles::buildings::CDarkTempleRole *self)
{
    self->Destruct();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_SetTypeEntry(game::roles::buildings::CDarkTempleRole *self, game::simulation::CBuilding *building)
{
    self->SetTypeEntry(building);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnTrueSlot10(game::roles::buildings::CDarkTempleRole *self)
{
    bool r = self->ReturnTrueSlot10();
    ROLE_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnTrueSlot11(game::roles::buildings::CDarkTempleRole *self)
{
    bool r = self->ReturnTrueSlot11();
    ROLE_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnFalseSlot13(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    bool r = self->ReturnFalseSlot13(unused);
    ROLE_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CDarkTempleRole_ReturnFalseSlot14(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    bool r = self->ReturnFalseSlot14(unused);
    ROLE_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot17(game::roles::buildings::CDarkTempleRole *self, int unused)
{
    self->NoOpSlot17(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot22(game::roles::buildings::CDarkTempleRole *self, int a, int b)
{
    self->NoOpSlot22(a, b);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkTempleRole_NoOpSlot23(game::roles::buildings::CDarkTempleRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    ROLE_NO_TAIL_JUMP();
}
