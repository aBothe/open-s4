/* IPileRole.cpp - IPileRole (IPileRole.hpp): 0x41BF50 (slot 2), 0x4193E0 (slot 4), 0x41BEF0 (slot 5), 0x41BF20 (slot 6),
   0x41BFB0 (slot 9), 0x419400 (slot 18), 0x419410 (slot 19) */
#include "s4.h"
#include "StoreVtable.hpp"
#include "msvc6_stream.h"
#include "game/EntityConstants.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CPile.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::ObjectFlags;

/* original function still called (its stack cleanup as in the disassembly) */

/* flag bit of the scalar deleting destructor: free the block */
#define PILEROLE_DELETE_FLAG 0x01
/* bit of field14 (ObjectBase): the object is in a cell list (CellObjectList.hpp) */

namespace game {
namespace roles {

/* 0x4193E0 (thiscall, one argument; ret 4): the base step of the normal pile roles (slot 4); no work */
void IPileRole::BaseStep(void *arg)
{
    (void)arg;
}

/* 0x41BFB0 (thiscall, one argument: the pile; ret 4): the attach (slot 9); no work */
void IPileRole::Attach(game::simulation::CPile *pile)
{
    (void)pile;
}

/* 0x419400 (thiscall, two arguments; ret 8): slot 18, returns false */
uint8_t IPileRole::Slot18Query(void *a, void *b)
{
    (void)a;
    (void)b;
    return 0;
}

/* 0x419410 (thiscall, one argument: the flags; ret 4): slot 19, the scalar deleting destructor. The vtable is stored
   first, as in the original; the block is freed only with bit 0 of the flags. */
IPileRole *IPileRole::ScalarDeleting(uint8_t flags)
{
    *reinterpret_cast<uintptr_t *>(this) = kVtable;
    if ((flags & PILEROLE_DELETE_FLAG) != 0)
        CALL_OPERATOR_DELETE(this);
    /* no tail jump: the thunk keeps its own ret 4 (the original returns the object in eax) */
    S4R_NO_TAIL_JUMP();
    return this;
}

/* 0x41BF50 (virtual slot 2; thiscall, two stack arguments; ret 8): the family base. The role is not read; with the pile not
   listed (field14 bit 0x40 clear) and flag50 set, the pile goes to the cell list with the ignored value and cell 0. */
void IPileRole::FamilyListStep(game::simulation::CPile *pile, uint32_t ignored)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList) && pile->flag50 != 0)
        game::map::AddToCellList(pile, ignored, 0);
}

/* 0x41BF20 (virtual slot 6; thiscall, one stack argument; ret 4): the same guard as slot 2, then the add with 0, 0 */
void IPileRole::ListWhenFlagged(game::simulation::CPile *pile)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList) && pile->flag50 != 0)
        game::map::AddToCellList(pile, 0, 0);
}

/* 0x41BEF0 (virtual slot 5; thiscall, one stack argument; ret 4): a listed pile with no amount left (amountByte - claimedItemCount <= 0)
   leaves its cell list (RemoveFromCellList with 0, 0). The amounts are signed in the original (sub, then test, jg). */
void IPileRole::UnlistWhenEmpty(game::simulation::CPile *pile)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList))
        return;
    const int32_t left = static_cast<int32_t>(pile->amountByte) - static_cast<int32_t>(pile->claimedItemCount);
    if (left > 0)
        return;
    game::map::RemoveFromCellList(pile, 0, 0);
}

/* 0x41BF80 (virtual slot 3; thiscall, two stack arguments; ret 8): the same test as slot 5, then the remove with the ignored value and cell 0 */
void IPileRole::RemoveWhenEmpty(game::simulation::CPile *pile, uint32_t ignored)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList))
        return;
    const int32_t left = static_cast<int32_t>(pile->amountByte) - static_cast<int32_t>(pile->claimedItemCount);
    if (left > 0)
        return;
    game::map::RemoveFromCellList(pile, ignored, 0);
}

/* 0x41BFE0 (virtual slot 15; thiscall, two stack arguments; ret 8): the pile leaves its cell list (RemoveIfListed with cell 0),
   then 0x41A320 runs with 3 (rebuilt as S4R_CPile_ReplaceRole41A320; its eax is the result, passed through). */
uint32_t IPileRole::Slot15(game::simulation::CPile *pile, uint32_t unused)
{
    (void)unused;
    game::map::RemoveIfListed(pile, 0);
    return S4R_CPile_ReplaceRole41A320(pile, 3);
}

/* 0x41C020 (virtual slot 14; thiscall, three stack arguments; ret 0xC): a listed pile leaves cell cellA and enters cellB, both with -1 */
void IPileRole::ReseatInCellList(game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB)
{
    if (pile->HasNoFlag(ObjectFlags::InCellList))
        return;
    game::map::RemoveFromCellList(pile, 0xFFFFFFFFu, cellA);
    game::map::AddToCellList(pile, 0xFFFFFFFFu, cellB);
}

}
}

/* 0x4193A0 (virtual slot 7; thiscall, one argument; ret 4): a no-op; the argument is not read */
void game::roles::IPileRole::NoOpSlot7(int32_t unused)
{
    (void)unused;
}

CC_THISCALL void S4R_IPileRole_FamilyListStep(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t ignored)
{
    self->FamilyListStep(pile, ignored);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_ListWhenFlagged(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->ListWhenFlagged(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_UnlistWhenEmpty(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->UnlistWhenEmpty(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_IPileRole_Slot15(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t unused)
{
    const uint32_t result = self->Slot15(pile, unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_IPileRole_RemoveWhenEmpty(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t ignored)
{
    self->RemoveWhenEmpty(pile, ignored);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_ReseatInCellList(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB)
{
    self->ReseatInCellList(pile, cellA, cellB);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IPileRole_BaseStep(game::roles::IPileRole *self, void *arg)
{
    self->BaseStep(arg);
}

CC_THISCALL void S4R_IPileRole_Attach(game::roles::IPileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
}

CC_THISCALL uint8_t S4R_IPileRole_Slot18Query(game::roles::IPileRole *self, void *a, void *b)
{
    return self->Slot18Query(a, b);
}

CC_THISCALL game::roles::IPileRole *S4R_IPileRole_ScalarDeleting(game::roles::IPileRole *self, uint8_t flags)
{
    game::roles::IPileRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4193D0, 0x419490, 0x419700 and 0x41C4D0 (thiscall, no arguments; ret 0): the base-part store, the same code at all four */
void game::roles::IPileRole::SetVtableOnly()
{
    /* the vptr is the first dword of the object (pad0 in the header), stored as the original does */
    StoreVtable(this, reinterpret_cast<const void *>(game::roles::IPileRole::kVtable));
}

CC_THISCALL void S4R_IPileRole_SetVtableOnly(game::roles::IPileRole *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x41BE40 (thiscall, one argument: the stream; ret 4; returns this): the base part of the load (see IPileRole.hpp). The vptr is
   stored first, then the version (an unsigned int, must be 1; else the invalid-map exception), then the word at +0x04 as an
   unsigned short. */
game::roles::IPileRole *game::roles::IPileRole::LoadBase(msvc6::IStream &stream)
{
    StoreVtable(this, reinterpret_cast<const void *>(game::roles::IPileRole::kVtable));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (&savedWord);
    return this;
}

game::roles::IPileRole *CC_THISCALL S4R_IPileRole_LoadBase(game::roles::IPileRole *self, void *stream)
{
    game::roles::IPileRole *result = self->LoadBase(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

/* 0x4193F0 (virtual slot 10; thiscall, one argument; ret 4): a no-op */
void game::roles::IPileRole::NoOpSlot10(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_IPileRole_NoOpSlot10(game::roles::IPileRole *self, int32_t unused)
{
    self->NoOpSlot10(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x41C000 (virtual slot 16; thiscall, one argument; ret 4): a no-op */
void game::roles::IPileRole::NoOpSlot16(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_IPileRole_NoOpSlot16(game::roles::IPileRole *self, int32_t unused)
{
    self->NoOpSlot16(unused);
    S4R_NO_TAIL_JUMP();
}

void game::roles::IPileRole::NoOpSlot12(int32_t first, int32_t second)
{
    (void)first;
    (void)second;
}

void CC_THISCALL S4R_IPileRole_NoOpSlot12(game::roles::IPileRole *self, int32_t first, int32_t second)
{
    self->NoOpSlot12(first, second);
    S4R_NO_TAIL_JUMP();
}

void game::roles::IPileRole::NoOpSlot17(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_IPileRole_NoOpSlot17(game::roles::IPileRole *self, int32_t unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

void game::roles::IPileRole::NoOpSlot11(int32_t first, int32_t second)
{
    (void)first;
    (void)second;
}

void CC_THISCALL S4R_IPileRole_NoOpSlot11(game::roles::IPileRole *self, int32_t first, int32_t second)
{
    self->NoOpSlot11(first, second);
    S4R_NO_TAIL_JUMP();
}

/* 0x41BE90 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The stamp is the shared 0x408740
   (ObjectBase::WriteStamp's code: ' ', the value of this's slot 0, ' '); it is called by address, as this object is not an
   ObjectBase. Then ' ' 1 ' ', then ' ' and the word at +0x04 as an unsigned short, then ' '. The original leaves the stream in
   eax; the callers do not read it, so the hook is void. */
void game::roles::IPileRole::Dump(msvc6::OStream &os)
{
    S4R_ObjectBase_WriteStamp(reinterpret_cast<game::simulation::ObjectBase *>(this), &os); /* 0x408740: the stamp */
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << savedWord; os << ' ';
}

void CC_THISCALL S4R_IPileRole_Dump(game::roles::IPileRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

uint8_t game::roles::IPileRole::Slot13Query(void *a, void *b)
{
    (void)a;
    (void)b;
    return 0;
}

uint8_t CC_THISCALL S4R_IPileRole_Slot13Query(game::roles::IPileRole *self, void *a, void *b)
{
    const uint8_t result = self->Slot13Query(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}
