/* CSmallTempleRole.cpp - CSmallTempleRole (CSmallTempleRole.hpp): 0x4257E0 (TypeId), 0x4257D0 (Kind), 0x4394D0 (Dump),
   0x425820 (ScalarDeleting), 0x439550 (SetEntry), 0x439C40 (SetFlag10), 0x4257F0, 0x425800, 0x4257A0, 0x4257B0,
   0x4257C0, 0x425810 (the constant, the field and the empty slots), 0x439970 (Slot5) and 0x439590 (Slot6).
   Not rebuilt: 0x439810, 0x4396B0, 0x439AB0 (see the header), the stream constructor 0x439440. */
#include "s4.h"
#include "msvc6_stream.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CSmallTempleRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/RoleConstants.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and the original functions still called (their stack cleanup as in the disassembly) */
#define SMALLTEMPLE_TYPE_ID    GAME_VAR(int, 0x006293DC)   /* the role's type id (slot 0) */
#define SMALLTEMPLE_KIND       0x10                         /* the small temple's kind number (slot 28) */


#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/CPile.hpp"

/* the dump (the MSVC6 operator<< overloads, the IAT addresses as in IBuildingRole.cpp) */

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the building-type entry of an object: index Y = 83 * kind + word0C (kind = the byte at +0x20 and 0xF), entry = table + 848 * Y */
uint8_t *SmallTempleEntryFor(game::simulation::ObjectBase *obj)
{
    unsigned kind = obj->byte20 & 0xF;
    unsigned y = 83 * kind + obj->type;
    return BuildingTypeEntry(y);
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
void CSmallTempleRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (uint16_t)(word17C) << (char)(' ');
    s << (char)(' ') << (unsigned)(dword180) << (char)(' ');
}

/* 0x425820 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *CSmallTempleRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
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
    game::simulation::ObjectBase *target = CObjectList::Instance()[word17C];
    if (on)
        target->AddFlag(ObjectFlags::Marked);
    else
        target->RemoveFlag(ObjectFlags::Marked);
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

namespace {

/* a dword of a building type record at any alignment */
uint32_t ReadDwordAt(const uint8_t *p)
{
    uint32_t v;
    __builtin_memcpy(&v, p, 4);
    return v;
}

}

/* 0x439970 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5 (see the header) */
void CSmallTempleRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
{
    RunBaseStep(obj);                                   /* virtual slot 4 on the object */
    uint8_t *block = reinterpret_cast<uint8_t *>(out);
    StoreBuildingImage(obj, out, obj->type);            /* 0x586370: the kind is the object's tribe nibble, the job its word +0x0C */
    const uint32_t owner = obj->OwnerPlayer();
    StorePlayerColour(block, owner);                    /* the colour of the owner at +0x2CB */
    StoreLevelImage(resources::CGfxManager::Current(), *this, out); /* 0x586770 when the level is set */
    StoreBaseImages(out, owner);                        /* 0x429930 */
    if (byte1D == 1)
        StoreTargetImage(block + 0xC8);
    game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(CObjectList::Instance()[word17C]);
    if (pile->byte49 == 1)
        pile->WriteImageRecord(reinterpret_cast<int32_t *>(block + 0x218)); /* 0x41A2A0 */
}

/* 0x439590 (thiscall, one argument: the object; ret 4): virtual slot 6 (see the header) */
void CSmallTempleRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                            /* 0x42A160 */
    dword180 = 0;
    active = 1;
    word17C = 0;
    const int width = GAME_VAR(int32_t, 0x006829A8);
    const int count = static_cast<int8_t>(entry[0x39]);
    for (int i = 0; i < count; ++i) {
        const uint8_t *row = entry + 0x10 * i;          /* the record i of the entry's table */
        /* the cell of the object: the remainder is x, the quotient is y (the original takes both from one idiv each) */
        const int cell = static_cast<int32_t>(obj->CellIndex());
        const int x = cell % width;
        const int y = cell / width;
        /* 0x41B1D0: CPileManager::Create (x, y, kind, 0, role, byte 4A, byte 49, word 4C, word 4E); the kind, byte 4A and byte
           49 are read as bytes, the role as a sign-extended byte, the two words as the low words of the dwords +0x44 and +0x48 */
        const uint32_t pile = static_cast<uint32_t>(game::simulation::CPileManager::Instance()->Create(
            x + static_cast<int8_t>(row[0x3c]), y + static_cast<int8_t>(row[0x3d]),
            row[0x3e], 0, static_cast<unsigned>(static_cast<int8_t>(row[0x3f])),
            row[0x40], row[0x41],
            static_cast<uint16_t>(ReadDwordAt(row + 0x44)), static_cast<uint16_t>(ReadDwordAt(row + 0x48))));
        GivePileToOwner(CObjectList::Instance()[pile], obj->id);   /* 0x41A400 */
        if (row[0x41] == 1) {
            game::simulation::ObjectBase *created = CObjectList::Instance()[pile];
            created->flags = static_cast<decltype(created->flags)>(static_cast<uint32_t>(created->flags) & 0xFFFFFEFFu);
        }
        if (static_cast<int8_t>(row[0x3f]) == 1)
            word17C = static_cast<uint16_t>(pile);
    }
    /* virtual slot 30 on this (the object as the argument, 0x429520 for this class: its answer is not used) */
    ((bool (CC_THISCALL *)(void *, void *))VFUNC(this, 30))(this, obj);
    if ((static_cast<uint32_t>(obj->flags) & 0x200u) != 0)
        ((void (CC_THISCALL *)(void *, void *, uint32_t))VFUNC(this, 22))(this, obj, 0);
}

}
}
}

/* the hook entries (thiscall, the stack cleanup of each original) */
CC_THISCALL int S4R_CSmallTempleRole_TypeId(game::roles::buildings::CSmallTempleRole *self)
{
    int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_Kind(game::roles::buildings::CSmallTempleRole *self)
{
    int result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_Dump(game::roles::buildings::CSmallTempleRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_CSmallTempleRole_ScalarDeleting(game::roles::buildings::CSmallTempleRole *self, unsigned flags)
{
    game::roles::IBuildingRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_SetEntry(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSmallTempleRole_SetFlag10(game::roles::buildings::CSmallTempleRole *self, int unused, uint8_t on)
{
    self->SetFlag10(unused, on != 0);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CSmallTempleRole_ReturnTrue(game::roles::buildings::CSmallTempleRole *self)
{
    bool result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSmallTempleRole_ReturnTrue11(game::roles::buildings::CSmallTempleRole *self)
{
    bool result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_ReturnZero13(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    int result = self->ReturnZero13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_Word17C(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    int result = self->Word17C(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_NoOp17(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    self->NoOp17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSmallTempleRole_NoOp23(game::roles::buildings::CSmallTempleRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSmallTempleRole_Slot5(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSmallTempleRole_Slot6(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}
