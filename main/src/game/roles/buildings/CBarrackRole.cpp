/* CBarrackRole.cpp - CBarrackRole (CBarrackRole.hpp): 0x41D6E0 (slot 2, the scalar deleting destructor), 0x41D700 (its body),
   0x41D6A0 (slot 0), 0x41D6B0 (slot 10), 0x41D6C0 (slot 11), 0x41D680 (slot 17), 0x41DAF0 (slot 19), 0x41E3B0 (slot 20),
   0x41D6D0 (slot 23), 0x41D690 (slot 28), 0x41D920 (slot 7, the footprint lookup). Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/ObjectBase.hpp"

/* game globals and original functions */
#define BARRACK_TYPE_ID        GAME_VAR(int, 0x00628138)                /* the role's type id (slot 0) */
#define BARRACK_FOOTPRINTS     ((uint8_t *)0x0068CFB0)                  /* the footprint table, 0x350-byte records (CBuilding.cpp) */
#define BARRACK_FOOTPRINT_SIZE 0x350u                                   /* the size of a footprint record */
#define BARRACK_FOOTPRINT_KIND 83u                                      /* the index step of the object's kind (byte +0x20 & 0xF) */
#define BARRACK_SLOT28_VALUE   11                                       /* the value of slot 28 */
#define IBUILDING_VTABLE       ((void *)0x005C4244)                     /* the vptr of IBuildingRole, stored by the destructor */
#define ORIG_FREE              ((void (CC_CDECL *)(void *))0x005AFEF6)  /* the block free (cdecl, one argument) */

namespace game {
namespace roles {
namespace buildings {

/* 0x41D700 (thiscall, no arguments; ret 0): the destructor body */
void CBarrackRole::DestructorBody()
{
    ORIG_FREE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    vtable = IBUILDING_VTABLE;
}

/* 0x41D6E0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CBarrackRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        ORIG_FREE((void *)this);
    return this;
}

/* 0x41D6A0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CBarrackRole::TypeId()
{
    return BARRACK_TYPE_ID;
}

/* 0x41D6B0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CBarrackRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x41D6C0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CBarrackRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x41D680 (thiscall, one argument; ret 4): virtual slot 17 */
void CBarrackRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x41DAF0 (thiscall, two arguments; ret 8): virtual slot 19 */
bool CBarrackRole::ReturnTrueSlot19(int a, int b)
{
    (void)a;
    (void)b;
    return true;
}

/* 0x41E3B0 (thiscall, one argument; ret 4): virtual slot 20 */
void CBarrackRole::NoOpSlot20(int unused)
{
    (void)unused;
}

/* 0x41D6D0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CBarrackRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x41D690 (thiscall, no arguments; ret 0): virtual slot 28 */
int CBarrackRole::ReturnConstSlot28()
{
    return BARRACK_SLOT28_VALUE;
}

/* 0x41D920 (thiscall, one argument: the object; ret 4): virtual slot 7. The index is 83 * (byte +0x20 & 0xF) + the word at
   +0xC of the object; the record is 848 (0x350) bytes. The two object fields are read as bytes (ObjectBase does not name them). */
void CBarrackRole::SelectFootprint(game::simulation::ObjectBase *obj)
{
    uint8_t kind = obj->byte20 & 0xF;
    uint16_t word0C = *reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(obj) + 0x0C);
    uint32_t index = BARRACK_FOOTPRINT_KIND * kind + word0C;
    footprint = BARRACK_FOOTPRINTS + BARRACK_FOOTPRINT_SIZE * index;
}

}
}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

CC_THISCALL game::roles::IBuildingRole *S4R_CBarrackRole_ScalarDeleting(game::roles::buildings::CBarrackRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CBarrackRole_DestructorBody(game::roles::buildings::CBarrackRole *self)
{
    self->DestructorBody();
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CBarrackRole_TypeId(game::roles::buildings::CBarrackRole *self)
{
    int r = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot10(game::roles::buildings::CBarrackRole *self)
{
    bool r = self->ReturnTrueSlot10();
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot11(game::roles::buildings::CBarrackRole *self)
{
    bool r = self->ReturnTrueSlot11();
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot17(game::roles::buildings::CBarrackRole *self, int unused)
{
    self->NoOpSlot17(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot19(game::roles::buildings::CBarrackRole *self, int a, int b)
{
    bool r = self->ReturnTrueSlot19(a, b);
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot20(game::roles::buildings::CBarrackRole *self, int unused)
{
    self->NoOpSlot20(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot23(game::roles::buildings::CBarrackRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_CBarrackRole_ReturnConstSlot28(game::roles::buildings::CBarrackRole *self)
{
    int r = self->ReturnConstSlot28();
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_CBarrackRole_SelectFootprint(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj)
{
    self->SelectFootprint(obj);
    __asm__ __volatile__("" ::: "memory");
}
