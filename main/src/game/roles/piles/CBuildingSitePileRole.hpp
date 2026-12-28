/* game/roles/piles/CBuildingSitePileRole.hpp - the building site's pile role (RTTI CBuildingSitePileRole, vtable 0x5C3830), see IPileRole.
   The object is 8 bytes (the factory case at 0x41B3D8 allocates 8 and stores the vtable): the IPileRole part (the vtable,
   the word at +0x04) and two padding bytes. The role has no field of its own.
   Rebuilt: TypeId (slot 0, 0x4196D0), slot 2 (0x4197A0, the table entry of the pile's word at +0x52), slot 9 (0x419740,
   the attach), slot 16 (0x419760), slot 17 (0x419780) and the scalar deleting destructor (slot 19, 0x4196E0).
   Also rebuilt: the debug dump (slot 1, 0x419710, Dump). Slot 4 is the shared base step (0x4193E0), not this class's. */
#ifndef S4R_CBUILDINGSITEPILEROLE_HPP
#define S4R_CBUILDINGSITEPILEROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IPileRole.hpp"

/* CBuildingSitePileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CBuildingSitePileRole : public IPileRole {
public:
    static int &GlobalTypeId() { return GAME_VAR(int, EXE_ADDRESS(0x00627700)); } /* the role's type id (slot 0) */
    /* the vtable of the class (RTTI CBuildingSitePileRole); the factory case 0x41B3D8 stores it */
    static inline const uintptr_t kVtable = EXE_ADDRESS(0x005C3830);

    /* 0x419650 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (the factory's stream case). The base
       part IPileRole::LoadBase (0x41BE40) first, then the vptr and the version (must be 1). */
    CBuildingSitePileRole *ConstructForLoad(msvc6::IStream &stream);

    /* 0x4196D0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x627700) */
    int TypeId();

    /* 0x4197A0 (thiscall, one argument: the pile, read from the stack; the second argument is not read; ret 8): virtual slot 2.
       Takes the object of CObjectList at the pile's word at +0x52, and calls its 0x420300 with the pile's
       slot 15 (ObjectBase::ReturnZero15, 0x40D6F0) value */
    void Slot2(game::simulation::CPile *pile, void *unused);

    /* 0x419740 (thiscall, one argument: the pile; ret 4): virtual slot 9, the attach. The interface attach, then the pile's
       roleType becomes 5 and its flag50 0 */
    void Attach(game::simulation::CPile *pile);

    /* 0x419760 (thiscall, one argument: the pile; ret 4): virtual slot 16. pile->0x41A790(), flag50 = 1, pile->0x41A690(-1, 0) */
    void Slot16(game::simulation::CPile *pile);

    /* 0x419780 (thiscall, one argument: the pile; ret 4): virtual slot 17. pile->0x41A790(), pile->0x41AA50(0), flag50 = 0 */
    void Slot17(game::simulation::CPile *pile);

    /* 0x4196E0 (thiscall, one argument: the flags; ret 4): virtual slot 19, the scalar deleting destructor. The vtable becomes
       the interface's (0x419700 stores 0x5C3708), then with bit 0 of the flags the block is freed through 0x5AFEF6. */
    CBuildingSitePileRole *ScalarDeleting(uint8_t flags);

    /* 0x419710 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. IPileRole::Dump, then ' ' 1 ' ' */
    void Dump(msvc6::OStream &os);

    /* the 2 bytes after the IPileRole part (the IPileRole part is 6 bytes; the object is 8 bytes) */
    char pad6[2];
};

/* the class adds a field to IPileRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CBuildingSitePileRole, pad6) == 0x06, "pad6");
#pragma clang diagnostic pop
static_assert(sizeof(CBuildingSitePileRole) == 0x08, "the building site role object is 8 bytes");

}
}
}

/* the hook entries (thiscall; the pile of the slots that take one is the stack argument, not this) */
int CC_THISCALL S4R_CBuildingSitePileRole_TypeId(game::roles::piles::CBuildingSitePileRole *self);
void CC_THISCALL S4R_CBuildingSitePileRole_Slot2(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile, void *unused);
void CC_THISCALL S4R_CBuildingSitePileRole_Attach(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CBuildingSitePileRole_Slot16(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CBuildingSitePileRole_Slot17(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile);
game::roles::piles::CBuildingSitePileRole *CC_THISCALL S4R_CBuildingSitePileRole_ScalarDeleting(game::roles::piles::CBuildingSitePileRole *self, uint8_t flags);
void CC_THISCALL S4R_CBuildingSitePileRole_Dump(game::roles::piles::CBuildingSitePileRole *self, void *stream); /* 0x419710 */

game::roles::piles::CBuildingSitePileRole *CC_THISCALL S4R_CBuildingSitePileRole_ConstructForLoad(game::roles::piles::CBuildingSitePileRole *self, void *stream); /* 0x419650 (ret 4; returns this) */

#endif
