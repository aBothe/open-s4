/* game/roles/piles/CBuildingSitePileRole.hpp - the building site's pile role (RTTI CBuildingSitePileRole; the original vtable 0x5C3830 is not
   used any more), see IPileRole. The object is 8 bytes (the vptr and the word at +0x04 of IPileRole); the role has no field of its own.
   Overrides: TypeId (slot 0, 0x4196D0), Dump (slot 1, 0x419710), slot 2 (0x4197A0, the building of the pile's word at +0x52 releases the
   pile's value), Attach (slot 9, 0x419740), slot 16 (0x419760), slot 17 (0x419780) and the destructor (slot 19, 0x4196E0).
   Also rebuilt: the load constructor (0x419650, the factory's stream case). Slot 4 is the shared base step (0x4193E0), not this class's. */
#ifndef S4R_CBUILDINGSITEPILEROLE_HPP
#define S4R_CBUILDINGSITEPILEROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IPileRole.hpp"

/* CBuildingSitePileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CBuildingSitePileRole final : public IPileRole {
public:
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::buildingSitePileRole; } /* the role's type id (slot 0) */

    /* 0x419650 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, run on the object the factory's stream case
       placed. IPileRole::LoadBase (0x41BE40) first, then the version (must be 1). */
    CBuildingSitePileRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x4196D0 (thiscall, no arguments; ret 0): slot 0, the role's type id (the global at 0x627700) */
    int TypeId() override;

    /* 0x419710 (thiscall, one argument: the stream; ret 4; slot 1): the debug dump. IPileRole::Dump, then ' ' 1 ' ' */
    void Dump(io::stream::TextWriter &os) override;

    /* 0x4197A0 (thiscall, one argument: the pile, read from the stack; the second argument is not read; ret 8): slot 2. Takes the object of
       CObjectList at the pile's word at +0x52, and calls its 0x420300 with the pile's slot 15 value (ObjectBase::ReturnZero15, 0x40D6F0) */
    void Slot2(game::simulation::CPile *pile, uint32_t unused) override;

    /* 0x419740 (thiscall, one argument: the pile; ret 4): slot 9, the attach. The interface attach, then the pile's roleType becomes 5 and
       its flag50 0. Returns the pile. */
    uint32_t Attach(game::simulation::CPile *pile) override;

    /* 0x419760 (thiscall, one argument: the pile; ret 4): slot 16. pile->0x41A790(), flag50 = 1, pile->0x41A690(-1, 0) */
    void Slot16(game::simulation::CPile *pile) override;

    /* 0x419780 (thiscall, one argument: the pile; ret 4): slot 17. pile->0x41A790(), pile->0x41AA50(0), flag50 = 0 */
    void Slot17(game::simulation::CPile *pile) override;

    /* the destructor (slot 19, 0x4196E0) is the compiler's: the class has no fields to clean up */
};

static_assert(sizeof(CBuildingSitePileRole) == 0x08, "the building site role object is 8 bytes");

}
}
}

/* the hook entries (thiscall; the pile of the slots that take one is the stack argument, not this) */
int CC_THISCALL S4R_CBuildingSitePileRole_TypeId(game::roles::piles::CBuildingSitePileRole *self);
void CC_THISCALL S4R_CBuildingSitePileRole_Slot2(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile, uint32_t unused);
uint32_t CC_THISCALL S4R_CBuildingSitePileRole_Attach(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CBuildingSitePileRole_Slot16(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CBuildingSitePileRole_Slot17(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile);
game::roles::piles::CBuildingSitePileRole *CC_THISCALL S4R_CBuildingSitePileRole_ScalarDeleting(game::roles::piles::CBuildingSitePileRole *self, uint8_t flags);
void CC_THISCALL S4R_CBuildingSitePileRole_Dump(game::roles::piles::CBuildingSitePileRole *self, void *stream); /* 0x419710 */

game::roles::piles::CBuildingSitePileRole *CC_THISCALL S4R_CBuildingSitePileRole_ConstructForLoad(game::roles::piles::CBuildingSitePileRole *self, void *stream); /* 0x419650 (ret 4; returns this) */

#endif
