/* CSmallTempleRole.cpp - CSmallTempleRole (CSmallTempleRole.hpp): 0x4257E0 (TypeId), 0x4257D0 (Kind), 0x4394D0 (Dump),
   0x425820 (ScalarDeleting), 0x439550 (SetEntry), 0x439C40 (SetFlag10), 0x4257F0, 0x425800, 0x4257A0, 0x4257B0,
   0x4257C0, 0x425810 (the constant, the field and the empty slots).
   Not rebuilt: 0x439810, 0x439970, 0x439590, 0x4396B0, 0x439AB0 (see the header), the stream constructor 0x439440. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CSmallTempleRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/roles/RoleConstants.hpp"

/* game globals and the original functions still called (their stack cleanup as in the disassembly) */
#define SMALLTEMPLE_TYPE_ID    GAME_VAR(int, 0x006293DC)   /* the role's type id (slot 0) */
#define SMALLTEMPLE_KIND       0x10                         /* the small temple's kind number (slot 28) */
#define SMALLTEMPLE_TABLE      0x0068CFB0                  /* the building-type table: entries of 0x350 bytes */
#define SMALLTEMPLE_ENTRY_SIZE 848                          /* 0x350, the stride of the table (a multiplication of the index Y) */

#define SMALLTEMPLE_VTABLE_IBUILDING ((void *)0x005C4244)  /* the vptr of IBuildingRole */
#define ORIG_FREE            ((void (CC_CDECL *)(void *))0x005AFEF6)   /* the block free (cdecl, one argument) */

/* the dump (the MSVC6 operator<< overloads, the IAT addresses as in IBuildingRole.cpp) */
#define DUMP_CHAR(s, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((s), (c))
#define DUMP_UINT(s, v)    ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))((s), (unsigned)(v))
#define DUMP_USHORT(s, v)  ((void *(CC_THISCALL *)(void *, unsigned short))IAT_PTR(0x005C15B0))((s), (unsigned short)(v))

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the building-type entry of an object: index Y = 83 * kind + word0C (kind = the byte at +0x20 and 0xF), entry = table + 848 * Y */
uint8_t *SmallTempleEntryFor(game::simulation::ObjectBase *obj)
{
    unsigned kind = obj->byte20 & 0xF;
    unsigned y = 83 * kind + obj->word0C;
    return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(SMALLTEMPLE_TABLE) + SMALLTEMPLE_ENTRY_SIZE * y);
}

}

/* 0x4257E0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CSmallTempleRole::TypeId()
{
    return SMALLTEMPLE_TYPE_ID;
}

/* 0x4257D0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CSmallTempleRole::Kind()
{
    return SMALLTEMPLE_KIND;
}

/* 0x4394D0 (thiscall, one argument: the stream; ret 4): virtual slot 1. The base dump, then " 1 " (the constant 1), " <word> "
   (the word at +0x17C) and " <dword> " (the dword at +0x180). */
void CSmallTempleRole::Dump(void *stream)
{
    IBuildingRole::Dump(stream);
    void *s = stream;
    s = DUMP_CHAR(s, ' '); s = DUMP_UINT(s, 1);            s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_USHORT(s, word17C);    s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_UINT(s, dword180);     s = DUMP_CHAR(s, ' ');
}

/* 0x425820 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *CSmallTempleRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = SMALLTEMPLE_VTABLE_IBUILDING;
    if ((flags & 1) != 0)
        ORIG_FREE(this);
    return self;
}

/* 0x439550 (thiscall, one argument: the object; ret 4): virtual slot 7 */
void CSmallTempleRole::SetEntry(game::simulation::ObjectBase *obj)
{
    entry = SmallTempleEntryFor(obj);
}

/* 0x439C40 (thiscall, two arguments: an unused value and the flag; ret 8): virtual slot 18. The flag 0x10 of the object at
   the id word17C is set when the flag is nonzero, cleared otherwise. */
void CSmallTempleRole::SetFlag10(int unused, bool on)
{
    (void)unused;
    game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[word17C];
    if (on)
        target->field14 |= 0x10;
    else
        target->field14 &= ~0x10;
}

/* 0x4257F0 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
bool CSmallTempleRole::ReturnTrue()
{
    return true;
}

/* 0x425800 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
bool CSmallTempleRole::ReturnTrue11()
{
    return true;
}

/* 0x4257A0 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
int CSmallTempleRole::ReturnZero13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x4257B0 (thiscall, one argument; ret 4): virtual slot 14, returns the word at +0x17C */
int CSmallTempleRole::Word17C(int unused)
{
    (void)unused;
    return word17C;
}

/* 0x4257C0 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CSmallTempleRole::NoOp17(int unused)
{
    (void)unused;
}

/* 0x425810 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CSmallTempleRole::NoOp23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook entries (thiscall, the stack cleanup of each original) */
CC_THISCALL int S4R_CSmallTempleRole_TypeId(game::roles::buildings::CSmallTempleRole *self)
{
    int result = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_Kind(game::roles::buildings::CSmallTempleRole *self)
{
    int result = self->Kind();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_Dump(game::roles::buildings::CSmallTempleRole *self, void *stream)
{
    self->Dump(stream);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL game::roles::IBuildingRole *S4R_CSmallTempleRole_ScalarDeleting(game::roles::buildings::CSmallTempleRole *self, unsigned flags)
{
    game::roles::IBuildingRole *result = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_SetEntry(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CSmallTempleRole_SetFlag10(game::roles::buildings::CSmallTempleRole *self, int unused, uint8_t on)
{
    self->SetFlag10(unused, on != 0);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_CSmallTempleRole_ReturnTrue(game::roles::buildings::CSmallTempleRole *self)
{
    bool result = self->ReturnTrue();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL uint8_t S4R_CSmallTempleRole_ReturnTrue11(game::roles::buildings::CSmallTempleRole *self)
{
    bool result = self->ReturnTrue11();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_ReturnZero13(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    int result = self->ReturnZero13(unused);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_Word17C(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    int result = self->Word17C(unused);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_NoOp17(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    self->NoOp17(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CSmallTempleRole_NoOp23(game::roles::buildings::CSmallTempleRole *self, int a, int b)
{
    self->NoOp23(a, b);
    __asm__ __volatile__("" ::: "memory");
}
