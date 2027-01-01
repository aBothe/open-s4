/* game/roles/piles/CAnyWherePileRole.cpp - CAnyWherePileRole (CAnyWherePileRole.hpp): 0x419460 (TypeId), 0x4194A0 (Dump), 0x419550 (slot 4),
   0x4193A0 and 0x4193B0 (slots 7 and 8), 0x4194D0 (slot 9, Attach), 0x419530 (slot 10), 0x419570 (slot 12), 0x419590 (slot 13),
   0x419430, 0x419440 and 0x419450 (slots 15 to 17), 0x4195B0 (slot 18), 0x419470 (the destructor, slot 19), 0x419320 (ConstructForLoad).
   The pile helpers 0x41A690, 0x41AA00, 0x41AA50 and 0x41B5E0 (CPileManager::KillPile) and the CPile::ChangeKind 0x41C050 are the original's. */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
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
#define PILE_TICKS_ANYWHERE   0x1F                        /* the RegisterForLogicUpdate argument of the any-where role */

/* the pile's virtual slots: 10 is ObjectBase::GetHealth (0x472A60, ret 0); slot 26 is DiscardEvents */
#define PILE_VT_GETBYTE21(p)  ((p)->CallGetHealth())
#define PILE_VT_SLOT26(p)     ((p)->DiscardEvents())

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

/* 0x419550 (slot 4): the base step is replaced by the lookup of the pile (the result is not used by the base's caller) */
void CAnyWherePileRole::Slot4(game::simulation::CPile *pile)
{
    Slot4Lookup(pile);
}

/* 0x4194D0 (thiscall, one argument: the pile; ret 4): the attach of an any-where role (slot 9). Returns the pile (the base's result). */
uint32_t CAnyWherePileRole::Attach(game::simulation::CPile *pile)
{
    PILE_VT_SLOT26(pile);                  /* the pile's slot 26; the result is not used */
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
    return IPileRole::Attach(pile);
}

/* 0x4193A0 (thiscall, one argument; ret 4): slot 7, no work */
void CAnyWherePileRole::Slot7(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x4193B0 (thiscall, one argument; ret 4): slot 8, no work */
void CAnyWherePileRole::Slot8(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x419530 (thiscall, one argument: the pile; ret 4): slot 10 */
void CAnyWherePileRole::Slot10(game::simulation::CPile *pile)
{
    pile->RequestProduction();
    pile->RegisterForLogicUpdate(PILE_TICKS_ANYWHERE);
}

/* 0x419570 (thiscall, two arguments: the pile, the value; ret 8): slot 12 */
void CAnyWherePileRole::Slot12(game::simulation::CPile *pile, int32_t value)
{
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), static_cast<uint32_t>(value));
}

/* 0x419590 (thiscall, two arguments: the pile, the value; ret 8): slot 13, returns false */
uint8_t CAnyWherePileRole::Slot13(game::simulation::CPile *pile, int32_t value)
{
    S4R_RemoveIfListed(pile, static_cast<uint32_t>(value));
    return 0;
}

/* 0x419430 (thiscall, two arguments; ret 8): slot 15, no work; returns 0 */
uint32_t CAnyWherePileRole::Slot15(game::simulation::CPile *pile, uint32_t id)
{
    (void)pile;
    (void)id;
    return 0;
}

/* 0x419440 (thiscall, one argument; ret 4): slot 16, no work */
void CAnyWherePileRole::Slot16(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x419450 (thiscall, one argument; ret 4): slot 17, no work */
void CAnyWherePileRole::Slot17(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x4195B0 (thiscall, two arguments; ret 8; returns a byte): slot 18. The pile's kind change; the low byte of the result is returned */
uint8_t CAnyWherePileRole::Slot18(game::simulation::CPile *pile, uint32_t value)
{
    return static_cast<uint8_t>(game::simulation::CPile::ChangeKind(pile, static_cast<int>(value)));
}

/* 0x4194A0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base's dump, then ' ' 1 ' ' */
void CAnyWherePileRole::Dump(io::stream::TextWriter &os)
{
    IPileRole::Dump(os);
    os << ' '; os << 1u; os << ' ';
}

/* 0x419320 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The base part (IPileRole::LoadBase,
   0x41BE40) runs first, then the version (an unsigned int, must be 1; else the invalid-map exception). */
CAnyWherePileRole *CAnyWherePileRole::ConstructForLoad(io::stream::TextReader &stream)
{
    LoadBase(stream);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    return this;
}

}
}
}

/* the hook thunks: each calls the class's body qualified, so the overrides of the derived classes do not run */

CC_THISCALL int S4R_CAnyWherePileRole_TypeId(game::roles::piles::CAnyWherePileRole *self)
{
    auto result = self->game::roles::piles::CAnyWherePileRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CAnyWherePileRole_Slot4Lookup(game::roles::piles::CAnyWherePileRole *self, game::simulation::ObjectBase *obj)
{
    auto result = self->game::roles::piles::CAnyWherePileRole::Slot4Lookup(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CAnyWherePileRole_Attach(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    auto result = self->game::roles::piles::CAnyWherePileRole::Attach(pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot10(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CAnyWherePileRole::Slot10(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot12(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int32_t value)
{
    self->game::roles::piles::CAnyWherePileRole::Slot12(pile, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CAnyWherePileRole_Slot13(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int32_t value)
{
    auto result = self->game::roles::piles::CAnyWherePileRole::Slot13(pile, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot15(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, uint32_t id)
{
    self->game::roles::piles::CAnyWherePileRole::Slot15(pile, id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot16(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CAnyWherePileRole::Slot16(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot17(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CAnyWherePileRole::Slot17(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_NoOpSlot7(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CAnyWherePileRole::Slot7(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_NoOpSlot8(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CAnyWherePileRole::Slot8(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CAnyWherePileRole_Slot18(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, uint32_t value)
{
    auto result = self->game::roles::piles::CAnyWherePileRole::Slot18(pile, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x419470 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The destructor body is the
   compiler's (no fields); bit 0 of the flags frees the block through the game's operator delete. */
CC_THISCALL game::roles::piles::CAnyWherePileRole *S4R_CAnyWherePileRole_ScalarDeleting(game::roles::piles::CAnyWherePileRole *self, uint8_t flags)
{
    self->game::roles::piles::CAnyWherePileRole::~CAnyWherePileRole();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL void S4R_CAnyWherePileRole_Dump(game::roles::piles::CAnyWherePileRole *self, void *stream)
{
    self->game::roles::piles::CAnyWherePileRole::Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CAnyWherePileRole *S4R_CAnyWherePileRole_ConstructForLoad(game::roles::piles::CAnyWherePileRole *self, void *stream)
{
    /* the object is constructed in place (the vptr is the compiler's), then the load runs on it */
    game::roles::piles::CAnyWherePileRole *result = new (self) game::roles::piles::CAnyWherePileRole();
    result->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
