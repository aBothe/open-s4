/* game/roles/piles/CAnyWherePileRole.cpp - CAnyWherePileRole (CAnyWherePileRole.hpp): 0x419460 (TypeId), 0x419550 (slot 4),
   0x4194D0 (slot 9, Attach), 0x419530 (slot 10), 0x419570 (slot 12), 0x419590 (slot 13), 0x419430 / 0x419440 / 0x419450
   (slots 15 to 17), 0x4195B0 (slot 18), 0x419470 (slot 19, the scalar deleting destructor).
   0x4194A0 (slot 1, Dump: IPileRole::Dump, then ' ' 1 ' ').
   The load constructor (0x419320, ConstructForLoad) is rebuilt too.
   The pile helpers 0x41A690, 0x41AA00, 0x41AA50 and the trade role's 0x41C050 are the original's. */
#include "s4.h"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/piles/CAnyWherePileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/simulation/CPileManager.hpp"

using game::simulation::ObjectFlags;

/* the game's values and original functions still called (their stack cleanup as in the disassembly) */
#define PILEROLE_DELETE_FLAG 0x01                        /* bit 0 of the scalar deleting destructor: free the block */
#define PILE_TICKS_ANYWHERE   0x1F                        /* the RegisterForLogicUpdate argument of the any-where role */


/* the pile's virtual slots: 10 is ObjectBase::GetHealth (0x472A60, ret 0); slot 26 (vtable offset 0x68) is not named yet */
#define PILE_VT_GETBYTE21(p)  ((p)->CallGetHealth())
#define PILE_VT_SLOT26(p)     ((void (CC_THISCALL *)(void *))VFUNC(p, 26))(p)

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace piles {

/* 0x419460 (thiscall, no arguments; ret 0) */
int CAnyWherePileRole::TypeId()
{
    return CAnyWherePileRole::GlobalTypeId();
}

/* 0x419550 (thiscall, one argument: the object, read from the stack; ret 4): CPileManager::KillPile of the object's id (+0x08) */
uint32_t CAnyWherePileRole::Slot4Lookup(game::simulation::ObjectBase *obj)
{
    return game::simulation::CPileManager::Instance()->KillPile(obj->id);
}

/* 0x4194D0 (thiscall, one argument: the pile; ret 4): the attach of an any-where role (slot 9) */
void CAnyWherePileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);                /* 0x41BFB0, the interface attach */
    PILE_VT_SLOT26(pile);                   /* the pile's slot 26; the result is not used */
    pile->AddFlag(ObjectFlags::Visible);                 /* or dh, 1: bit 8 of the pile's dword at +0x14 */
    pile->roleType = game::simulation::PileRoleType::AnyWhere;                     /* +0x48 of the pile: the role type of an any-where pile */
    pile->flag50 = 1;
    if (PILE_VT_GETBYTE21(pile) != 0) {
        S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
        pile->RegisterForLogicUpdate(PILE_TICKS_ANYWHERE);
    } else {
        /* KillPile of this role's word at +0x04 (the result is not used) */
        game::simulation::CPileManager::Instance()->KillPile(savedWord);
    }
}

/* 0x419530 (thiscall, one argument: the pile; ret 4): virtual slot 10 */
void CAnyWherePileRole::Slot10(game::simulation::CPile *pile)
{
    pile->RequestProduction();
    pile->RegisterForLogicUpdate(PILE_TICKS_ANYWHERE);
}

/* 0x419570 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 12 */
void CAnyWherePileRole::Slot12(game::simulation::CPile *pile, int value)
{
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), static_cast<uint32_t>(value));
}

/* 0x419590 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 13, returns false */
uint8_t CAnyWherePileRole::Slot13(game::simulation::CPile *pile, int value)
{
    S4R_RemoveIfListed(pile, static_cast<uint32_t>(value));
    return 0;
}

/* 0x419430 (thiscall, two arguments; ret 8): virtual slot 15, no work */
void CAnyWherePileRole::Slot15(void *a, void *b)
{
    (void)a;
    (void)b;
}

/* 0x419440 (thiscall, one argument; ret 4): virtual slot 16, no work */
void CAnyWherePileRole::Slot16(void *a)
{
    (void)a;
}

/* 0x419450 (thiscall, one argument; ret 4): virtual slot 17, no work */
void CAnyWherePileRole::Slot17(void *a)
{
    (void)a;
}

/* 0x4193A0 (thiscall, one argument, unused; ret 4): virtual slot 7. No work */
void CAnyWherePileRole::NoOpSlot7(void *a)
{
    (void)a;
}

/* 0x4193B0 (thiscall, one argument, unused; ret 4): virtual slot 8. No work */
void CAnyWherePileRole::NoOpSlot8(void *a)
{
    (void)a;
}

/* 0x4195B0 (thiscall, two arguments; ret 8): virtual slot 18, forwards to 0x41C050 */
uint32_t CAnyWherePileRole::Slot18(void *a, void *b)
{
    return game::simulation::CPile::ChangeKind(static_cast<game::simulation::CPile *>(a), static_cast<int>(reinterpret_cast<uintptr_t>(b)));
}

/* 0x419470 (thiscall, one argument: the flags; ret 4): virtual slot 19, the scalar deleting destructor. The vtable is the
   interface's (as the base constructor 0x419490 stores it), then the block is freed with bit 0 of the flags. */
CAnyWherePileRole *CAnyWherePileRole::ScalarDeleting(uint8_t flags)
{
    *reinterpret_cast<uintptr_t *>(this) = IPileRole::kVtable;
    if ((flags & PILEROLE_DELETE_FLAG) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x4194A0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base's dump, then ' ' 1 ' ' */
void CAnyWherePileRole::Dump(msvc6::OStream &os)
{
    IPileRole::Dump(os);
    os << ' '; os << 1u; os << ' ';
}

}
}
}

CC_THISCALL int S4R_CAnyWherePileRole_TypeId(game::roles::piles::CAnyWherePileRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CAnyWherePileRole_Slot4Lookup(game::roles::piles::CAnyWherePileRole *self, game::simulation::ObjectBase *obj)
{
    auto result = self->Slot4Lookup(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnyWherePileRole_Attach(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot10(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->Slot10(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot12(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int value)
{
    self->Slot12(pile, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CAnyWherePileRole_Slot13(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int value)
{
    auto result = self->Slot13(pile, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot15(game::roles::piles::CAnyWherePileRole *self, void *a, void *b)
{
    self->Slot15(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot16(game::roles::piles::CAnyWherePileRole *self, void *a)
{
    self->Slot16(a);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot17(game::roles::piles::CAnyWherePileRole *self, void *a)
{
    self->Slot17(a);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_NoOpSlot7(game::roles::piles::CAnyWherePileRole *self, void *a)
{
    self->NoOpSlot7(a);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_NoOpSlot8(game::roles::piles::CAnyWherePileRole *self, void *a)
{
    self->NoOpSlot8(a);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CAnyWherePileRole_Slot18(game::roles::piles::CAnyWherePileRole *self, void *a, void *b)
{
    auto result = self->Slot18(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::piles::CAnyWherePileRole *S4R_CAnyWherePileRole_ScalarDeleting(game::roles::piles::CAnyWherePileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnyWherePileRole_Dump(game::roles::piles::CAnyWherePileRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x419320 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The base part (IPileRole::LoadBase,
   0x41BE40) runs first; its unwind action is IPileRole::SetVtableOnly (0x4193D0), run when a throw passes the rest of the body. */
game::roles::piles::CAnyWherePileRole *game::roles::piles::CAnyWherePileRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadBase(stream);

    msvc6::UnwindGuard onThrow([this] { IPileRole::SetVtableOnly(); });
    *reinterpret_cast<uintptr_t *>(this) = kVtable;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    onThrow.Dismiss();
    return this;
}

game::roles::piles::CAnyWherePileRole *CC_THISCALL S4R_CAnyWherePileRole_ConstructForLoad(game::roles::piles::CAnyWherePileRole *self, void *stream)
{
    game::roles::piles::CAnyWherePileRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
