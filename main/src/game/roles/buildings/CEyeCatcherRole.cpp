/* CEyeCatcherRole.cpp - CEyeCatcherRole (CEyeCatcherRole.hpp): 0x425930 (TypeId), 0x425920 (Kind), 0x425970 (ScalarDeleting),
   0x425990 (Destruct, the body of the scalar deleting destructor), 0x42FA20 (SetTypeEntry, slot 7), 0x42FA90 (slot 3),
   0x425940 and 0x425950 (slots 10 and 11), 0x4258F0 and 0x425900 (slots 13 and 14), 0x425910 (slot 17), 0x425960 (slot 23).
   Not rebuilt (original code): 0x42F9F0 (slot 1, the dump), 0x42FAA0 (slot 5), 0x42FA60 (slot 6, calls 0x42A160 and the
   role's slot 22), 0x42FB40 (slot 22, the statistics writer). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "game/CBuilding.hpp"

/* game globals and original functions */
#define EYE_TYPE_ID          GAME_VAR(int, 0x00628AA8)  /* the role's type id (slot 0) */
#define EYE_KIND             0x13                       /* the kind number (slot 28), a guess */
#define EYE_TYPE_TABLE       0x0068CFB0u                /* the building type table of SetTypeEntry, 848 bytes per entry */
#define EYE_TYPE_ENTRY       848u
#define EYE_ORIG_FREE        ((void (CC_CDECL *)(void *))0x005AFEF6)   /* the block free (cdecl, one argument) */
#define EYE_IBUILDING_VTABLE ((void *)0x005C4244)       /* the vptr of IBuildingRole, stored by the destructor body */

namespace game {
namespace roles {
namespace buildings {

/* 0x425930 (thiscall, no arguments; ret 0) */
int CEyeCatcherRole::TypeId()
{
    return EYE_TYPE_ID;
}

/* 0x425920 (thiscall, no arguments; ret 0) */
int CEyeCatcherRole::Kind()
{
    return EYE_KIND;
}

/* 0x425990 (thiscall, no arguments; ret 0): the destructor body */
void CEyeCatcherRole::Destruct()
{
    vtable = EYE_IBUILDING_VTABLE;
}

/* 0x425970 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CEyeCatcherRole *CEyeCatcherRole::ScalarDeleting(unsigned flags)
{
    CEyeCatcherRole *self = this;
    self->Destruct();
    if ((flags & 1) != 0)
        EYE_ORIG_FREE(self);
    return self;
}

/* 0x42FA20 (thiscall, one argument: the building; ret 4): virtual slot 7. The index t = 83 * (byte20 & 0xF) + word0C; the entry is
   0x68CFB0 + 848 * t. Only the entry pointer is stored here. */
void CEyeCatcherRole::SetTypeEntry(game::simulation::CBuilding *building)
{
    uint32_t low = building->byte20 & 0xF;
    uint32_t index = low * 83u + building->word0C;
    typeEntry = reinterpret_cast<void *>(EYE_TYPE_TABLE + index * EYE_TYPE_ENTRY);
}

/* 0x42FA90 (thiscall, one argument; ret 4): virtual slot 3, empty */
void CEyeCatcherRole::NoOpSlot3(int unused)
{
    (void)unused;
}

/* 0x425940 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CEyeCatcherRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x425950 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CEyeCatcherRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x4258F0 (thiscall, one argument; ret 4): virtual slot 13 */
bool CEyeCatcherRole::ReturnFalseSlot13(int unused)
{
    (void)unused;
    return false;
}

/* 0x425900 (thiscall, one argument; ret 4): virtual slot 14 */
bool CEyeCatcherRole::ReturnFalseSlot14(int unused)
{
    (void)unused;
    return false;
}

/* 0x425910 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CEyeCatcherRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x425960 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CEyeCatcherRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL int S4R_CEyeCatcherRole_TypeId(game::roles::buildings::CEyeCatcherRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CEyeCatcherRole_Kind(game::roles::buildings::CEyeCatcherRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CEyeCatcherRole *S4R_CEyeCatcherRole_ScalarDeleting(game::roles::buildings::CEyeCatcherRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CEyeCatcherRole_Destruct(game::roles::buildings::CEyeCatcherRole *self)
{
    self->Destruct();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_SetTypeEntry(game::roles::buildings::CEyeCatcherRole *self, game::simulation::CBuilding *building)
{
    self->SetTypeEntry(building);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_NoOpSlot3(game::roles::buildings::CEyeCatcherRole *self, int unused)
{
    self->NoOpSlot3(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CEyeCatcherRole_ReturnTrueSlot10(game::roles::buildings::CEyeCatcherRole *self)
{
    bool r = self->ReturnTrueSlot10();
    ROLE_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CEyeCatcherRole_ReturnTrueSlot11(game::roles::buildings::CEyeCatcherRole *self)
{
    bool r = self->ReturnTrueSlot11();
    ROLE_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CEyeCatcherRole_ReturnFalseSlot13(game::roles::buildings::CEyeCatcherRole *self, int unused)
{
    bool r = self->ReturnFalseSlot13(unused);
    ROLE_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CEyeCatcherRole_ReturnFalseSlot14(game::roles::buildings::CEyeCatcherRole *self, int unused)
{
    bool r = self->ReturnFalseSlot14(unused);
    ROLE_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CEyeCatcherRole_NoOpSlot17(game::roles::buildings::CEyeCatcherRole *self, int unused)
{
    self->NoOpSlot17(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CEyeCatcherRole_NoOpSlot23(game::roles::buildings::CEyeCatcherRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    ROLE_NO_TAIL_JUMP();
}
