/* game/roles/piles/CAnyWherePileRole.hpp - the any-where pile role (RTTI CAnyWherePileRole, vtable 0x5C36B4), see IPileRole.
   The object is 8 bytes (the factory case at 0x41B2E0 allocates 8 and stores the vtable): the IPileRole part (the vtable,
   the word at +0x04 that the save and the load use) and two padding bytes. The role has no field of its own.
   Rebuilt: TypeId (slot 0, 0x419460), slot 4 (0x419550, KillPile of the pile's id), slot 9 (0x4194D0, the attach),
   slot 10 (0x419530), slot 12 (0x419570), slot 13 (0x419590), slots 15, 16, 17 (no-ops at 0x419430, 0x419440, 0x419450),
   slot 18 (0x4195B0, forwards to 0x41C050) and the scalar deleting destructor (slot 19, 0x419470).
   Also rebuilt: the debug dump (slot 1, 0x4194A0, Dump).
   Also rebuilt: the load constructor (0x419320, the factory's stream case). */
#ifndef S4R_CANYWHEREPILEROLE_HPP
#define S4R_CANYWHEREPILEROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IPileRole.hpp"

/* CAnyWherePileRole.cpp */

namespace game {
namespace simulation {
class CPile;
}
namespace roles {
namespace piles {

class CAnyWherePileRole : public IPileRole {
public:
    static int &GlobalTypeId() { return GAME_VAR(int, EXE_ADDRESS(0x006276C4)); } /* the role's type id (slot 0) */
    /* the vtable of the class (RTTI CAnyWherePileRole); the factory case 0x41B2E0 stores it */
    static inline const uintptr_t kVtable = EXE_ADDRESS(0x005C36B4);

    /* 0x419320 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (the factory's stream case). The base
       part IPileRole::LoadBase (0x41BE40) first, then the vptr and the version (must be 1). */
    CAnyWherePileRole *ConstructForLoad(msvc6::IStream &stream);

    /* 0x419460 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x6276C4) */
    int TypeId();

    /* 0x419550 (thiscall, one argument: the object, read from the stack, not this; ret 4): virtual slot 4. Replaces the
       base step of IPileRole: returns CPileManager::KillPile (0x41B5E0) of the object's id (the word at +0x08) */
    uint32_t Slot4Lookup(game::simulation::ObjectBase *obj);

    /* 0x4194D0 (thiscall, one argument: the pile; ret 4): virtual slot 9, the attach of an any-where role to its pile.
       Calls the interface attach, the pile's slot 26, sets the pile's field14 bit 0x100 and roleType 3 and flag50 1, then
       asks the pile's slot 10: nonzero -> pile->0x41A690(-1, 0) and RegisterForLogicUpdate(0x1F); zero -> CPileManager::KillPile
       0x41B5E0 of this role's word at +0x04 (the result is not used). */
    void Attach(game::simulation::CPile *pile);

    /* 0x419530 (thiscall, one argument: the pile; ret 4): virtual slot 10. pile->0x41AA00(), then RegisterForLogicUpdate(0x1F) */
    void Slot10(game::simulation::CPile *pile);

    /* 0x419570 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 12. pile->0x41A690(-1, value) */
    void Slot12(game::simulation::CPile *pile, int value);

    /* 0x419590 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 13. pile->0x41AA50(value); returns false */
    uint8_t Slot13(game::simulation::CPile *pile, int value);

    /* 0x419430 (thiscall, two arguments, ret 8): virtual slot 15, no work (the arguments are not read) */
    void Slot15(void *a, void *b);

    /* 0x419440 (thiscall, one argument; ret 4): virtual slot 16, no work */
    void Slot16(void *a);

    /* 0x419450 (thiscall, one argument; ret 4): virtual slot 17, no work */
    void Slot17(void *a);

    /* 0x4193A0 (thiscall, one argument, unused; ret 4): virtual slot 7, no work. The same stub as the slot 7 of the
       deliver and building-site roles (the name is a guess from the slot) */
    void NoOpSlot7(void *a);
    /* 0x4193B0 (thiscall, one argument, unused; ret 4): virtual slot 8, no work. The same stub as the slot 8 of the
       deliver and building-site roles (the name is a guess from the slot) */
    void NoOpSlot8(void *a);

    /* 0x4195B0 (thiscall, two arguments; ret 8): virtual slot 18. Forwards both arguments to 0x41C050 (thiscall, ret 8) and
       returns its result (eax) */
    uint32_t Slot18(void *a, void *b);

    /* 0x419470 (thiscall, one argument: the flags; ret 4): virtual slot 19, the scalar deleting destructor. The vtable becomes
       the interface's (0x419490 stores 0x5C3708), then with bit 0 of the flags the block is freed through 0x5AFEF6. */
    CAnyWherePileRole *ScalarDeleting(uint8_t flags);

    /* 0x4194A0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. IPileRole::Dump, then ' ' 1 ' ' */
    void Dump(msvc6::OStream &os);

    /* the 2 bytes after the IPileRole part (the IPileRole part is 6 bytes; the object is 8 bytes) */
    char pad6[2];
};

/* the class adds a field to IPileRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CAnyWherePileRole, pad6) == 0x06, "pad6");
#pragma clang diagnostic pop
static_assert(sizeof(CAnyWherePileRole) == 0x08, "the any-where role object is 8 bytes");

}
}
}

/* the hook entries (thiscall; the object argument of the slots that take a pile is the stack argument, not this) */
int CC_THISCALL S4R_CAnyWherePileRole_TypeId(game::roles::piles::CAnyWherePileRole *self);
uint32_t CC_THISCALL S4R_CAnyWherePileRole_Slot4Lookup(game::roles::piles::CAnyWherePileRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CAnyWherePileRole_Attach(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CAnyWherePileRole_Slot10(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile);
void CC_THISCALL S4R_CAnyWherePileRole_Slot12(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int value);
uint8_t CC_THISCALL S4R_CAnyWherePileRole_Slot13(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int value);
void CC_THISCALL S4R_CAnyWherePileRole_Slot15(game::roles::piles::CAnyWherePileRole *self, void *a, void *b);
void CC_THISCALL S4R_CAnyWherePileRole_Slot16(game::roles::piles::CAnyWherePileRole *self, void *a);
void CC_THISCALL S4R_CAnyWherePileRole_Slot17(game::roles::piles::CAnyWherePileRole *self, void *a);
void CC_THISCALL S4R_CAnyWherePileRole_NoOpSlot7(game::roles::piles::CAnyWherePileRole *self, void *a);
void CC_THISCALL S4R_CAnyWherePileRole_NoOpSlot8(game::roles::piles::CAnyWherePileRole *self, void *a);
uint32_t CC_THISCALL S4R_CAnyWherePileRole_Slot18(game::roles::piles::CAnyWherePileRole *self, void *a, void *b);
game::roles::piles::CAnyWherePileRole *CC_THISCALL S4R_CAnyWherePileRole_ScalarDeleting(game::roles::piles::CAnyWherePileRole *self, uint8_t flags);
void CC_THISCALL S4R_CAnyWherePileRole_Dump(game::roles::piles::CAnyWherePileRole *self, void *stream); /* 0x4194A0 */
game::roles::piles::CAnyWherePileRole *CC_THISCALL S4R_CAnyWherePileRole_ConstructForLoad(game::roles::piles::CAnyWherePileRole *self, void *stream); /* 0x419320 (ret 4; returns this) */

#endif
