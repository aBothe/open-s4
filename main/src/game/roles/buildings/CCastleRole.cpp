/* CCastleRole.cpp - CCastleRole (CCastleRole.hpp): 0x425870 (ScalarDeleting), 0x425890 (ReleaseBuffers), 0x425860 (TypeId),
   0x425850 (Kind), 0x42D9C0 (SetEntry), 0x42DA00 (Slot6), 0x42DA80 (Slot27).
   Not rebuilt yet (original code): the dump 0x42D9B0 (slot 1), slot 5 0x42DA30 (it calls the gfx engine 0x586370 and the military
   slot 5 0x432CA0, and writes into its argument), the factory 0x424FB9 (the allocation and the constructor's stores).
   Original functions still called: 0x432270 (the military slot 6, by Slot6), 0x433120 (the military slot 27, by Slot27). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CCastleRole.hpp"
#include "game/ObjectBase.hpp"

/* game globals and original functions */
#define CASTLE_TYPE_ID       GAME_VAR(int, 0x00628A1C)              /* the role's type id (slot 0) */
#define CASTLE_KIND          0xF                                     /* the castle's kind number (slot 28) */
#define CASTLE_VTABLE        ((void *)0x005C4244)                    /* the vptr that the destructor body stores (IBuildingRole) */
#define CASTLE_FREE          ((void (CC_CDECL *)(void *))0x005AFEF6) /* the block free (cdecl, one argument) */
#define CASTLE_MILITARY_SLOT6  0x00432270                            /* CMilitaryBuildingRole slot 6 (thiscall, one argument; ret 4) */
#define CASTLE_MILITARY_SLOT27 0x00433120                            /* CMilitaryBuildingRole slot 27 (thiscall, one argument; ret 4) */
#define CASTLE_PERCENT_FULL  100                                     /* the value Slot6 writes to the four percent bytes */

/* the building type table: 0x350-byte entries; the index is 83 * (the low nibble of +0x20) + the word at +0x0C */
#define BUILDING_TYPE_TABLE  reinterpret_cast<char *>(static_cast<uintptr_t>(0x0068CFB0))
#define BUILDING_TYPE_ENTRY_SIZE 0x350
#define BUILDING_TYPE_KIND_STEP  83

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the table entry of an object's type (the arithmetic of the original at 0x42D9C0) */
void *TypeEntryOf(game::simulation::ObjectBase *obj)
{
    uint32_t kind = obj->byte20 & 0xF;
    uint32_t index = kind * BUILDING_TYPE_KIND_STEP + obj->word0C;
    return BUILDING_TYPE_TABLE + index * BUILDING_TYPE_ENTRY_SIZE;
}

}

/* 0x425870 (thiscall, one argument: the flags; ret 4) */
CCastleRole *CCastleRole::ScalarDeleting(unsigned flags)
{
    ReleaseBuffers();
    if (flags & 1)
        CASTLE_FREE(this);
    return this;
}

/* 0x425890 (thiscall, no arguments; ret 0) */
void CCastleRole::ReleaseBuffers()
{
    CASTLE_FREE(buffer1AC);
    buffer1AC = nullptr;
    field1B0 = 0;
    field1B4 = 0;
    CASTLE_FREE(buffer19C);
    buffer19C = nullptr;
    field1A0 = 0;
    field1A4 = 0;
    vtable = CASTLE_VTABLE;
}

/* 0x425860 (thiscall, no arguments; ret 0) */
int CCastleRole::TypeId()
{
    return CASTLE_TYPE_ID;
}

/* 0x425850 (thiscall, no arguments; ret 0) */
int CCastleRole::Kind()
{
    return CASTLE_KIND;
}

/* 0x42D9C0 (thiscall, one argument: the object; ret 4) */
void CCastleRole::SetEntry(game::simulation::ObjectBase *obj)
{
    typeEntry = TypeEntryOf(obj);
}

/* 0x42DA00 (thiscall, one argument: the object; ret 4) */
void CCastleRole::Slot6(game::simulation::ObjectBase *obj)
{
    /* the military role's slot 6 runs first (the original calls it with this in ECX) */
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))CASTLE_MILITARY_SLOT6)(this, obj);
    percent1B9 = CASTLE_PERCENT_FULL;
    percent1BB = CASTLE_PERCENT_FULL;
    percent1BD = CASTLE_PERCENT_FULL;
    percent1BF = CASTLE_PERCENT_FULL;
}

/* 0x42DA80 (thiscall, one argument: n; ret 4; returns the military role's slot 27) */
int CCastleRole::Slot27(int n)
{
    int result = ((int (CC_THISCALL *)(void *, int))CASTLE_MILITARY_SLOT27)(this, n);
    __asm__ __volatile__("" ::: "memory");   /* no tail jump: the thunk must end in its own ret 4 */
    return result;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL game::roles::buildings::CCastleRole *S4R_CCastleRole_ScalarDeleting(game::roles::buildings::CCastleRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCastleRole_ReleaseBuffers(game::roles::buildings::CCastleRole *self)
{
    self->ReleaseBuffers();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CCastleRole_TypeId(game::roles::buildings::CCastleRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CCastleRole_Kind(game::roles::buildings::CCastleRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CCastleRole_SetEntry(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCastleRole_Slot6(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CCastleRole_Slot27(game::roles::buildings::CCastleRole *self, int n)
{
    auto result = self->Slot27(n);
    ROLE_NO_TAIL_JUMP();
    return result;
}
