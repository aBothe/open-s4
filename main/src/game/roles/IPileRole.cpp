/* IPileRole.cpp - IPileRole (IPileRole.hpp): 0x41BF50 (slot 2), 0x41BF80 (slot 3), 0x4193E0 (slot 4), 0x41BEF0 (slot 5), 0x41BF20
   (slot 6), 0x41BFB0 (slot 9, Attach), 0x41C020 (slot 14), 0x41BFE0 (slot 15), 0x419400 (slot 18), 0x419410 (slot 19, the destructor),
   0x41BE90 (slot 1, Dump), 0x41BE40 (LoadBase) and the no-op slots 7, 8, 10, 11, 12, 13, 16, 17 (0x4193A0, 0x4193B0 in the classes). */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CPile.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::ObjectFlags;

namespace game {
namespace roles {

/* 0x41BE90 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The shared stamp (0x408740) is called by address,
   as this object is not an ObjectBase in the compiler's view; then ' ' 1 ' ', then ' ' and the word at +0x04 as an unsigned short, ' '. */
void IPileRole::Dump(io::stream::TextWriter &os)
{
    S4R_ObjectBase_WriteStamp(reinterpret_cast<game::simulation::ObjectBase *>(this), &os); /* 0x408740: the stamp */
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << savedWord; os << ' ';
}

/* 0x41BF50 (virtual slot 2; thiscall, two stack arguments; ret 8): the family base. The role is not read; with the pile not listed
   (field14 bit 0x40 clear) and flag50 set, the pile goes to the cell list with the value and cell 0. */
void IPileRole::Slot2(game::simulation::CPile *pile, uint32_t value)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList) && pile->flag50 != 0)
        game::map::AddToCellList(pile, value, 0);
}

/* 0x41BF80 (virtual slot 3; thiscall, two stack arguments; ret 8): a listed pile with no amount left (amountByte - claimedItemCount <= 0)
   leaves its cell list with the value and cell 0. The amounts are signed in the original (sub, then test, jg). */
void IPileRole::Slot3(game::simulation::CPile *pile, uint32_t value)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList))
        return;
    const int32_t left = static_cast<int32_t>(pile->amountByte) - static_cast<int32_t>(pile->claimedItemCount);
    if (left > 0)
        return;
    game::map::RemoveFromCellList(pile, value, 0);
}

/* 0x4193E0 (virtual slot 4; thiscall, one argument; ret 4): the base step of the pile roles; no work */
void IPileRole::Slot4(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x41BEF0 (virtual slot 5; thiscall, one stack argument; ret 4): the same test as slot 3, then the remove with 0, 0 */
void IPileRole::Slot5(game::simulation::CPile *pile)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList))
        return;
    const int32_t left = static_cast<int32_t>(pile->amountByte) - static_cast<int32_t>(pile->claimedItemCount);
    if (left > 0)
        return;
    game::map::RemoveFromCellList(pile, 0, 0);
}

/* 0x41BF20 (virtual slot 6; thiscall, one stack argument; ret 4): the same guard as slot 2 (not listed, flag50 set), then the add with 0, 0 */
void IPileRole::Slot6(game::simulation::CPile *pile)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList) && pile->flag50 != 0)
        game::map::AddToCellList(pile, 0, 0);
}

/* 0x4193A0 (virtual slot 7; thiscall, one argument; ret 4): no work */
void IPileRole::Slot7(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x4193B0 (virtual slot 8; thiscall, one argument; ret 4): no work */
void IPileRole::Slot8(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x41BFB0 (virtual slot 9; thiscall, one argument: the pile; ret 4): the attach; no work. The original returns the pile in eax. */
uint32_t IPileRole::Attach(game::simulation::CPile *pile)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pile));
}

/* 0x4193F0 (virtual slot 10; thiscall, one argument; ret 4): no work */
void IPileRole::Slot10(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x4193C0 (virtual slot 11; thiscall, two arguments; ret 8): no work */
void IPileRole::Slot11(game::simulation::CPile *pile, int32_t *counter)
{
    (void)pile;
    (void)counter;
}

/* 0x41BFC0 (virtual slot 12; thiscall, two arguments; ret 8): no work */
void IPileRole::Slot12(game::simulation::CPile *pile, int32_t value)
{
    (void)pile;
    (void)value;
}

/* 0x41BFD0 (virtual slot 13; thiscall, two arguments; ret 8): returns 0 (al) */
uint8_t IPileRole::Slot13(game::simulation::CPile *pile, int32_t value)
{
    (void)pile;
    (void)value;
    return 0;
}

/* 0x41C020 (virtual slot 14; thiscall, three stack arguments; ret 0xC): a listed pile leaves cell cellA and enters cellB, both with -1 */
void IPileRole::Slot14(game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList))
        return;
    game::map::RemoveFromCellList(pile, 0xFFFFFFFFu, cellA);
    game::map::AddToCellList(pile, 0xFFFFFFFFu, cellB);
}

/* 0x41BFE0 (virtual slot 15; thiscall, two stack arguments; ret 8): the pile leaves its cell list (RemoveIfListed with cell 0), then
   0x41A320 runs with 3 (its eax is the result, passed through). */
uint32_t IPileRole::Slot15(game::simulation::CPile *pile, uint32_t id)
{
    (void)id;
    game::map::RemoveIfListed(pile, 0);
    return S4R_CPile_ReplaceRole41A320(pile, 3);
}

/* 0x41C000 (virtual slot 16; thiscall, one argument; ret 4): no work */
void IPileRole::Slot16(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x41C010 (virtual slot 17; thiscall, one argument; ret 4): no work */
void IPileRole::Slot17(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x419400 (virtual slot 18; thiscall, two arguments; ret 8): returns 0 (al); the arguments are not read */
uint8_t IPileRole::Slot18(game::simulation::CPile *pile, uint32_t value)
{
    (void)pile;
    (void)value;
    return 0;
}

/* 0x41BE40 (thiscall, one argument: the stream; ret 4; returns this): the base part of the load. The version (an unsigned int, must be
   1; else the invalid-map exception), then the word at +0x04 as an unsigned short. */
IPileRole *IPileRole::LoadBase(io::stream::TextReader &stream)
{
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (&savedWord);
    return this;
}

}
}

/* the hook thunks: each calls the base body qualified, so the overrides of the derived roles do not run */

CC_THISCALL void S4R_IPileRole_BaseStep(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::IPileRole::Slot4(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_IPileRole_Attach(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    const uint32_t result = self->game::roles::IPileRole::Attach(pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_IPileRole_Slot18Query(game::roles::IPileRole *self, void *pile, void *value)
{
    const uint8_t result = self->game::roles::IPileRole::Slot18(static_cast<game::simulation::CPile *>(pile), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(value)));
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x419410 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor of the base. The destructor body is
   empty; bit 0 of the flags frees the block through the game's operator delete. */
CC_THISCALL game::roles::IPileRole *S4R_IPileRole_ScalarDeleting(game::roles::IPileRole *self, uint8_t flags)
{
    using Base = game::roles::IPileRole;
    self->Base::~Base();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL void S4R_IPileRole_Dump(game::roles::IPileRole *self, void *stream)
{
    self->game::roles::IPileRole::Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IPileRole *S4R_IPileRole_LoadBase(game::roles::IPileRole *self, void *stream)
{
    game::roles::IPileRole *result = self->LoadBase(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_IPileRole_NoOpSlot10(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::IPileRole::Slot10(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_NoOpSlot16(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::IPileRole::Slot16(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_NoOpSlot17(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::IPileRole::Slot17(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_NoOpSlot12(game::roles::IPileRole *self, game::simulation::CPile *pile, int32_t value)
{
    self->game::roles::IPileRole::Slot12(pile, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_NoOpSlot11(game::roles::IPileRole *self, game::simulation::CPile *pile, int32_t *counter)
{
    self->game::roles::IPileRole::Slot11(pile, counter);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_IPileRole_Slot13Query(game::roles::IPileRole *self, game::simulation::CPile *pile, int32_t value)
{
    const uint8_t result = self->game::roles::IPileRole::Slot13(pile, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_IPileRole_Slot15(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t id)
{
    const uint32_t result = self->game::roles::IPileRole::Slot15(pile, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_IPileRole_FamilyListStep(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t value)
{
    self->game::roles::IPileRole::Slot2(pile, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_ListWhenFlagged(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::IPileRole::Slot6(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_UnlistWhenEmpty(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::IPileRole::Slot5(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_RemoveWhenEmpty(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t value)
{
    self->game::roles::IPileRole::Slot3(pile, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_ReseatInCellList(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB)
{
    self->game::roles::IPileRole::Slot14(pile, cellA, cellB);
    S4R_NO_TAIL_JUMP();
}
