/* game/roles/piles/CProductionPileRole.hpp - the production pile role (RTTI CProductionPileRole; the original vtable 0x5C3C20 is not used any more),
   a pile role derived from IPileRole (game/roles/IPileRole.hpp). The object is 8 bytes (the vptr and the word at +0x04 of IPileRole); the class
   adds no fields. Its attach sets the pile's role type to 0 and the pile's flag at +0x50.

   Overrides: TypeId (slot 0, 0x41B450), Dump (slot 1, the save, 0x41C170), slot 2 (0x41C240, CountStatistics), Attach (slot 9, 0x41C1A0),
   slot 10 (0x41C1D0, ProduceStep), slot 11 (0x41C230, HalveCounter) and the destructor (slot 19, 0x41B460).
   Also rebuilt: the load constructor (0x41C0F0, the factory's stream case). The family base 0x41BF50 (slot 2 of IPileRole) is shared. */
#ifndef S4R_CPRODUCTIONPILEROLE_HPP
#define S4R_CPRODUCTIONPILEROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/roles/IPileRole.hpp"

/* CProductionPileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CProductionPileRole final : public IPileRole {
public:
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::productionPileRole; } /* the role's type id (slot 0) */

    /* 0x41C0F0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, run on the object the factory's stream case
       placed. IPileRole::LoadBase (0x41BE40) first, then the version (must be 1). */
    CProductionPileRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x41B450 (thiscall, no arguments; ret 0): slot 0, the role's type id (the global at 0x627AD0) */
    int TypeId() override;

    /* 0x41C170 (thiscall, one argument: the stream; ret 4; slot 1): the save. The interface's dump (0x41BE90) runs first, then the text
       " 1 " (a space, the value 1, a space). */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x41C240 (thiscall, two arguments: the pile, the count; ret 8): slot 2. The family base 0x41BF50 runs first; with a positive count the
       pile's cell gives an object id (the table at 0x9A4124), the owning player of its TileRecord and the pile's slot 15 value go to the
       statistics object 0x795938 (0x4B8F80) with the count. The count is the value the family base receives. */
    void Slot2(game::simulation::CPile *pile, uint32_t count) override;

    /* 0x41C1A0 (thiscall, one argument: the pile; ret 4): slot 9, the attach. The pile's role type becomes 0 and its flag at +0x50 is set; the
       pile's step 0x41A690 runs with (-1, 0) and the pile's task is set to 0x1F. Returns the pile. */
    uint32_t Attach(game::simulation::CPile *pile) override;

    /* 0x41C1D0 (thiscall, one argument: the pile; ret 4): slot 10, the produce step. When the pile's amount byte +0x45 minus its byte +0x46
       is at least 2, the cell's object id gives the record's target, which gets 0x49D980 with the pile. Then the pile's task is set to 0x1F. */
    void Slot10(game::simulation::CPile *pile) override;

    /* 0x41C230 (thiscall, two arguments: the pile, a pointer to an int; ret 8): slot 11. Halves the int the pointer points to (signed division
       by two). The pile is not read. */
    void Slot11(game::simulation::CPile *pile, int32_t *counter) override;

    /* the destructor (slot 19, 0x41B460) is the compiler's: the class has no fields to clean up */
};

static_assert(sizeof(CProductionPileRole) == 0x08, "the production role object is 8 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CProductionPileRole_TypeId(game::roles::piles::CProductionPileRole *self);
void CC_THISCALL S4R_CProductionPileRole_Save(game::roles::piles::CProductionPileRole *self, void *stream);
void CC_THISCALL S4R_CProductionPileRole_CountStatistics(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile, int count);
uint32_t CC_THISCALL S4R_CProductionPileRole_Attach(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CProductionPileRole_ProduceStep(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CProductionPileRole_HalveCounter(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile, int32_t *counter);
game::roles::piles::CProductionPileRole *CC_THISCALL S4R_CProductionPileRole_ScalarDeleting(game::roles::piles::CProductionPileRole *self, uint8_t flags);

game::roles::piles::CProductionPileRole *CC_THISCALL S4R_CProductionPileRole_ConstructForLoad(game::roles::piles::CProductionPileRole *self, void *stream); /* 0x41C0F0 (ret 4; returns this) */

#endif
