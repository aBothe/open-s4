/* game/roles/buildings/CEyeCatcherRole.hpp - the eye catcher's building role (RTTI CEyeCatcherRole, vtable 0x5C498C), see
   game/roles/IBuildingRole.hpp for the shared layer. The object size is not confirmed (the field found is +0x178; the
   constructor is not found yet).
   Rebuilt here: the type id (slot 0), the kind (slot 28), the scalar deleting destructor (slot 2) and its body 0x425990, the
   type entry setter (slot 7, 0x42FA20), the empty slots 3, 17, 23, and the constant slots 10, 11, 13, 14.
   The dump (slot 1, 0x42F9F0), slot 5 (0x42FAA0), slot 6 (0x42FA60) and slot 22 (0x42FB40, the statistics writer) are rebuilt too.
   The base slots (4, 8, 9, 12, 15, 16, 18, 19, 20, 21, 24 to 27, 29 to 31) are the IBuildingRole ones. */
#ifndef S4R_CEYECATCHERROLE_HPP
#define S4R_CEYECATCHERROLE_HPP

#include "game/info/CBuildingInfoEx.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/roles/IBuildingRole.hpp"

/* CEyeCatcherRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CEyeCatcherRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CEyeCatcherRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CEyeCatcherRole(Created created) : IBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { NoOpSlot3(static_cast<int>(reinterpret_cast<uintptr_t>(building))); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetTypeEntry(reinterpret_cast<game::simulation::CBuilding *>(object)); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrueSlot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnFalseSlot13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(ReturnFalseSlot14(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static uint32_t &StatDword4() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0x4u)); } /* +4 of the block at 0x794648: cleared */
    static uint8_t &StatByteB() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0xBu)); } /* +0xB of the block at 0x794648: cleared (guess) */
    static uint8_t &StatByteC() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0xCu)); } /* +0xC of the block at 0x794648: 1 (guess) */
    static uint8_t &StatFootprint() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0x11u)); } /* +0x11: the footprint byte 0x1DE */
    static uint8_t &StatFreeCount() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0x13u)); } /* +0x13: FreeCount() of the residence (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::eyeCatcherRole; } /* the role's type id (slot 0) */

    /* The statistics block of slot 22 (0x794648, the event's lParam); the names are guesses from the writes. Its dword +4 is the
       building info record: game::info::CBuildingInfoEx::Instance().field04. The bytes at 0x794AFB and 0x794AFC belong to the site
       (CBuildingSiteRole::StatFlagB and CBuildingSiteRole::StatOwnerBit12). */
    static uint8_t &StatTypeLow() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0x8u)); } /* +8: low byte of the object's type word */
    static uint8_t &StatRace() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0x9u)); } /* +9: the object's race (low nibble of +0x20) */
    static uint8_t &StatByteA() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0xAu)); } /* +0xA: cleared */
    static uint8_t &StatByteD() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0xDu)); } /* +0xD: cleared */
    static uint8_t &StatByteE() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0xEu)); } /* +0xE: 0xFF */
    static uint8_t &StatCount0() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0xFu)); } /* +0xF: CountOf(player, type, 0) */
    static uint8_t &StatCount1() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CBuildingInfoEx::Instance()) + 0x10u)); } /* +0x10: CountOf(player, type, 1) */
    /* the vtable of the class (RTTI CEyeCatcherRole); the load constructor stores it */
    /* 0x42F970 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) first, then the vptr and the version (must be 1). */
    CEyeCatcherRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x425930 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628AA8) */
    int TypeId() override;

    /* 0x425920 (thiscall, no arguments; ret 0): virtual slot 28, the eye catcher's kind number (0x13). The name is a guess from
       the slot's use: nothing in the rebuilt code reads it */
    int Kind();

    /* 0x425970 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Runs Destruct;
       with bit 0 of the flags the block is freed (0x5AFEF6, cdecl). Returns the object. */
    CEyeCatcherRole *ScalarDeleting(unsigned flags);


    /* 0x42FA20 (thiscall, one argument: the building; ret 4): virtual slot 7. Sets the building type entry at +0x178 (the table
       at 0x68CFB0; the index is 83 times the low nibble of the building's byte at +0x20, plus its word at +0x0C; an entry is 848
       bytes). */
    void SetTypeEntry(game::simulation::CBuilding *building);

    /* 0x42FA90 (thiscall, one argument; ret 4): virtual slot 3, empty */
    void NoOpSlot3(int unused);

    /* 0x425940 and 0x425950 (thiscall, no arguments; ret 0): virtual slots 10 and 11, return true (mov al, 1) */
    bool ReturnTrueSlot10();
    bool ReturnTrueSlot11();

    /* 0x4258F0 and 0x425900 (thiscall, one argument; ret 4): virtual slots 13 and 14, return false */
    bool ReturnFalseSlot13(int unused);
    bool ReturnFalseSlot14(int unused);

    /* 0x425910 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOpSlot17(int unused);

    /* 0x42F9F0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump), then
       " 1 " (the constant 1 as an unsigned) */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x425960 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOpSlot23(int a, int b);

    /* 0x42FAA0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
       object, the building image into the out block (0x586370), then, when the level is set, the level's resource image
       (0x586770) into the out block at +0x68 and +0x6C and the words at +0x168 and +0x16A into +0x70 and +0x74 */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x42FA60 (thiscall, one argument: the object; ret 4): virtual slot 6. Calls 0x42A160 with the object, then, when bit 9 of the
       object's word at +0x14 is set, calls the role's own slot 22 with the object and 0 */
    void Slot6(game::simulation::ObjectBase *object);

    /* 0x42FB40 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22, the statistics writer. Fills the
       statistics block at 0x794648 from the object and sends the event 0x25C (flag low byte not zero) or 0x25A (zero) with
       lParam 0x794648 to the event engine. The role itself is not read. See the .cpp */
    void Slot22(game::simulation::ObjectBase *object, uint8_t flag);

    /* the fields after the base (IBuildingRole ends at 0x178) */
    void *typeEntry;            /* +0x178: the building type's entry of the table at 0x68CFB0 (set by SetTypeEntry) */
};

static_assert(offsetof(CEyeCatcherRole, typeEntry) == 0x178, "typeEntry");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CEyeCatcherRole_TypeId(game::roles::buildings::CEyeCatcherRole *self);
int CC_THISCALL S4R_CEyeCatcherRole_Kind(game::roles::buildings::CEyeCatcherRole *self);
game::roles::buildings::CEyeCatcherRole *CC_THISCALL S4R_CEyeCatcherRole_ScalarDeleting(game::roles::buildings::CEyeCatcherRole *self, unsigned flags);
void CC_THISCALL S4R_CEyeCatcherRole_Destruct(game::roles::buildings::CEyeCatcherRole *self);
void CC_THISCALL S4R_CEyeCatcherRole_Dump(game::roles::buildings::CEyeCatcherRole *self, void *stream);
void CC_THISCALL S4R_CEyeCatcherRole_SetTypeEntry(game::roles::buildings::CEyeCatcherRole *self, game::simulation::CBuilding *building);
void CC_THISCALL S4R_CEyeCatcherRole_NoOpSlot3(game::roles::buildings::CEyeCatcherRole *self, int unused);
uint8_t CC_THISCALL S4R_CEyeCatcherRole_ReturnTrueSlot10(game::roles::buildings::CEyeCatcherRole *self);
uint8_t CC_THISCALL S4R_CEyeCatcherRole_ReturnTrueSlot11(game::roles::buildings::CEyeCatcherRole *self);
uint8_t CC_THISCALL S4R_CEyeCatcherRole_ReturnFalseSlot13(game::roles::buildings::CEyeCatcherRole *self, int unused);
uint8_t CC_THISCALL S4R_CEyeCatcherRole_ReturnFalseSlot14(game::roles::buildings::CEyeCatcherRole *self, int unused);
void CC_THISCALL S4R_CEyeCatcherRole_NoOpSlot17(game::roles::buildings::CEyeCatcherRole *self, int unused);
void CC_THISCALL S4R_CEyeCatcherRole_NoOpSlot23(game::roles::buildings::CEyeCatcherRole *self, int a, int b);
void CC_THISCALL S4R_CEyeCatcherRole_StepAndDraw(game::roles::buildings::CEyeCatcherRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CEyeCatcherRole_Slot6(game::roles::buildings::CEyeCatcherRole *self, game::simulation::ObjectBase *object);
void CC_THISCALL S4R_CEyeCatcherRole_Slot22(game::roles::buildings::CEyeCatcherRole *self, game::simulation::ObjectBase *object, uint8_t flag); /* 0x42FB40 (ret 8) */

game::roles::buildings::CEyeCatcherRole *CC_THISCALL S4R_CEyeCatcherRole_ConstructForLoad(game::roles::buildings::CEyeCatcherRole *self, void *stream); /* 0x42F970 (ret 4; returns this) */

#endif
