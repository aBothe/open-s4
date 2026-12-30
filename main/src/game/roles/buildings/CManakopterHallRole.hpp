/* game/roles/buildings/CManakopterHallRole.hpp - the manakopter hall's building role (RTTI CManakopterHallRole, vtable 0x5C5A6C), a
   building role derived from IBuildingRole (game/roles/IBuildingRole.hpp). The object is the 0x178 bytes of IBuildingRole plus the
   field below. The object is created by the building code (not rebuilt here; the size is not confirmed: the constructor 0x431780
   stores fields up to +0x194).

   Rebuilt here (vtable slot, address): 0 (0x4314A0) type id, 2 (0x431510) scalar deleting destructor, 7 (0x431740) table entry,
   10 (0x4314E0) and 11 (0x4314F0) return true, 13 (0x4314B0) and 14 (0x4314C0) return zero, 23 (0x431500) no-op, 28 (0x4314D0)
   constant. Plus the destructor body (0x431620, not a slot: it stores the IBuildingRole vptr).

   Rebuilt and hooked: slot 6 (0x431780, Setup), slot 17 (0x431AA0, OnGoodTeleported), slot 19 (0x4317E0, ReturnFalse19).
   Also rebuilt: slot 5 (0x431A10, the job counters and the building image).
   Also rebuilt: slot 1 (0x431630, the debug dump), slot 3 (0x4317F0, Step).
   Not rebuilt (original code): slot 22 (0x431A90). Slots 4, 8, 9, 12, 15, 16, 18, 20, 21, 24-27, 29-31 are the interface's (IBuildingRole). */
#ifndef S4R_CMANAKOPTERHALLROLE_HPP
#define S4R_CMANAKOPTERHALLROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "game/ai/config/CAIConfigInt.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CManakopterHallRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CManakopterHallRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CManakopterHallRole() {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Step(building); }
    void BeginRole(game::simulation::ObjectBase *object) override { Setup(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetTableEntry(object); }
    uint8_t VirtualSlot10() override { return ReturnTrue() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrue11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZero(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(ReturnZero(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { OnGoodTeleported(static_cast<int>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return ReturnFalse19(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(id)) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { NoOp22(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOp23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static uint32_t &SavedField17C() { return reinterpret_cast<uint32_t &>(::game::ai::config::CAIConfigInt::DTManakopterRequiredManaVar().m_value); } /* the global copy of field17C (guess) */
    static uint32_t &SavedCounter180() { return reinterpret_cast<uint32_t &>(::game::ai::config::CAIConfigInt::DTManakopterRequiredBoardsVar().m_value); } /* the global copy of counter180 (guess) */
    static uint32_t &SavedCounter184() { return reinterpret_cast<uint32_t &>(::game::ai::config::CAIConfigInt::DTManakopterRequiredIronVar().m_value); } /* the global copy of counter184 (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::manakopterHallRole; } /* the role's type id (slot 0) */
    /* 0x431460 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor (0x428D10, rebuilt as
       S4R_RoleBaseConstruct428D10), the vptr 0x5C5A6C at +0, and zero in the seven dwords +0x17C to +0x194. */
    explicit CManakopterHallRole(Created created);

    /* 0x4314A0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628AB8) */
    int TypeId() override;

    /* 0x431510 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor: runs the body
       (0x431620), then frees the object when bit 0 of the flags is set (game_delete, 0x5AFEF6). Returns the object. */
    CManakopterHallRole *ScalarDeleting(unsigned flags);


    /* 0x4314D0 (thiscall, no arguments; ret 0): virtual slot 28, a constant (0x15). Its meaning is not known. */
    int Kind();

    /* 0x431740 (thiscall, one argument: the object; ret 4): virtual slot 7, sets the table entry +0x178 from the object's kind
       nibble (byte +0x20 & 0xF), its word +0x0C and the table at 0x68CFB0 (entries of 0x350 bytes). Does nothing for null. */
    void SetTableEntry(game::simulation::ObjectBase *object);

    /* 0x4314E0 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrue();

    /* 0x4314F0 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    bool ReturnTrue11();

    /* 0x4314B0 (slot 13) and 0x4314C0 (slot 14) (thiscall, one argument, unused; ret 4): return zero */
    int ReturnZero(int unused);

    /* 0x431500 (thiscall, two arguments, unused; ret 8): virtual slot 23, no-op */
    void NoOp23(int a, int b);

    /* 0x431A90 (thiscall, two arguments, unused; ret 8; virtual slot 22): a no-op. The name is a guess. */
    void NoOp22(int a, int b);

    /* 0x431630 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump (IBuildingRole::Dump), then
       " 3 " and the ints at +0x188, +0x18C, +0x190, +0x194, +0x17C, +0x180 and +0x184, each between spaces. */
    void Dump(io::stream::TextWriter &os) override;
    /* 0x431530 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
       runs first; its unwind action is the base vptr store (0x41D840). Then the vptr, the version (1 to 3; else the
       invalid-map exception). A version of 3 reads field188, field18C and field190 first; 2 or more reads field194 (zeroed
       otherwise); then field17C, counter180 and counter184. */
    CManakopterHallRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x4317F0 (thiscall, one argument: the building; ret 4): virtual slot 3, the step of the hall (the name is a guess). The
       state byte +0x04 picks the branch: 2 raises the counter field17C and registers for 0x1F; 3 runs the job counters with the
       graphics counts of the two sound entries 5 and 6 (and the entry 3's count); any other state does nothing. See the .cpp. */
    void Step(game::simulation::CBuilding *building);

    /* 0x431A10 (thiscall, two arguments: the object, the out block; ret 8): virtual slot 5. Sets the rate of sound entries 5 and 6
       to 3, runs RunBaseStep, then the job counters: when the role's state byte (+4) is 3, job 3 gets sound entry 3's job and
       the field194 value as its counter, else job 3's job, job 5's counter and job 6's counter are zero. Job 0 gets sound
       entry 0's job and the field17C value as its counter. Then StoreBuildingImage with the object's type as the job. */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x4317E0 (thiscall, two arguments, unused; ret 8): virtual slot 19, returns false (xor al, al) */
    bool ReturnFalse19(int a, int b);

    /* 0x431780 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup. The base step (0x42A160), the byte +0x4
       set to 2, the globals 0x72C388, 0x72C368 and 0x72C378 into +0x17C, +0x180 and +0x184, zero in +0x188 to +0x194, then
       0x470C70 with the object and 14. */
    void Setup(game::simulation::ObjectBase *object);

    /* 0x431B90 (thiscall, one argument: the building; ret 4; the result is al): the check of the hall's building; when it passes,
       active becomes 3 and the building is registered for the logic update with 1. See the .cpp. */
    uint8_t CheckBuilding(game::simulation::ObjectBase *building);

    /* 0x431C00 (thiscall, one argument: the building; ret 4; the result is al): the hall's search for a place for a building. It
       returns false when the dword of the table at 0x732BC8 for the building's player is set, when none of the three counts is
       below its global (the signed compares of CheckBuilding, inverted here), or when active is 3. Otherwise it calls the attack
       finder (the object at 0x65FE28, slot 0; thiscall with five stack arguments: the player, the table dword 0x807724 of the player,
       pointers to the point's x (the low word of +0x4C) and y (the high word, arithmetic), and 0; ret 0x14) and returns false when
       that gives non-zero. Then the counts take the three globals, CheckBuilding runs (its result is not used) and the result is
       true. The name is a guess. Callers ignore the result. */
    bool FindPlacement(game::simulation::ObjectBase *building);

    /* 0x431AA0 (thiscall, one argument: the good index; ret 4): virtual slot 17. Good 7 increments counter180, good 0x14
       increments counter184; any other index prints the trace "Shaman teleported invalid good %s to ManakopterHall."
       with the good's name pair from the table 0x5C58B8 (8 bytes per good). */
    void OnGoodTeleported(int good);

    /* 0x431B30 (thiscall, two stack arguments: the good index and the amount; ret 8): adds amount to counter180 for good 7 and to
       counter184 for good 0x14; any other good prints "Shaman teleported %d invalid goods %s to ManakopterHall." with the amount
       and the good's name pair (table 0x5C58B8, 8 bytes per good). The method name is a guess. */
    void OnGoodsTeleported(int good, uint32_t amount);

    /* the field after IBuildingRole (0x178 bytes), offset of the original */
    ::game::buildings::BuildingFootprint *tableEntry;      /* +0x178: the table entry of the object (set by SetTableEntry), a 0x350-byte record */
    uint32_t field17C;     /* +0x17C: the global 0x72C388 at the setup (slot 6; the name is not known) */
    uint32_t counter180;   /* +0x180: the global 0x72C368 at the setup; slot 17 increments it */
    uint32_t counter184;   /* +0x184: the global 0x72C378 at the setup; slot 17 increments it */
    uint32_t field188;     /* +0x188: zero after the setup (the name is not known) */
    uint32_t field18C;     /* +0x18C: zero after the setup */
    uint32_t field190;     /* +0x190: zero after the setup */
    uint32_t field194;     /* +0x194: zero after the setup */
};

/* the field offset (the class adds a field to IBuildingRole, so it is not standard layout; the offset is the original's) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CManakopterHallRole, tableEntry) == 0x178, "tableEntry");
static_assert(offsetof(CManakopterHallRole, counter180) == 0x180, "counter180");
static_assert(offsetof(CManakopterHallRole, field194) == 0x194, "field194");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CManakopterHallRole_TypeId(game::roles::buildings::CManakopterHallRole *self);
game::roles::buildings::CManakopterHallRole *CC_THISCALL S4R_CManakopterHallRole_ScalarDeleting(game::roles::buildings::CManakopterHallRole *self, unsigned flags);
void CC_THISCALL S4R_CManakopterHallRole_DestroyBody(game::roles::buildings::CManakopterHallRole *self);
int CC_THISCALL S4R_CManakopterHallRole_Kind(game::roles::buildings::CManakopterHallRole *self);
void CC_THISCALL S4R_CManakopterHallRole_SetTableEntry(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *object);
uint8_t CC_THISCALL S4R_CManakopterHallRole_ReturnTrue(game::roles::buildings::CManakopterHallRole *self);
uint8_t CC_THISCALL S4R_CManakopterHallRole_ReturnTrue11(game::roles::buildings::CManakopterHallRole *self);
int CC_THISCALL S4R_CManakopterHallRole_ReturnZero13(game::roles::buildings::CManakopterHallRole *self, int unused);
int CC_THISCALL S4R_CManakopterHallRole_ReturnZero14(game::roles::buildings::CManakopterHallRole *self, int unused);
void CC_THISCALL S4R_CManakopterHallRole_NoOp23(game::roles::buildings::CManakopterHallRole *self, int a, int b);
void CC_THISCALL S4R_CManakopterHallRole_NoOp22(game::roles::buildings::CManakopterHallRole *self, int a, int b); /* 0x431A90 */
uint8_t CC_THISCALL S4R_CManakopterHallRole_ReturnFalse19(game::roles::buildings::CManakopterHallRole *self, int a, int b);
void CC_THISCALL S4R_CManakopterHallRole_OnGoodTeleported(game::roles::buildings::CManakopterHallRole *self, int good); /* 0x431AA0 */
void CC_THISCALL S4R_CManakopterHallRole_OnGoodsTeleported(game::roles::buildings::CManakopterHallRole *self, int good, uint32_t amount); /* 0x431B30 (ret 8) */
void CC_THISCALL S4R_CManakopterHallRole_Setup(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *object); /* 0x431780 */
uint8_t CC_THISCALL S4R_CManakopterHallRole_CheckBuilding(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *building); /* 0x431B90 (ret 4) */
bool CC_THISCALL S4R_CManakopterHallRole_FindPlacement(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *building); /* 0x431C00 (ret 4) */
void CC_THISCALL S4R_CManakopterHallRole_Step(game::roles::buildings::CManakopterHallRole *self, game::simulation::CBuilding *building); /* 0x4317F0 */
void CC_THISCALL S4R_CManakopterHallRole_StepAndDraw(game::roles::buildings::CManakopterHallRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x431A10 */
void CC_THISCALL S4R_CManakopterHallRole_Dump(game::roles::buildings::CManakopterHallRole *self, void *stream); /* 0x431630 */
game::roles::buildings::CManakopterHallRole *CC_THISCALL S4R_CManakopterHallRole_ConstructForLoad(game::roles::buildings::CManakopterHallRole *self, void *stream); /* 0x431530 (ret 4; returns this) */
game::roles::buildings::CManakopterHallRole *CC_THISCALL S4R_CManakopterHallRole_Construct(game::roles::buildings::CManakopterHallRole *self); /* 0x431460 */

#endif
