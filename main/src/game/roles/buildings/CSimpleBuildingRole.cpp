/* CSimpleBuildingRole.cpp - CSimpleBuildingRole (CSimpleBuildingRole.hpp): 0x4255F0 (Destruct), 0x4255D0 (slot 2), 0x438990 (slot 1),
   0x425590 (slot 0), 0x425580 (slot 28), 0x4255A0 (slot 10), 0x4255B0 (slot 11), 0x425550 (slot 13), 0x425560 (slot 14),
   0x425570 (slot 17), 0x4255C0 (slot 23).
   Not rebuilt yet (original code): slot 3 (0x438BF0), slot 5 (0x4390B0), slot 6 (0x438A70), slot 7 (0x4389F0, the type setter
   with the 0x72E154 kind table), slot 19 (0x438B00), slot 22 (0x439140), the stream constructor (0x438920). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CSimpleBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/SaveStream.hpp"

/* game globals and the vtable of the base */
#define SIMPLE_TYPE_ID   GAME_VAR(int, 0x006293D8)   /* the role's type id (slot 0) */
#define SIMPLE_VTABLE    ((void *)0x005C4244)        /* the vptr of IBuildingRole, stored by the destructor body */

namespace game {
namespace roles {
namespace buildings {

/* 0x4255F0 (thiscall, no arguments; ret 0): the destructor body, stores the IBuildingRole vptr */
void CSimpleBuildingRole::Destruct()
{
    vtable = SIMPLE_VTABLE;
}

/* 0x4255D0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CSimpleBuildingRole *CSimpleBuildingRole::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x438990 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump, then the constant 1 and the
   byte at +0x17C as an int, written as " 1 " then " " byte " " (the same pattern as the gather role's dump) */
void CSimpleBuildingRole::Dump(void *stream)
{
    IBuildingRole::Dump(stream);
    SAVE_CHAR(stream, ' ');
    SAVE_UINT(stream, 1);
    SAVE_CHAR(stream, ' ');
    SAVE_CHAR(stream, ' ');
    SAVE_INT(stream, byte17C);
    SAVE_CHAR(stream, ' ');
}

/* 0x425590 (thiscall, no arguments; ret 0): virtual slot 0 */
int CSimpleBuildingRole::TypeId()
{
    return SIMPLE_TYPE_ID;
}

/* 0x425580 (thiscall, no arguments; ret 0): virtual slot 28 */
int CSimpleBuildingRole::ReturnOneSlot28()
{
    return 1;
}

/* 0x4255A0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CSimpleBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x4255B0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CSimpleBuildingRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x425550 (thiscall, one argument, unused; ret 4): virtual slot 13 */
uint32_t CSimpleBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425560 (thiscall, one argument, unused; ret 4): virtual slot 14 */
uint32_t CSimpleBuildingRole::ReturnZeroSlot14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425570 (thiscall, one argument, unused; ret 4): virtual slot 17 */
void CSimpleBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x4255C0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CSimpleBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL void S4R_CSimpleBuildingRole_Destruct(game::roles::buildings::CSimpleBuildingRole *self)
{
    self->Destruct();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CSimpleBuildingRole *S4R_CSimpleBuildingRole_ScalarDeleting(game::roles::buildings::CSimpleBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSimpleBuildingRole_Dump(game::roles::buildings::CSimpleBuildingRole *self, void *stream)
{
    self->Dump(stream);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CSimpleBuildingRole_TypeId(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSimpleBuildingRole_ReturnOneSlot28(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnOneSlot28();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSimpleBuildingRole_ReturnTrueSlot10(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnTrueSlot10();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSimpleBuildingRole_ReturnTrueSlot11(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnTrueSlot11();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSimpleBuildingRole_ReturnZeroSlot13(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot13(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSimpleBuildingRole_ReturnZeroSlot14(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot14(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSimpleBuildingRole_NoOpSlot17(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_NoOpSlot23(game::roles::buildings::CSimpleBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    ROLE_NO_TAIL_JUMP();
}
