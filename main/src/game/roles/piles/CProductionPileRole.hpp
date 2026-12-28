/* game/roles/piles/CProductionPileRole.hpp - the production pile role (RTTI CProductionPileRole, vtable 0x5C3C20), a pile role
   derived from IPileRole (game/roles/IPileRole.hpp). The role object is 8 bytes in the original (the pile role factory 0x41B4D0
   allocates it with "push 8" and stores the vptr and the word at +0x04 zero); the class adds no fields to IPileRole.
   Its attach sets the pile's role type to 0 and the pile's flag at +0x50.

   Rebuilt: TypeId (slot 0, 0x41B450), Save (slot 1, 0x41C170), CountStatistics (slot 2, 0x41C240), Attach (slot 9, 0x41C1A0),
   ProduceStep (slot 10, 0x41C1D0), HalveCounter (slot 11, 0x41C230), ScalarDeleting (slot 19, 0x41B460) and its body
   BaseDestructor (0x41B480, the store of the IPileRole vptr). Not rebuilt: the stream constructor 0x41C0F0 (reads the version,
   throws the game's exception otherwise). Slot 2 calls the family base 0x41BF50 (shared with CAnyWherePileRole and
   CStoragePileRole, not rebuilt here). */
#ifndef S4R_CPRODUCTIONPILEROLE_HPP
#define S4R_CPRODUCTIONPILEROLE_HPP

#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/roles/IPileRole.hpp"

/* CProductionPileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CProductionPileRole : public IPileRole {
public:
    static int &GlobalTypeId() { return GAME_VAR(int, EXE_ADDRESS(0x00627AD0)); } /* the role's type id (slot 0) */
    /* the vtable of the class (RTTI CProductionPileRole); stored by the pile role factory 0x41B4D0 */
    static inline const uintptr_t kVtable = EXE_ADDRESS(0x005C3C20);

    /* 0x41C0F0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (the factory's stream case). The base
       part IPileRole::LoadBase (0x41BE40) first, then the vptr and the version (must be 1). */
    CProductionPileRole *ConstructForLoad(msvc6::IStream &stream);
    /* the size of the object the factory allocates (the role has no fields of its own) */
    static constexpr uint32_t kAllocationSize = 8;

    /* 0x41B450 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x627AD0) */
    int TypeId();

    /* 0x41C170 (thiscall, one argument: the stream; ret 4): virtual slot 1, the save. The interface's save (0x41BE90) runs
       first, then the text " 1 " (a space, the value 1, a space). */
    void Save(msvc6::OStream &stream);

    /* 0x41C240 (thiscall, two arguments: the pile, the count; ret 8): virtual slot 2. The family base 0x41BF50 runs first; with a
       positive count the pile's cell gives an object id (the table at 0x9A4124), the owning player of its TileRecord
       and the pile's slot 15 value go to the statistics object 0x795938 (0x4B8F80) with the count. */
    void CountStatistics(game::simulation::CPile *pile, int count);

    /* 0x41C1A0 (thiscall, one argument: the pile; ret 4): virtual slot 9, the attach. Calls the interface's attach, then the
       pile's role type becomes 0 and its flag at +0x50 is set; the pile's step 0x41A690 runs with (-1, 0) and the pile's task is
       set to 0x1F. */
    void Attach(game::simulation::CPile *pile);

    /* 0x41C1D0 (thiscall, one argument: the pile; ret 4): virtual slot 10, the produce step. When the pile's amount byte +0x45
       minus its byte +0x46 is at least 2, the cell's object id gives the record's target, which gets 0x49D980 with the pile.
       Then the pile's task is set to 0x1F. */
    void ProduceStep(game::simulation::CPile *pile);

    /* 0x41C230 (thiscall, two arguments: an unused int, a pointer to an int; ret 8): virtual slot 11. Halves the int the pointer
       points to (signed division by two). */
    static void HalveCounter(int unused, int *counter);

    /* 0x41B460 (thiscall, one argument: the flags; ret 4): virtual slot 19, the scalar deleting destructor. Runs the body
       BaseDestructor; with bit 0 of the flags the block is freed (0x5AFEF6). Returns the object in eax. */
    CProductionPileRole *ScalarDeleting(uint8_t flags);

    /* 0x41B480 (thiscall, no arguments; ret 0): the body of the destructor; stores the IPileRole vptr (0x5C3708) */
    void BaseDestructor();
};

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CProductionPileRole_TypeId(game::roles::piles::CProductionPileRole *self);
void CC_THISCALL S4R_CProductionPileRole_Save(game::roles::piles::CProductionPileRole *self, void *stream);
void CC_THISCALL S4R_CProductionPileRole_CountStatistics(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile, int count);
void CC_THISCALL S4R_CProductionPileRole_Attach(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CProductionPileRole_ProduceStep(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CProductionPileRole_HalveCounter(game::roles::piles::CProductionPileRole *self, int unused, int *counter);
game::roles::piles::CProductionPileRole *CC_THISCALL S4R_CProductionPileRole_ScalarDeleting(game::roles::piles::CProductionPileRole *self, uint8_t flags);
void CC_THISCALL S4R_CProductionPileRole_BaseDestructor(game::roles::piles::CProductionPileRole *self);

game::roles::piles::CProductionPileRole *CC_THISCALL S4R_CProductionPileRole_ConstructForLoad(game::roles::piles::CProductionPileRole *self, void *stream); /* 0x41C0F0 (ret 4; returns this) */

#endif
