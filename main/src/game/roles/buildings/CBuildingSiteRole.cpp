/* game/roles/buildings/CBuildingSiteRole.cpp - the building role of a construction site (CBuildingSiteRole.hpp).
   Rebuilt: the default constructor 0x42A800, the stream constructor 0x42A960, the destructor body 0x42A950, the scalar deleting
   destructor 0x42A930 (slot 2), and the slots 0, 10, 13, 14, 17, 19, 20, 23, 28 (see the header). The base constructors
   0x428D10 (default) and 0x428D70 (stream) are IBuildingRole's and are called by their original addresses. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/roles/RoleConstants.hpp"

/* game globals and originals */
#define SITE_VTABLE            ((void *)0x005C50E0)            /* the vptr of CBuildingSiteRole */
#define BASE_VTABLE            ((void *)0x005C4244)            /* the vptr of IBuildingRole */
#define SITE_TYPE_ID           GAME_VAR(int, 0x00628974)       /* the role type id returned by slot 0 */
#define ORIG_BASE_DEFAULT_CTOR ((void (CC_THISCALL *)(void *))0x00428D10)        /* IBuildingRole default ctor, no arguments */
#define ORIG_BASE_STREAM_CTOR  ((void (CC_THISCALL *)(void *, void *))0x00428D70) /* IBuildingRole stream ctor, one argument */
#define ORIG_FREE              ((void (CC_CDECL *)(void *))0x005AFEF6)  /* the block free of the scalar deleting destructor (cdecl) */
#define ORIG_THROW             ((void (CC_STDCALL *)(void *, const void *))0x005B0280) /* _CxxThrowException (stdcall) */
#define SITE_EXC_VTBL          ((const void *)0x005C1B88)      /* the exception object's vptr (only the vptr is stored) */
#define SITE_EXC_TI            ((const void *)0x0060C650)      /* the throw info of the bad version exception */

/* the istream reads of the stream constructor (MSVC6 operator>> overloads, the IAT slots of the game) */
#define SITE_READ_UINT(s, p)    ((void *(CC_THISCALL *)(void *, unsigned *))IAT_PTR(0x005C1584))((s), (p))    /* unsigned int& */
#define SITE_READ_INT(s, p)     ((void *(CC_THISCALL *)(void *, int *))IAT_PTR(0x005C1588))((s), (p))         /* int& */
#define SITE_READ_USHORT(s, p)  ((void *(CC_THISCALL *)(void *, unsigned short *))IAT_PTR(0x005C1580))((s), (p)) /* unsigned short& */
#define SITE_READ_SHORT(s, p)   ((void *(CC_THISCALL *)(void *, short *))IAT_PTR(0x005C151C))((s), (p))        /* short& (a byte) */
#define SITE_READ_BOOL(s, p)    ((void *(CC_THISCALL *)(void *, bool *))IAT_PTR(0x005C1554))((s), (p))         /* bool& */
#define SITE_READ_CHARS(s, p, n) ((void *(CC_THISCALL *)(void *, char *, int))IAT_PTR(0x005C1590))((s), (p), (n)) /* istream::read */
#define SITE_ATOF(p)            ((double (CC_CDECL *)(const char *))IAT_PTR(0x005C173C))(p)                     /* MSVCRT atof */

#define SITE_PILE_AMOUNT_SLOT  10     /* 0x28: the pile object's virtual slot: the amount the pile holds (no arguments) */

#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the exception of a bad version: an object with only its vptr, thrown with _CxxThrowException (the game's, as in CDecoObject) */
void __attribute__((noinline)) ThrowSiteVersion()
{
    struct {
        const void *vptr;
    } exc = {SITE_EXC_VTBL};
    ORIG_THROW(&exc, SITE_EXC_TI);
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

/* one byte field of the stream: read as a short and stored as its low byte (the original reads into a two byte local) */
void ReadByteField(void *stream, uint8_t *dst)
{
    short value = 0;
    SITE_READ_SHORT(stream, &value);
    *dst = (uint8_t)value;
}

/* one bool field of the stream */
void ReadBoolField(void *stream, uint8_t *dst)
{
    bool value = false;
    SITE_READ_BOOL(stream, &value);
    *dst = value ? 1 : 0;
}

/* the float of the stream: a text token. Leading spaces are skipped; the characters up to and including the next space are
   read into a 0xFF byte buffer and converted with atof. The original's catch(...) around the conversion (0x42AC27, it sets the
   float to 0) is not reproduced: the stream does not throw and atof does not throw. */
float ReadFloatToken(void *stream)
{
    char buf[0x100];
    for (int k = 0; k < 0xFF; k++)
        buf[k] = 0;
    /* skip the spaces: the loop ends at the first character that is not a space (0x20) */
    do {
        SITE_READ_CHARS(stream, &buf[0], 1);
    } while (buf[0] == ' ');
    bool flag = false;   /* set once the character read last is a space */
    int i = 0;
    for (;;) {
        i++;
        if (flag)
            break;
        /* bug of the original kept: there is no bound on i (0xFF bytes of buffer); a token of 0xFF or more characters, or a
           stream that ends inside the token, runs past the buffer (the read at end of stream does not change the buffer) */
        SITE_READ_CHARS(stream, &buf[i], 1);
        flag = (buf[i] == ' ');
    }
    return (float)SITE_ATOF(buf);
}

/* the amount a pile holds: its virtual slot 10 (no arguments, the result in eax) */
int PileAmount(uint16_t pileId)
{
    void *pile = ROLE_OBJECT_TABLE[pileId];
    return ((int (CC_THISCALL *)(void *))VFUNC(pile, SITE_PILE_AMOUNT_SLOT))(pile);
}

}

/* 0x42A800 (thiscall, no arguments; ret 0; returns the object): the default constructor. */
CBuildingSiteRole *CBuildingSiteRole::Construct()
{
    ORIG_BASE_DEFAULT_CTOR(this);
    vtable = SITE_VTABLE;
    field17C = 0;
    cell180 = -1;
    field184 = 0;
    field188 = 0;
    mode18C = 0;
    counter18D = 0;
    /* byte18E is not written here (as the original) */
    byte18F = 0;
    byte190 = 0;
    counter191 = 0;
    byte192 = 0;
    need7 = 0;
    delivered7 = 0;
    need32 = 0;
    delivered32 = 0;
    need14 = 0;
    delivered14 = 0;
    field19C = 0;
    field1A0 = 0;
    field1A4 = 0;
    field1A8 = 0;
    field1AC = 0;
    pile7 = 0;
    pile32 = 0;
    pile14 = 0;
    word1B6 = 0;
    flag1B8 = 0;
    flag1B9 = 0;
    flag1BA = 0;
    flag1BB = 0;
    flag1BC = 0;
    flag1BD = 0;
    field1C0 = 1;
    amount1C4 = 0.0f;
    return this;
}

/* 0x42A960 (thiscall, one argument: the stream; ret 4; returns the object): the stream constructor. The original's frame
   has an unwind action for the throw of a bad version (the base part is an IBuildingRole, nothing to destroy here). */
CBuildingSiteRole *CBuildingSiteRole::ConstructFromStream(void *stream)
{
    ORIG_BASE_STREAM_CTOR(this, stream);
    vtable = SITE_VTABLE;
    uint32_t version = 0;
    SITE_READ_UINT(stream, &version);
    if (version != 1)
        ThrowSiteVersion();
    SITE_READ_INT(stream, &field17C);
    SITE_READ_INT(stream, &cell180);
    SITE_READ_INT(stream, &field184);
    SITE_READ_INT(stream, &field188);
    ReadByteField(stream, &mode18C);
    ReadByteField(stream, &counter18D);
    ReadByteField(stream, &byte18E);
    ReadByteField(stream, &byte18F);
    ReadByteField(stream, &counter191);
    ReadByteField(stream, &byte192);
    ReadByteField(stream, &delivered7);
    ReadByteField(stream, &delivered32);
    ReadByteField(stream, &delivered14);
    SITE_READ_INT(stream, &field19C);
    SITE_READ_INT(stream, &field1A0);
    SITE_READ_INT(stream, &field1A4);
    SITE_READ_INT(stream, &field1A8);
    SITE_READ_INT(stream, &field1AC);
    SITE_READ_USHORT(stream, &pile7);
    SITE_READ_USHORT(stream, &pile32);
    SITE_READ_USHORT(stream, &pile14);
    SITE_READ_USHORT(stream, &word1B6);
    ReadBoolField(stream, &flag1B8);
    ReadBoolField(stream, &flag1B9);
    ReadBoolField(stream, &flag1BA);
    ReadBoolField(stream, &flag1BB);
    ReadBoolField(stream, &flag1BC);
    ReadBoolField(stream, &flag1BD);
    SITE_READ_INT(stream, &field1C0);
    amount1C4 = ReadFloatToken(stream);
    return this;
}

/* 0x42A950 (thiscall, no arguments; ret 0): the destructor body (the base vptr; the site has no members to destroy) */
void CBuildingSiteRole::Destruct()
{
    vtable = BASE_VTABLE;
}

/* 0x42A930 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2, the scalar deleting destructor */
CBuildingSiteRole *CBuildingSiteRole::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        ORIG_FREE(this);
    return this;
}

/* 0x42A900 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id */
int CBuildingSiteRole::TypeId()
{
    return SITE_TYPE_ID;
}

/* 0x42A910 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
bool CBuildingSiteRole::ReturnTrue()
{
    return true;
}

/* 0x42A8E0 (thiscall, one argument, unused; ret 4): virtual slot 20, the init of IBuildingRole, empty for the site */
void CBuildingSiteRole::Init(int unused)
{
    (void)unused;
}

/* 0x42A920 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CBuildingSiteRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x42A8F0 (thiscall, no arguments; ret 0): virtual slot 28, returns 0 */
int CBuildingSiteRole::ReturnZero()
{
    return 0;
}

/* 0x42C8E0 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CBuildingSiteRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x42C3A0 (thiscall, two arguments; ret 8): virtual slot 19, returns true */
bool CBuildingSiteRole::ReturnTrueSlot19(int a, int b)
{
    (void)a;
    (void)b;
    return true;
}

/* 0x42C8A0 (thiscall, one argument: the kind; ret 4): virtual slot 14. The kinds 7, 0xE and 0x20 give their pile ids (+0x1B0,
   +0x1B4, +0x1B2); other kinds give 0 */
uint16_t CBuildingSiteRole::PileIdOf(int kind)
{
    if (kind == 7)
        return pile7;
    if (kind == 0xE)
        return pile14;
    if (kind == 0x20)
        return pile32;
    return 0;
}

/* 0x42C7C0 (thiscall, one argument: the kind; ret 4): virtual slot 13. The amount still needed of a material: the need minus
   the delivered amount minus the amount of its pile (the pile's virtual slot 10). Zero when the need is zero; other kinds give 0 */
int CBuildingSiteRole::Stock(int kind)
{
    if (kind == 7) {
        if (need7 == 0)
            return 0;
        return (int)need7 - (int)delivered7 - PileAmount(pile7);
    }
    if (kind == 0xE) {
        if (need14 == 0)
            return 0;
        return (int)need14 - (int)delivered14 - PileAmount(pile14);
    }
    if (kind == 0x20) {
        if (need32 == 0)
            return 0;
        return (int)need32 - (int)delivered32 - PileAmount(pile32);
    }
    return 0;
}

}
}
}

/* the hook thunks (each ends in its own ret N: no tail jump) */

CC_THISCALL game::roles::buildings::CBuildingSiteRole *S4R_CBuildingSiteRole_Construct(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->Construct();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CBuildingSiteRole *S4R_CBuildingSiteRole_ConstructFromStream(game::roles::buildings::CBuildingSiteRole *self, void *stream)
{
    auto result = self->ConstructFromStream(stream);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_Destruct(game::roles::buildings::CBuildingSiteRole *self)
{
    self->Destruct();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CBuildingSiteRole *S4R_CBuildingSiteRole_ScalarDeleting(game::roles::buildings::CBuildingSiteRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBuildingSiteRole_TypeId(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CBuildingSiteRole_ReturnTrue(game::roles::buildings::CBuildingSiteRole *self)
{
    uint8_t result = self->ReturnTrue() ? 1 : 0;
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_Init(game::roles::buildings::CBuildingSiteRole *self, int unused)
{
    self->Init(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_NoOpSlot23(game::roles::buildings::CBuildingSiteRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CBuildingSiteRole_ReturnZero(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->ReturnZero();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_NoOpSlot17(game::roles::buildings::CBuildingSiteRole *self, int unused)
{
    self->NoOpSlot17(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBuildingSiteRole_ReturnTrueSlot19(game::roles::buildings::CBuildingSiteRole *self, int a, int b)
{
    uint8_t result = self->ReturnTrueSlot19(a, b) ? 1 : 0;
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint16_t S4R_CBuildingSiteRole_PileIdOf(game::roles::buildings::CBuildingSiteRole *self, int kind)
{
    auto result = self->PileIdOf(kind);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBuildingSiteRole_Stock(game::roles::buildings::CBuildingSiteRole *self, int kind)
{
    auto result = self->Stock(kind);
    ROLE_NO_TAIL_JUMP();
    return result;
}
