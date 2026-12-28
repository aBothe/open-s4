/* game/roles/piles/CStoragePileRole.hpp - the storage pile role (RTTI CStoragePileRole, vtable 0x5C3BCC), a pile role derived
   from IPileRole (game/roles/IPileRole.hpp). The role object is 8 bytes in the original (the pile role factory 0x41B4D0
   allocates it with "push 8" and stores the vptr and the word at +0x04 zero); the class adds no fields to IPileRole.
   Its attach sets the pile's role type to 2 and the pile's flag at +0x50.

   Rebuilt: TypeId (slot 0, 0x41B490), Save (slot 1, 0x41C3A0), Attach (slot 9, 0x41C3D0), ScalarDeleting (slot 19, 0x41B4A0)
   and its body BaseDestructor (0x41B4C0, the store of the IPileRole vptr). Not rebuilt: the stream constructor 0x41C320
   (reads the version, throws the game's exception otherwise). */
#ifndef S4R_CSTORAGEPILEROLE_HPP
#define S4R_CSTORAGEPILEROLE_HPP

#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/roles/IPileRole.hpp"

/* CStoragePileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CStoragePileRole : public IPileRole {
public:
    static int &GlobalTypeId() { return GAME_VAR(int, EXE_ADDRESS(0x00627AD4)); } /* the role's type id (slot 0) */
    /* the vtable of the class (RTTI CStoragePileRole); stored by the pile role factory 0x41B4D0 */
    static inline const uintptr_t kVtable = EXE_ADDRESS(0x005C3BCC);

    /* 0x41C320 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (the factory's stream case). The base
       part IPileRole::LoadBase (0x41BE40) first, then the vptr and the version (must be 1). */
    CStoragePileRole *ConstructForLoad(msvc6::IStream &stream);
    /* the size of the object the factory allocates (the role has no fields of its own) */
    static constexpr uint32_t kAllocationSize = 8;

    /* 0x41B490 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x627AD4) */
    int TypeId();

    /* 0x41C3A0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the save. The interface's save (0x41BE90) runs
       first, then the text " 1 " (a space, the value 1, a space). */
    void Save(msvc6::OStream &stream);

    /* 0x41C3D0 (thiscall, one argument: the pile; ret 4): virtual slot 9, the attach. Calls the interface's attach, then the
       pile's role type becomes 2 and its flag at +0x50 is set; the pile's step 0x41A690 runs with (-1, 0). */
    void Attach(game::simulation::CPile *pile);

    /* 0x41B4A0 (thiscall, one argument: the flags; ret 4): virtual slot 19, the scalar deleting destructor. Runs the body
       BaseDestructor; with bit 0 of the flags the block is freed (0x5AFEF6). Returns the object in eax. */
    CStoragePileRole *ScalarDeleting(uint8_t flags);

    /* 0x41B4C0 (thiscall, no arguments; ret 0): the body of the destructor; stores the IPileRole vptr (0x5C3708) */
    void BaseDestructor();
};

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CStoragePileRole_TypeId(game::roles::piles::CStoragePileRole *self);
void CC_THISCALL S4R_CStoragePileRole_Save(game::roles::piles::CStoragePileRole *self, void *stream);
void CC_THISCALL S4R_CStoragePileRole_Attach(game::roles::piles::CStoragePileRole *self, game::simulation::CPile *pile);
game::roles::piles::CStoragePileRole *CC_THISCALL S4R_CStoragePileRole_ScalarDeleting(game::roles::piles::CStoragePileRole *self, uint8_t flags);
void CC_THISCALL S4R_CStoragePileRole_BaseDestructor(game::roles::piles::CStoragePileRole *self);

game::roles::piles::CStoragePileRole *CC_THISCALL S4R_CStoragePileRole_ConstructForLoad(game::roles::piles::CStoragePileRole *self, void *stream); /* 0x41C320 (ret 4; returns this) */

#endif
