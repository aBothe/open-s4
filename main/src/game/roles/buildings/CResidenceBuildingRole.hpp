/* game/roles/buildings/CResidenceBuildingRole.hpp - the residence building role (RTTI CResidenceBuildingRole, vtable 0x5C4B18).
   The object is 0x180 bytes (the factory at 0x424F76 pushes 0x180; the base constructor 0x428D10 is the one of IBuildingRole).
   The base part ends at 0x178, so the fields below start there.
   Only the small slots are rebuilt here: the destructor (slot 2), the type and kind (slots 0 and 28), the constant slots (10, 13,
   14, 17, 23), the base step forward (slot 5), the table entry setter (slot 7) and the dump (slot 1, 0x4374E0), slot 3 (0x437690), slot 11 (0x437930) and slot 6 (0x437540). Still original:
   slot 22 (0x437970) is rebuilt too (see the .cpp). Also rebuilt: the helper 0x437670 (FreeCount, called by slot 22). */
#ifndef S4R_CRESIDENCEBUILDINGROLE_HPP
#define S4R_CRESIDENCEBUILDINGROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CResidenceBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CResidenceBuildingRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CResidenceBuildingRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CResidenceBuildingRole(Created created) : IBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { RunState(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Start(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetEntry(object); }
    uint8_t VirtualSlot10() override { return ReturnTrue() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return SubtractLimitFromStatistic() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(Zero13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(Zero14(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOp17(static_cast<int>(value)); return 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOp23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::residenceBuildingRole; } /* the role's type id (slot 0) */
    /* 0x425520 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor: runs Release and, with
       bit 0 of the flags, frees the block (0x5AFEF6, cdecl). Returns the object. */
    CResidenceBuildingRole *ScalarDeleting(unsigned flags);


    /* 0x4254F0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x629220) */
    int TypeId() override;

    /* 0x4254E0 (thiscall, no arguments; ret 0): virtual slot 28, the residence's kind number (0xE) */
    int Kind();

    /* 0x425500 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrue();

    /* 0x4254B0 (thiscall, one argument; ret 4): virtual slot 13, returns 0 (the argument is unused) */
    int Zero13(int unused);

    /* 0x4254C0 (thiscall, one argument; ret 4): virtual slot 14, returns 0 (the argument is unused) */
    int Zero14(int unused);

    /* 0x4254D0 (thiscall, one argument; ret 4): virtual slot 17, does nothing */
    void NoOp17(int unused);

    /* 0x425510 (thiscall, two arguments; ret 8): virtual slot 23, does nothing */
    void NoOp23(int a, int b);

    /* 0x4374E0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump,
       0x429070), then " 1 " and the byte at +0x17C as an int. */
    void Dump(io::stream::TextWriter &stream) override;
    /* 0x437450 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) runs on this, under the unwind action the base vptr store (0x41D840); then the vtable 0x5C4B18, the
       version (must be 1) and the count byte (read as a short, the low byte kept). */
    CResidenceBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x4378F0 (thiscall, two arguments: the building, an unused word; ret 8): virtual slot 5, the base step of the building
       through the virtual slot 4 (the IBuildingRole base step) */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x437630 (thiscall, one argument: the object; ret 4): virtual slot 7, sets the table entry of the object's type
       (see TypeEntryOf in the .cpp) */
    void SetEntry(game::simulation::ObjectBase *obj);

    /* 0x437930 (thiscall, no arguments; ret 0): virtual slot 11. Adds the negated limit of the type entry (dword at +0x1F0) to the
       statistic of the owner's group: the owner is the object at the id in this+6, its group is byte +0x20 >> 4, and the record
       is CStatistic::AddToRecordA04 on the global at 0x795938. Returns true. */
    bool SubtractLimitFromStatistic();

    /* 0x437540 (thiscall, one argument: the object; ret 4): virtual slot 6, the start of the building (the base init, active = 3,
       the counter = 0, the statistic gets the entry's limit, the eco sector count and step, the logic update). */
    void Start(game::simulation::ObjectBase *obj);

    /* 0x437690 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine of the residence (state 2 counts flag05 up
       to the entry's byte at +0x1E0; state 3 places the settlers while the counter is below the limit). */
    void RunState(game::simulation::ObjectBase *obj);

    /* 0x437970 (thiscall, two arguments: the object and the flag (only its low byte is read); ret 8): virtual slot 22. Writes the
       residence's state to the info record CBuildingInfoEx (0x794648) and sends the event 0x25C (flag not zero) or 0x25A with that
       record as lParam (see the .cpp) */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* 0x437670 (thiscall, no arguments; ret 0; not virtual): the residence's free count, max(0, the type entry's limit (dword at +0x1F0)
       minus the count byte at +0x17C). Called by slot 22 and, through its address, by the eco manager. */
    int32_t FreeCount();

    /* the fields after the IBuildingRole part (its size is 0x178) */
    ::game::buildings::BuildingFootprint *typeEntry;     /* +0x178: the building type table entry of the object (set by SetEntry; 0x350 bytes each) */
    uint8_t  count;         /* +0x17C: the residence's counter (compared with the entry's limit at +0x1F0 by the original code) */
    char     pad17D[0x180 - 0x17D];
};

/* the class adds fields to IBuildingRole, so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CResidenceBuildingRole, typeEntry) == 0x178, "typeEntry");
static_assert(offsetof(CResidenceBuildingRole, count) == 0x17C, "count");
#pragma clang diagnostic pop
static_assert(sizeof(CResidenceBuildingRole) == 0x180, "the residence object is 0x180 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
game::roles::buildings::CResidenceBuildingRole *CC_THISCALL S4R_CResidenceBuildingRole_ScalarDeleting(game::roles::buildings::CResidenceBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_CResidenceBuildingRole_Release(game::roles::buildings::CResidenceBuildingRole *self);
int CC_THISCALL S4R_CResidenceBuildingRole_TypeId(game::roles::buildings::CResidenceBuildingRole *self);
int CC_THISCALL S4R_CResidenceBuildingRole_Kind(game::roles::buildings::CResidenceBuildingRole *self);
uint8_t CC_THISCALL S4R_CResidenceBuildingRole_ReturnTrue(game::roles::buildings::CResidenceBuildingRole *self);
int CC_THISCALL S4R_CResidenceBuildingRole_Zero13(game::roles::buildings::CResidenceBuildingRole *self, int unused);
int CC_THISCALL S4R_CResidenceBuildingRole_Zero14(game::roles::buildings::CResidenceBuildingRole *self, int unused);
void CC_THISCALL S4R_CResidenceBuildingRole_NoOp17(game::roles::buildings::CResidenceBuildingRole *self, int unused);
void CC_THISCALL S4R_CResidenceBuildingRole_NoOp23(game::roles::buildings::CResidenceBuildingRole *self, int a, int b);
void CC_THISCALL S4R_CResidenceBuildingRole_Slot22(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x437970 */
void CC_THISCALL S4R_CResidenceBuildingRole_StepAndDraw(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
game::roles::buildings::CResidenceBuildingRole *CC_THISCALL S4R_CResidenceBuildingRole_ConstructForLoad(game::roles::buildings::CResidenceBuildingRole *self, void *stream); /* 0x437450 (thiscall, ret 4) */
void CC_THISCALL S4R_CResidenceBuildingRole_Dump(game::roles::buildings::CResidenceBuildingRole *self, void *stream);
void CC_THISCALL S4R_CResidenceBuildingRole_SetEntry(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj);
uint8_t CC_THISCALL S4R_CResidenceBuildingRole_SubtractLimitFromStatistic(game::roles::buildings::CResidenceBuildingRole *self);
void CC_THISCALL S4R_CResidenceBuildingRole_Start(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CResidenceBuildingRole_RunState(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj);
int32_t CC_THISCALL S4R_CResidenceBuildingRole_FreeCount(game::roles::buildings::CResidenceBuildingRole *self); /* 0x437670 (ret 0) */

#endif
