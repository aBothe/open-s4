/* CFarmBuildingRole.cpp - CFarmBuildingRole (CFarmBuildingRole.hpp): 0x4256C0 (slot 2, the scalar deleting destructor),
   0x4256E0 (its body), 0x425680 (slot 0), 0x425690 (slot 10), 0x4256A0 (slot 11), 0x425640 (slot 13), 0x425650 (slot 14),
   0x425660 (slot 17), 0x4256B0 (slot 23), 0x425670 (slot 28). Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CFarmBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"

/* game globals and original functions */
#define FARM_TYPE_ID              GAME_VAR(int, 0x00628AAC)                /* the role's type id (slot 0) */
#define FARM_SLOT28_VALUE         8                                        /* the value of slot 28 */
#define IBUILDING_VTABLE          ((void *)0x005C4244)                     /* the vptr of IBuildingRole, stored by the destructor */
#define ORIG_FREE                 ((void (CC_CDECL *)(void *))0x005AFEF6)  /* the block free (cdecl, one argument) */

namespace game {
namespace roles {
namespace buildings {

/* 0x4256E0 (thiscall, no arguments; ret 0): the destructor body */
void CFarmBuildingRole::DestructorBody()
{
    vtable = IBUILDING_VTABLE;
}

/* 0x4256C0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CFarmBuildingRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        ORIG_FREE((void *)this);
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

CC_THISCALL game::roles::IBuildingRole *S4R_CFarmBuildingRole_ScalarDeleting(game::roles::buildings::CFarmBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CFarmBuildingRole_DestructorBody(game::roles::buildings::CFarmBuildingRole *self)
{
    self->DestructorBody();
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CFarmBuildingRole_TypeId(game::roles::buildings::CFarmBuildingRole *self)
{
    int r = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL uint8_t S4R_CFarmBuildingRole_ReturnTrueSlot10(game::roles::buildings::CFarmBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CFarmBuildingRole_ReturnTrueSlot11(game::roles::buildings::CFarmBuildingRole *self)
{
    bool r = self->ReturnTrueSlot11();
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CFarmBuildingRole_ReturnZeroSlot13(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL unsigned S4R_CFarmBuildingRole_ObjectId(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    unsigned r = self->ObjectId(unused);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CFarmBuildingRole_NoOpSlot17(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CFarmBuildingRole_NoOpSlot23(game::roles::buildings::CFarmBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CFarmBuildingRole_ReturnConstSlot28(game::roles::buildings::CFarmBuildingRole *self)
{
    int r = self->ReturnConstSlot28();
    __asm__ __volatile__("" ::: "memory");
    return r;
}
