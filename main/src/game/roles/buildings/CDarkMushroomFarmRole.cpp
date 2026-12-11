/* CDarkMushroomFarmRole.cpp - CDarkMushroomFarmRole (CDarkMushroomFarmRole.hpp): 0x425A10 (slot 2, the scalar deleting
   destructor), 0x425A30 (its body), 0x4259E0 (slot 0), 0x4259F0 (slot 10), 0x4259A0 (slot 13), 0x4259B0 (slot 14),
   0x4259C0 (slot 17), 0x42DDE0 (slot 19), 0x42E190 (slot 22), 0x425A00 (slot 23), 0x4259D0 (slot 28).
   Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CDarkMushroomFarmRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/ObjectIds.hpp"

/* game globals and original functions */
#define DARK_MUSHROOM_TYPE_ID     GAME_VAR(int, 0x00628A20)                /* the role's type id (slot 0) */
#define DARK_MUSHROOM_SLOT28_VALUE 0x14                                    /* the value of slot 28 */
#define DARK_MUSHROOM_FLAG_BIT    0x100u                                   /* bit of the object's flags cleared by slot 19 */
#define IBUILDING_VTABLE          ((void *)0x005C4244)                      /* the vptr of IBuildingRole, stored by the destructor */
#define ORIG_FREE                 ((void (CC_CDECL *)(void *))0x005AFEF6)   /* the block free (cdecl, one argument) */

namespace game {
namespace roles {
namespace buildings {

/* 0x425A30 (thiscall, no arguments; ret 0): the destructor body (the role owns no blocks) */
void CDarkMushroomFarmRole::DestructorBody()
{
    vtable = IBUILDING_VTABLE;
}

/* 0x425A10 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CDarkMushroomFarmRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        ORIG_FREE((void *)this);
    return this;
}

/* 0x4259E0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CDarkMushroomFarmRole::TypeId()
{
    return DARK_MUSHROOM_TYPE_ID;
}

/* 0x4259F0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CDarkMushroomFarmRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x4259A0 (thiscall, one argument; ret 4): virtual slot 13 */
int CDarkMushroomFarmRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x4259B0 (thiscall, one argument; ret 4): virtual slot 14 */
int CDarkMushroomFarmRole::ReturnZeroSlot14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x4259C0 (thiscall, one argument; ret 4): virtual slot 17 */
void CDarkMushroomFarmRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x42DDE0 (thiscall, two arguments; ret 8; returns false): virtual slot 19. The target id is the second argument. */
bool CDarkMushroomFarmRole::SetTarget(int unused, unsigned id)
{
    (void)unused;
    targetId = (uint16_t)id;
    g_objects[id]->field14 &= ~(int)DARK_MUSHROOM_FLAG_BIT;
    byte1D = 1;
    return false;
}

/* 0x42E190 (thiscall, two arguments; ret 8): virtual slot 22 */
void CDarkMushroomFarmRole::NoOpSlot22(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x425A00 (thiscall, two arguments; ret 8): virtual slot 23 */
void CDarkMushroomFarmRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x4259D0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CDarkMushroomFarmRole::ReturnConstSlot28()
{
    return DARK_MUSHROOM_SLOT28_VALUE;
}

}
}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

CC_THISCALL game::roles::IBuildingRole *S4R_CDarkMushroomFarmRole_ScalarDeleting(game::roles::buildings::CDarkMushroomFarmRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_DestructorBody(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    self->DestructorBody();
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CDarkMushroomFarmRole_TypeId(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    int r = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL uint8_t S4R_CDarkMushroomFarmRole_ReturnTrueSlot10(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    bool r = self->ReturnTrueSlot10();
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CDarkMushroomFarmRole_ReturnZeroSlot13(game::roles::buildings::CDarkMushroomFarmRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL int S4R_CDarkMushroomFarmRole_ReturnZeroSlot14(game::roles::buildings::CDarkMushroomFarmRole *self, int unused)
{
    int r = self->ReturnZeroSlot14(unused);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_NoOpSlot17(game::roles::buildings::CDarkMushroomFarmRole *self, int unused)
{
    self->NoOpSlot17(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_CDarkMushroomFarmRole_SetTarget(game::roles::buildings::CDarkMushroomFarmRole *self, int unused, unsigned targetId)
{
    bool r = self->SetTarget(unused, targetId);
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_NoOpSlot22(game::roles::buildings::CDarkMushroomFarmRole *self, int a, int b)
{
    self->NoOpSlot22(a, b);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CDarkMushroomFarmRole_NoOpSlot23(game::roles::buildings::CDarkMushroomFarmRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CDarkMushroomFarmRole_ReturnConstSlot28(game::roles::buildings::CDarkMushroomFarmRole *self)
{
    int r = self->ReturnConstSlot28();
    __asm__ __volatile__("" ::: "memory");
    return r;
}
