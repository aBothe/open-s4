/* game/roles/piles/CDeliverPileRole.hpp - the deliver pile role (RTTI CDeliverPileRole, vtable 0x5C3958), a pile role derived
   from IPileRole (game/roles/IPileRole.hpp). The role object is 8 bytes in the original (the pile role factory 0x41B4D0
   allocates it with "push 8" and stores the vptr and the word at +0x04 zero); the class adds no fields to IPileRole.
   Its attach sets the pile's role type to 1 and the pile's flag at +0x50.

   Rebuilt: TypeId (slot 0, 0x4198D0), Save (slot 1, 0x419910), ReleaseTarget (slot 2, 0x419A20), Attach (slot 9, 0x419940),
   DeliverStep (slot 10, 0x4199B0), Stop (slot 16, 0x419960), Restart (slot 17, 0x419980), ScalarDeleting (slot 19, 0x4198E0)
   and its body BaseDestructor (0x419900, the store of the IPileRole vptr). Not rebuilt: the stream constructor 0x419850. */
#ifndef S4R_CDELIVERPILEROLE_HPP
#define S4R_CDELIVERPILEROLE_HPP

#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/roles/IPileRole.hpp"

/* CDeliverPileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CDeliverPileRole : public IPileRole {
public:
    static int &GlobalTypeId() { return GAME_VAR(int, EXE_ADDRESS(0x0062772C)); } /* the role's type id (slot 0) */
    /* the vtable of the class (RTTI CDeliverPileRole); stored by the pile role factory 0x41B4D0 */
    static inline const uintptr_t kVtable = EXE_ADDRESS(0x005C3958);
    /* the size of the object the factory allocates (the role has no fields of its own) */
    static constexpr uint32_t kAllocationSize = 8;

    /* 0x419850 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (the factory's stream case). The base
       part IPileRole::LoadBase (0x41BE40) first, then the vptr and the version (must be 1). */
    CDeliverPileRole *ConstructForLoad(msvc6::IStream &stream);

    /* 0x4198D0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x62772C) */
    int TypeId();

    /* 0x419910 (thiscall, one argument: the stream; ret 4): virtual slot 1, the save. The interface's save (0x41BE90) runs
       first, then the text " 1 " (a space, the value 1, a space). */
    void Save(msvc6::OStream &stream);

    /* 0x419A20 (thiscall, two arguments: the pile, an unused int; ret 8): virtual slot 2. The pile's word at +0x52 is an object
       id; when that object of CObjectList is a building (kind 8), the building's method 0x420300 runs with the pile's
       virtual slot 15 value. */
    void ReleaseTarget(game::simulation::CPile *pile, int unused);

    /* 0x419940 (thiscall, one argument: the pile; ret 4): virtual slot 9, the attach. Calls the interface's attach, then the
       pile's role type becomes 1 and its flag at +0x50 is set. */
    void Attach(game::simulation::CPile *pile);

    /* 0x4199B0 (thiscall, one argument: the pile; ret 4): virtual slot 10, the deliver step of the pile. */
    void DeliverStep(game::simulation::CPile *pile);

    /* 0x419960 (thiscall, one argument: the pile; ret 4): virtual slot 16. The pile's cleanup (0x41A790), the flag at +0x50 is
       set, then 0x41A690 runs with (-1, 0). */
    void Stop(game::simulation::CPile *pile);

    /* 0x419980 (thiscall, one argument: the pile; ret 4): virtual slot 17. The pile's cleanup (0x41A790), 0x41AA50 with 0, the
       flag at +0x50 is cleared and the pile's task is set to 0x1F. */
    void Restart(game::simulation::CPile *pile);

    /* 0x4198E0 (thiscall, one argument: the flags; ret 4): virtual slot 19, the scalar deleting destructor. Runs the body
       BaseDestructor; with bit 0 of the flags the block is freed (0x5AFEF6). Returns the object in eax. */
    CDeliverPileRole *ScalarDeleting(uint8_t flags);

    /* 0x419900 (thiscall, no arguments; ret 0): the body of the destructor; stores the IPileRole vptr (0x5C3708) */
    void BaseDestructor();
};

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CDeliverPileRole_TypeId(game::roles::piles::CDeliverPileRole *self);
void CC_THISCALL S4R_CDeliverPileRole_Save(game::roles::piles::CDeliverPileRole *self, void *stream);
void CC_THISCALL S4R_CDeliverPileRole_ReleaseTarget(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile, int unused);
void CC_THISCALL S4R_CDeliverPileRole_Attach(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CDeliverPileRole_DeliverStep(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CDeliverPileRole_Stop(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CDeliverPileRole_Restart(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile);
game::roles::piles::CDeliverPileRole *CC_THISCALL S4R_CDeliverPileRole_ScalarDeleting(game::roles::piles::CDeliverPileRole *self, uint8_t flags);
void CC_THISCALL S4R_CDeliverPileRole_BaseDestructor(game::roles::piles::CDeliverPileRole *self);
game::roles::piles::CDeliverPileRole *CC_THISCALL S4R_CDeliverPileRole_ConstructForLoad(game::roles::piles::CDeliverPileRole *self, void *stream); /* 0x419850 (ret 4; returns this) */

#endif
