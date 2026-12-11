/* CWorkshopBuildingRole.cpp - CWorkshopBuildingRole (CWorkshopBuildingRole.hpp): 0x442980 (slot 2, the scalar deleting
   destructor), 0x4429A0 (its body), 0x442950 (slot 0), 0x442960 (slot 10), 0x443100 (slot 17), 0x442970 (slot 23),
   0x442940 (slot 28). Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"

/* game globals and original functions */
#define WORKSHOP_TYPE_ID       GAME_VAR(int, 0x00629474)                /* the role's type id (slot 0) */
#define WORKSHOP_KIND          5                                        /* the kind number of the workshop (slot 28) */
#define IBUILDING_VTABLE       ((void *)0x005C4244)                     /* the vptr of IBuildingRole, stored by the body */
#define ORIG_FREE              ((void (CC_CDECL *)(void *))0x005AFEF6)  /* the block free (cdecl, one argument) */

namespace game {
namespace roles {
namespace buildings {

/* 0x4429A0 (thiscall, no arguments; ret 0): the destructor body */
void CWorkshopBuildingRole::DestructorBody()
{
    ORIG_FREE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    vtable = IBUILDING_VTABLE;
}

/* 0x442980 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CWorkshopBuildingRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        ORIG_FREE((void *)this);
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

/* 0x442940 (thiscall, no arguments; ret 0): virtual slot 28 */
int CWorkshopBuildingRole::KindSlot28()
{
    return WORKSHOP_KIND;
}

}
}
}

/* the hook thunks end in their own ret N (a forwarding call is followed by the barrier, so no tail jump is made) */
CC_THISCALL game::roles::IBuildingRole *S4R_CWorkshopBuildingRole_ScalarDeleting(game::roles::buildings::CWorkshopBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_DestructorBody(game::roles::buildings::CWorkshopBuildingRole *self)
{
    self->DestructorBody();
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CWorkshopBuildingRole_TypeId(game::roles::buildings::CWorkshopBuildingRole *self)
{
    int r = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL uint8_t S4R_CWorkshopBuildingRole_ReturnTrueSlot10(game::roles::buildings::CWorkshopBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_NoOpSlot17(game::roles::buildings::CWorkshopBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CWorkshopBuildingRole_NoOpSlot23(game::roles::buildings::CWorkshopBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CWorkshopBuildingRole_KindSlot28(game::roles::buildings::CWorkshopBuildingRole *self)
{
    int r = self->KindSlot28();
    __asm__ __volatile__("" ::: "memory");
    return r;
}
