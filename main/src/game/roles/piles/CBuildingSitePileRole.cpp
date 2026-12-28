/* game/roles/piles/CBuildingSitePileRole.cpp - CBuildingSitePileRole (CBuildingSitePileRole.hpp): 0x4196D0 (TypeId), 0x4197A0
   (slot 2), 0x419740 (slot 9, Attach), 0x419760 (slot 16), 0x419780 (slot 17), 0x4196E0 (slot 19, the scalar deleting destructor).
   0x419710 (slot 1, Dump: IPileRole::Dump, then ' ' 1 ' ').
   CObjectList, the pile helpers 0x41A690, 0x41A790 and 0x41AA50 and the original 0x420300 are the original's. */
#include "s4.h"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/piles/CBuildingSitePileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/map/CellObjectList.hpp"

using game::simulation::CObjectList;

/* the game's values and original functions still called (their stack cleanup as in the disassembly) */
#define PILEROLE_DELETE_FLAG 0x01                        /* bit 0 of the scalar deleting destructor: free the block */

/* the pile's virtual slot 15 is ObjectBase::ReturnZero15 (0x40D6F0, ret 0) */
#define PILE_VT_RETURNZERO15(p) ((p)->CallSlot15())

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace piles {

/* 0x4196D0 (thiscall, no arguments; ret 0) */
int CBuildingSitePileRole::TypeId()
{
    return CBuildingSitePileRole::GlobalTypeId();
}

/* 0x4197A0 (thiscall, one argument: the pile, read from the stack; ret 8; the second argument is not read) */
void CBuildingSitePileRole::Slot2(game::simulation::CPile *pile, void *unused)
{
    (void)unused;
    void *entry = CObjectList::Instance()[pile->linkedObjectId];
    unsigned value = PILE_VT_RETURNZERO15(pile);
    static_cast<game::simulation::CBuilding *>(entry)->ReleaseToRole(value);
}

/* 0x419740 (thiscall, one argument: the pile; ret 4): the interface attach, then the pile's role type and flag */
void CBuildingSitePileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);                /* 0x41BFB0 */
    pile->roleType = game::simulation::PileRoleType::BuildingSite;                     /* +0x48 of the pile */
    pile->flag50 = 0;
}

/* 0x419760 (thiscall, one argument: the pile; ret 4) */
void CBuildingSitePileRole::Slot16(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    pile->flag50 = 1;
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
}

/* 0x419780 (thiscall, one argument: the pile; ret 4) */
void CBuildingSitePileRole::Slot17(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    S4R_RemoveIfListed(pile, static_cast<uint32_t>(0));
    pile->flag50 = 0;
}

/* 0x4196E0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor (see CAnyWherePileRole.cpp) */
CBuildingSitePileRole *CBuildingSitePileRole::ScalarDeleting(uint8_t flags)
{
    *reinterpret_cast<uintptr_t *>(this) = IPileRole::kVtable;
    if ((flags & PILEROLE_DELETE_FLAG) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x419710 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base's dump, then ' ' 1 ' ' */
void CBuildingSitePileRole::Dump(msvc6::OStream &os)
{
    IPileRole::Dump(os);
    os << ' '; os << 1u; os << ' ';
}

}
}
}

CC_THISCALL int S4R_CBuildingSitePileRole_TypeId(game::roles::piles::CBuildingSitePileRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot2(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile, void *unused)
{
    self->Slot2(pile, unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSitePileRole_Attach(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot16(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    self->Slot16(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot17(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    self->Slot17(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CBuildingSitePileRole *S4R_CBuildingSitePileRole_ScalarDeleting(game::roles::piles::CBuildingSitePileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSitePileRole_Dump(game::roles::piles::CBuildingSitePileRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x419650 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs first;
   the unwind action is IPileRole::SetVtableOnly (0x4193D0). */
game::roles::piles::CBuildingSitePileRole *game::roles::piles::CBuildingSitePileRole::ConstructForLoad(msvc6::IStream &stream)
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

game::roles::piles::CBuildingSitePileRole *CC_THISCALL S4R_CBuildingSitePileRole_ConstructForLoad(game::roles::piles::CBuildingSitePileRole *self, void *stream)
{
    game::roles::piles::CBuildingSitePileRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
