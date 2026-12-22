/* CMilitaryBuildingRole.cpp - CMilitaryBuildingRole (CMilitaryBuildingRole.hpp): 0x425390 (ScalarDeleting), 0x4253B0 (ReleaseBuffers),
   0x425380 (TypeId), 0x425370 (Kind), 0x432230 (SetEntry).
   0x431F90 (Dump, slot 1).
   0x433120 (Slot27).
   Not rebuilt yet (original code): 0x432CA0 (slot 5), 0x432270 (slot 6), the
   factory 0x424E52 (the allocation and the constructor's stores), and the slots shared with CCastleRole (3, 10, 11, 13, 14, 17,
   19, 20, 22, 23, 25, 29, 31 at 0x432C00, 0x432F80, 0x432FD0, 0x425340, 0x425350, 0x425360, 0x432790, 0x433340,
   0x434300, 0x4341C0, 0x433000, 0x433070, 0x434750). */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"

using game::simulation::ObjectFlags;

/* game globals and original functions */
#define MILITARY_TYPE_ID     GAME_VAR(int, 0x006291E4)              /* the role's type id (slot 0) */
#define MILITARY_KIND        0xA                                     /* the military building's kind number (slot 28) */

/* the building type table: 0x350-byte entries; the index is 83 * (the low nibble of +0x20) + the word at +0x0C */

namespace game {
namespace roles {
namespace buildings {

namespace {

}

/* 0x425390 (thiscall, one argument: the flags; ret 4) */
CMilitaryBuildingRole *CMilitaryBuildingRole::ScalarDeleting(unsigned flags)
{
    ReleaseBuffers();
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x4253B0 (thiscall, no arguments; ret 0) */
void CMilitaryBuildingRole::ReleaseBuffers()
{
    CALL_OPERATOR_DELETE(idsBegin);
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    CALL_OPERATOR_DELETE(buffer19C);
    buffer19C = nullptr;
    field1A0 = 0;
    field1A4 = 0;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x425380 (thiscall, no arguments; ret 0) */
int CMilitaryBuildingRole::TypeId()
{
    return MILITARY_TYPE_ID;
}

/* 0x425370 (thiscall, no arguments; ret 0) */
int CMilitaryBuildingRole::Kind()
{
    return MILITARY_KIND;
}

/* 0x431F90 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 3 ", the bytes +0x17C to +0x181, the words +0x182 and +0x184, the dword +0x188 (unsigned), the bool byte +0x190, the
   ints +0x194 and +0x18C, and the two 16-bit vectors (begin +0x19C with end +0x1A0; begin +0x1AC with end +0x1B0), each printed as
   its count (unsigned, (end - begin) / 2, 0 for a null begin) and its values. */
void CMilitaryBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(3) << (char)(' ');
    s << (char)(' ') << (int)count << (char)(' ');
    s << (char)(' ') << (int)field17D << (char)(' ');
    s << (char)(' ') << (int)field17E << (char)(' ');
    s << (char)(' ') << (int)field17F << (char)(' ');
    s << (char)(' ') << (int)field180 << (char)(' ');
    s << (char)(' ') << (int)field181 << (char)(' ');
    s << (char)(' ') << (unsigned short)field182 << (char)(' ');
    s << (char)(' ') << (unsigned short)field184 << (char)(' ');
    s << (char)(' ') << (unsigned)field188 << (char)(' ');
    s.OutBoolByte(field190) << (char)(' ');
    s << (char)(' ') << (int)field194 << (char)(' ');
    s << (char)(' ') << (int)field18C << (char)(' ');
    {
        int32_t n = buffer19C ? ((field1A0 - (int32_t)(uintptr_t)buffer19C) >> 1) : 0;
        s << (char)(' ') << (unsigned)n << (char)(' ');
        for (int32_t i = 0; i < n; i++)
            s << (char)(' ') << (unsigned short)((uint16_t *)buffer19C)[i] << (char)(' ');
    }
    {
        int32_t n = idsBegin ? (((int32_t)(uintptr_t)idsEnd - (int32_t)(uintptr_t)idsBegin) >> 1) : 0;
        s << (char)(' ') << (unsigned)n << (char)(' ');
        for (int32_t i = 0; i < n; i++)
            s << (char)(' ') << (unsigned short)idsBegin[i] << (char)(' ');
    }
}

/* 0x432F40 (thiscall, one argument: the building; ret 4): virtual slot 4, shared with CCastleRole. The base step 0x429E00 first;
   then, when ticks (+0x0A) is not 0 and field190 (+0x190) is set, the cycle byte (+0x167) becomes (cycle + 1) % field194 (+0x194)
   (signed 32-bit remainder, stored as its low byte, as the original's idiv and `mov [esi+0x167], dl`). */
void CMilitaryBuildingRole::BaseStep(game::simulation::CBuilding *building)
{
    IBuildingRole::BaseStep(building);
    if (ticks == 0 || field190 == 0)
        return;
    const int32_t next = static_cast<int32_t>(cycle) + 1;
    cycle = static_cast<uint8_t>(next % field194);
}

/* 0x432230 (thiscall, one argument: the object; ret 4) */
void CMilitaryBuildingRole::SetEntry(game::simulation::ObjectBase *obj)
{
    typeEntry = BuildingTypeEntryOf(obj);
}

/* 0x425340 (thiscall, one argument; ret 4; slot 13): returns 0. The argument is not read. */
int32_t CMilitaryBuildingRole::Slot13(int32_t unused)
{
    (void)unused;
    return 0;
}

/* 0x425350 (thiscall, one argument; ret 4; slot 14): returns 0. The argument is not read. */
int32_t CMilitaryBuildingRole::Slot14(int32_t unused)
{
    (void)unused;
    return 0;
}

/* 0x425360 (thiscall, one argument; ret 4; slot 17): does nothing. The argument is not read. */
void CMilitaryBuildingRole::Slot17(int32_t unused)
{
    (void)unused;
}

/* 0x433271 (thiscall, one argument, unused; ret 4): returns the byte at +0x180, zero-extended. The argument is not read. */
uint8_t CMilitaryBuildingRole::ReturnField180(int32_t unused)
{
    (void)unused;
    return field180;
}

/* 0x433120 (thiscall, one argument: the count; ret 4; slot 27). Returns the count clamped by 0x4297D0, or 0 when it is not positive.
   For a positive count, the object of ownerId (CObjectList) is checked: when it is of kind 8 and the flag 0x4000000 of
   its field14 is clear, and the byte at +0x21 is above the count, 0x432AE0 is called with the difference and the flag 0. */
int32_t CMilitaryBuildingRole::Slot27(int32_t size)
{
    const int32_t count = ((int32_t (CC_STDCALL *)(int32_t))0x004297D0)(size);
    if (count <= 0)
        return 0;
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ownerId];
    if (object != nullptr && static_cast<int>(object->kind) == 8 && object->HasNoFlag(ObjectFlags::OutOfAction)) {
        const int32_t difference = static_cast<int32_t>(object->health) - count;
        if (difference > 0)
            ((void (CC_THISCALL *)(void *, int32_t, int32_t))0x00432AE0)(this, difference, 0);
    }
    return count;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::buildings::CMilitaryBuildingRole *S4R_CMilitaryBuildingRole_ScalarDeleting(game::roles::buildings::CMilitaryBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ReleaseBuffers(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->ReleaseBuffers();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CMilitaryBuildingRole_TypeId(game::roles::buildings::CMilitaryBuildingRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMilitaryBuildingRole_Kind(game::roles::buildings::CMilitaryBuildingRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Dump(game::roles::buildings::CMilitaryBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_BaseStep(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::CBuilding *building)
{
    self->BaseStep(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMilitaryBuildingRole_SetEntry(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_Slot13(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused)
{
    auto result = self->Slot13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_Slot27(game::roles::buildings::CMilitaryBuildingRole *self, int32_t size)
{
    auto result = self->Slot27(size);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_Slot14(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused)
{
    auto result = self->Slot14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_Slot17(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused)
{
    self->Slot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CMilitaryBuildingRole_ReturnField180(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused)
{
    const int32_t result = self->ReturnField180(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
