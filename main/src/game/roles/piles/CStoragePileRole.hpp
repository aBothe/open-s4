/* game/roles/piles/CStoragePileRole.hpp - the storage pile role (RTTI CStoragePileRole; the original vtable 0x5C3BCC is not used any more), a
   pile role derived from IPileRole (game/roles/IPileRole.hpp). The object is 8 bytes (the vptr and the word at +0x04 of IPileRole); the class
   adds no fields. Its attach sets the pile's role type to 2 and the pile's flag at +0x50.

   Overrides: TypeId (slot 0, 0x41B490), Dump (slot 1, the save, 0x41C3A0), Attach (slot 9, 0x41C3D0) and the destructor (slot 19, 0x41B4A0).
   Also rebuilt: the load constructor (0x41C320, the factory's stream case). */
#ifndef S4R_CSTORAGEPILEROLE_HPP
#define S4R_CSTORAGEPILEROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/roles/IPileRole.hpp"

/* CStoragePileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CStoragePileRole final : public IPileRole {
public:
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::storagePileRole; } /* the role's type id (slot 0) */

    /* 0x41C320 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, run on the object the factory's stream case
       placed. IPileRole::LoadBase (0x41BE40) first, then the version (must be 1). */
    CStoragePileRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x41B490 (thiscall, no arguments; ret 0): slot 0, the role's type id (the global at 0x627AD4) */
    int TypeId() override;

    /* 0x41C3A0 (thiscall, one argument: the stream; ret 4; slot 1): the save. The interface's dump (0x41BE90) runs first, then the text
       " 1 " (a space, the value 1, a space). */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x41C3D0 (thiscall, one argument: the pile; ret 4): slot 9, the attach. The pile's role type becomes 2, its flag at +0x50 is set and
       the pile's step 0x41A690 runs with (-1, 0). Returns the pile. */
    uint32_t Attach(game::simulation::CPile *pile) override;

    /* the destructor (slot 19, 0x41B4A0) is the compiler's: the class has no fields to clean up */
};

static_assert(sizeof(CStoragePileRole) == 0x08, "the storage role object is 8 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CStoragePileRole_TypeId(game::roles::piles::CStoragePileRole *self);
void CC_THISCALL S4R_CStoragePileRole_Save(game::roles::piles::CStoragePileRole *self, void *stream);
uint32_t CC_THISCALL S4R_CStoragePileRole_Attach(game::roles::piles::CStoragePileRole *self, game::simulation::CPile *pile);
game::roles::piles::CStoragePileRole *CC_THISCALL S4R_CStoragePileRole_ScalarDeleting(game::roles::piles::CStoragePileRole *self, uint8_t flags);

game::roles::piles::CStoragePileRole *CC_THISCALL S4R_CStoragePileRole_ConstructForLoad(game::roles::piles::CStoragePileRole *self, void *stream); /* 0x41C320 (ret 4; returns this) */

#endif
