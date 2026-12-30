/* game/roles/piles/CAnyWherePileRole.hpp - the any-where pile role (RTTI CAnyWherePileRole; the original vtable 0x5C36B4 is not used any more),
   see IPileRole. The object is 8 bytes (the vptr and the word at +0x04 of IPileRole); the role has no field of its own.
   Overrides: TypeId (slot 0, 0x419460), Dump (slot 1, 0x4194A0), slot 4 (0x419550, KillPile of the pile's id), slot 7 and 8 (no-ops at
   0x4193A0 and 0x4193B0), Attach (slot 9, 0x4194D0), slot 10 (0x419530), slot 12 (0x419570), slot 13 (0x419590), slots 15, 16, 17 (no-ops at
   0x419430, 0x419440, 0x419450), slot 18 (0x4195B0, the kind change) and the destructor (slot 19, 0x419470).
   Also rebuilt: the load constructor (0x419320, the factory's stream case). */
#ifndef S4R_CANYWHEREPILEROLE_HPP
#define S4R_CANYWHEREPILEROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IPileRole.hpp"

/* CAnyWherePileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CAnyWherePileRole final : public IPileRole {
public:
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::anyWherePileRole; } /* the role's type id (slot 0) */

    /* 0x419320 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, run on the object the factory's stream
       case placed (the object is constructed first, see the hook thunk). IPileRole::LoadBase (0x41BE40) first, then the version (must be 1). */
    CAnyWherePileRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x419460 (thiscall, no arguments; ret 0): slot 0, the role's type id (the global at 0x6276C4) */
    int TypeId() override;

    /* 0x4194A0 (thiscall, one argument: the stream; ret 4; slot 1): the debug dump. IPileRole::Dump, then ' ' 1 ' ' */
    void Dump(io::stream::TextWriter &os) override;

    /* 0x419550 (thiscall, one argument: the pile; ret 4): slot 4. Replaces the base step: CPileManager::KillPile (0x41B5E0) of the pile's id */
    void Slot4(game::simulation::CPile *pile) override;
    /* the body of slot 4 (0x419550 reads the object from the stack; the result is CPileManager::KillPile's eax) */
    uint32_t Slot4Lookup(game::simulation::ObjectBase *obj);

    /* 0x4194D0 (thiscall, one argument: the pile; ret 4): slot 9, the attach of an any-where role to its pile. Calls the interface attach,
       the pile's slot 26, sets the pile's field14 bit 0x100 and roleType 3 and flag50 1, then asks the pile's slot 10: nonzero ->
       pile->0x41A690(-1, 0) and RegisterForLogicUpdate(0x1F); zero -> CPileManager::KillPile (0x41B5E0) of this role's word at +0x04. */
    uint32_t Attach(game::simulation::CPile *pile) override;

    /* 0x4193A0 (thiscall, one argument; ret 4): slot 7, no work */
    void Slot7(game::simulation::CPile *pile) override;
    /* 0x4193B0 (thiscall, one argument; ret 4): slot 8, no work */
    void Slot8(game::simulation::CPile *pile) override;

    /* 0x419530 (thiscall, one argument: the pile; ret 4): slot 10. pile->0x41AA00(), then RegisterForLogicUpdate(0x1F) */
    void Slot10(game::simulation::CPile *pile) override;

    /* 0x419570 (thiscall, two arguments: the pile, the value; ret 8): slot 12. pile->0x41A690(-1, value) */
    void Slot12(game::simulation::CPile *pile, int32_t value) override;

    /* 0x419590 (thiscall, two arguments: the pile, the value; ret 8): slot 13. pile->0x41AA50(value); returns false */
    uint8_t Slot13(game::simulation::CPile *pile, int32_t value) override;

    /* 0x419430 (thiscall, two arguments; ret 8): slot 15, no work; returns 0 */
    uint32_t Slot15(game::simulation::CPile *pile, uint32_t id) override;

    /* 0x419440 (thiscall, one argument; ret 4): slot 16, no work */
    void Slot16(game::simulation::CPile *pile) override;

    /* 0x419450 (thiscall, one argument; ret 4): slot 17, no work */
    void Slot17(game::simulation::CPile *pile) override;

    /* 0x4195B0 (thiscall, two arguments; ret 8; returns a byte): slot 18. The pile's kind change, CPile::ChangeKind (0x41C050), with the
       value; its low byte is the result */
    uint8_t Slot18(game::simulation::CPile *pile, uint32_t value) override;

    /* the destructor (slot 19, 0x419470) is the compiler's: the class has no fields to clean up */
};

static_assert(sizeof(CAnyWherePileRole) == 0x08, "the any-where role object is 8 bytes");

}
}
}

/* the hook entries (thiscall; the pile of the slots that take one is the stack argument, not this) */
int CC_THISCALL S4R_CAnyWherePileRole_TypeId(game::roles::piles::CAnyWherePileRole *self);
uint32_t CC_THISCALL S4R_CAnyWherePileRole_Slot4Lookup(game::roles::piles::CAnyWherePileRole *self, game::simulation::ObjectBase *obj);
uint32_t CC_THISCALL S4R_CAnyWherePileRole_Attach(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CAnyWherePileRole_Slot10(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CAnyWherePileRole_Slot12(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int32_t value);
uint8_t CC_THISCALL S4R_CAnyWherePileRole_Slot13(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int32_t value);
void CC_THISCALL S4R_CAnyWherePileRole_Slot15(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, uint32_t id);
void CC_THISCALL S4R_CAnyWherePileRole_Slot16(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CAnyWherePileRole_Slot17(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CAnyWherePileRole_NoOpSlot7(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CAnyWherePileRole_NoOpSlot8(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile);
uint8_t CC_THISCALL S4R_CAnyWherePileRole_Slot18(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, uint32_t value);
game::roles::piles::CAnyWherePileRole *CC_THISCALL S4R_CAnyWherePileRole_ScalarDeleting(game::roles::piles::CAnyWherePileRole *self, uint8_t flags);
void CC_THISCALL S4R_CAnyWherePileRole_Dump(game::roles::piles::CAnyWherePileRole *self, void *stream); /* 0x4194A0 */
game::roles::piles::CAnyWherePileRole *CC_THISCALL S4R_CAnyWherePileRole_ConstructForLoad(game::roles::piles::CAnyWherePileRole *self, void *stream); /* 0x419320 (ret 4; returns this) */

#endif
