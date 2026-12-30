/* game/roles/piles/CDeliverPileRole.hpp - the deliver pile role (RTTI CDeliverPileRole; the original vtable 0x5C3958 is not used any more), a
   pile role derived from IPileRole (game/roles/IPileRole.hpp). The object is 8 bytes (the vptr and the word at +0x04 of IPileRole); the class
   adds no fields. Its attach sets the pile's role type to 1 and the pile's flag at +0x50.

   Overrides: TypeId (slot 0, 0x4198D0), Dump (slot 1, the save, 0x419910), slot 2 (0x419A20, ReleaseTarget), Attach (slot 9, 0x419940),
   slot 10 (0x4199B0, DeliverStep), slot 16 (0x419960, Stop), slot 17 (0x419980, Restart) and the destructor (slot 19, 0x4198E0).
   Also rebuilt: the load constructor (0x419850, the factory's stream case). */
#ifndef S4R_CDELIVERPILEROLE_HPP
#define S4R_CDELIVERPILEROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/roles/IPileRole.hpp"

/* CDeliverPileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CDeliverPileRole final : public IPileRole {
public:
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::deliverPileRole; } /* the role's type id (slot 0) */

    /* 0x419850 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, run on the object the factory's stream case
       placed. IPileRole::LoadBase (0x41BE40) first, then the version (must be 1). */
    CDeliverPileRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x4198D0 (thiscall, no arguments; ret 0): slot 0, the role's type id (the global at 0x62772C) */
    int TypeId() override;

    /* 0x419910 (thiscall, one argument: the stream; ret 4; slot 1): the save. The interface's dump (0x41BE90) runs first, then the text
       " 1 " (a space, the value 1, a space). */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x419A20 (thiscall, two arguments: the pile, an unused int; ret 8): slot 2. The pile's word at +0x52 is an object id; when that object
       of CObjectList is a building (kind 8), the building's method 0x420300 runs with the pile's slot 15 value. */
    void Slot2(game::simulation::CPile *pile, uint32_t unused) override;

    /* 0x419940 (thiscall, one argument: the pile; ret 4): slot 9, the attach. The pile's role type becomes 1 and its flag at +0x50 is set.
       Returns the pile. */
    uint32_t Attach(game::simulation::CPile *pile) override;

    /* 0x4199B0 (thiscall, one argument: the pile; ret 4): slot 10, the deliver step of the pile. */
    void Slot10(game::simulation::CPile *pile) override;

    /* 0x419960 (thiscall, one argument: the pile; ret 4): slot 16. The pile's cleanup (0x41A790), the flag at +0x50 is set, then 0x41A690
       runs with (-1, 0). */
    void Slot16(game::simulation::CPile *pile) override;

    /* 0x419980 (thiscall, one argument: the pile; ret 4): slot 17. The pile's cleanup (0x41A790), 0x41AA50 with 0, the flag at +0x50 is
       cleared and the pile's task is set to 0x1F. */
    void Slot17(game::simulation::CPile *pile) override;

    /* the destructor (slot 19, 0x4198E0) is the compiler's: the class has no fields to clean up */
};

static_assert(sizeof(CDeliverPileRole) == 0x08, "the deliver role object is 8 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CDeliverPileRole_TypeId(game::roles::piles::CDeliverPileRole *self);
void CC_THISCALL S4R_CDeliverPileRole_Save(game::roles::piles::CDeliverPileRole *self, void *stream);
void CC_THISCALL S4R_CDeliverPileRole_ReleaseTarget(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile, uint32_t unused);
uint32_t CC_THISCALL S4R_CDeliverPileRole_Attach(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CDeliverPileRole_DeliverStep(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CDeliverPileRole_Stop(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CDeliverPileRole_Restart(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile);
game::roles::piles::CDeliverPileRole *CC_THISCALL S4R_CDeliverPileRole_ScalarDeleting(game::roles::piles::CDeliverPileRole *self, uint8_t flags);
game::roles::piles::CDeliverPileRole *CC_THISCALL S4R_CDeliverPileRole_ConstructForLoad(game::roles::piles::CDeliverPileRole *self, void *stream); /* 0x419850 (ret 4; returns this) */

#endif
