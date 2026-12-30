/* game/roles/buildings/CLookoutTowerRole.hpp - the lookout tower's building role (RTTI CLookoutTowerRole, vtable 0x5C4C20),
   derived from IBuildingRole. The object is 0x180 bytes (the factory at 0x424E0F pushes 0x180): the 0x178 bytes of
   IBuildingRole, then the two fields below.
   Rebuilt here: the vtable slots of the class's own (0x425720 to 0x425770, 0x4256F0, 0x425700, 0x425710, 0x425740,
   0x425750, 0x425760, 0x430D30, 0x430D90, 0x430DD0, 0x430E10, 0x430E30, 0x430F30).
   Also rebuilt: slot 22 (0x430F80, the event of the kind and counts; its EH frame has no catch block and is not reproduced).
   Not rebuilt: the stream constructor (0x430CA0) and the factory (0x424E0F, the caller's allocation). */
#ifndef S4R_CLOOKOUTTOWERROLE_HPP
#define S4R_CLOOKOUTTOWERROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CLookoutTowerRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CLookoutTowerRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CLookoutTowerRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CLookoutTowerRole(Created created) : IBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { RunState(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Start(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetEntry(object); }
    uint8_t VirtualSlot10() override { return ReturnTrue() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrue11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZero13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(ReturnZero14(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOp17(static_cast<int>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return StartTask(object, static_cast<int>(id)) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<int>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOp23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::lookoutTowerRole; } /* the role's type id (slot 0) */
    /* 0x425730 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628AB4) */
    int TypeId() override;

    /* 0x425720 (thiscall, no arguments; ret 0): virtual slot 28, the lookout tower's kind number (9) */
    int Kind();

    /* 0x430D30 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump: the base dump, then the constant 1
       and the flag at +0x17C */
    void Dump(io::stream::TextWriter &stream) override;
    /* 0x430CA0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) runs on this, under the unwind action the base vptr store (0x41D840); then the vtable 0x5C4C20, the
       version (must be 1) and the bool enemySighted. */
    CLookoutTowerRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x425770 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Sets the vptr to
       IBuildingRole (0x5C4244); with bit 0 of the flags the block is freed. Returns the object. */
    IBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x430E30 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine of the lookout (states 1 and 3,
       other states go to 3). */
    void RunState(game::simulation::ObjectBase *obj);

    /* 0x430F30 (thiscall, two arguments: the object and a value; ret 8): virtual slot 5, one animation step: the base step
       of the object (slot 4), the job counters of the job table at +0x4C (0x586370), then 0x429930 */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x430DD0 (thiscall, one argument: the object; ret 4): virtual slot 6, the start of the role: active = 1, the object's
       task 2, the flag at +0x17C = 0, and slot 22 when the object has the flag 0x200 */
    void Start(game::simulation::ObjectBase *obj);

    /* 0x430D90 (thiscall, one argument: the object; ret 4): virtual slot 7, the building-type entry of the object (see the .cpp) */
    void SetEntry(game::simulation::ObjectBase *obj);

    /* 0x430E10 (thiscall, two arguments: the object and an unused value; ret 8; returns true): virtual slot 19 */
    bool StartTask(game::simulation::ObjectBase *obj, int unused);

    /* 0x425740 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
    bool ReturnTrue();

    /* 0x425750 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
    bool ReturnTrue11();

    /* 0x4256F0 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
    int ReturnZero13(int unused);

    /* 0x425700 (thiscall, one argument; ret 4; returns 0): virtual slot 14 */
    int ReturnZero14(int unused);

    /* 0x425710 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOp17(int unused);

    /* 0x425760 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOp23(int a, int b);

    /* 0x430F80 (thiscall, two arguments: the object and the flag; ret 8; returns the event engine's answer in al): virtual slot 22.
       Stores the object's kind, type and owner data, the building counts (CBuildingLists::CountOf, modes 0 and 1), byte +0x1D and,
       when byte +0x1D is set, the entry's byte +0x1DE in the globals at 0x794648 to 0x794659; then an event (type 0x25C when the flag
       is set, else 0x25A; lParam 0x794648) goes to the event engine. The EH frame (0x5B2A69, no catch block) is not reproduced. */
    uint8_t Slot22(game::simulation::ObjectBase *obj, int flag);

    /* the fields after the building role's 0x178 bytes */
    ::game::buildings::BuildingFootprint *entry;      /* +0x178: the building-type entry of the object, set by SetEntry (table 0x68CFB0, 0x350 bytes each) */
    uint8_t   enemySighted;    /* +0x17C: 1 while the tower has raised the alarm for an enemy in its area: set by RunState when it raises it, cleared by Start and when no enemy is in the area */
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CLookoutTowerRole, entry) == 0x178, "entry");
static_assert(offsetof(CLookoutTowerRole, enemySighted) == 0x17C, "enemySighted");
#pragma clang diagnostic pop
static_assert(sizeof(CLookoutTowerRole) == 0x180, "the lookout tower role is 0x180 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CLookoutTowerRole_TypeId(game::roles::buildings::CLookoutTowerRole *self);
int CC_THISCALL S4R_CLookoutTowerRole_Kind(game::roles::buildings::CLookoutTowerRole *self);
game::roles::buildings::CLookoutTowerRole *CC_THISCALL S4R_CLookoutTowerRole_ConstructForLoad(game::roles::buildings::CLookoutTowerRole *self, void *stream); /* 0x430CA0 (thiscall, ret 4) */
void CC_THISCALL S4R_CLookoutTowerRole_Dump(game::roles::buildings::CLookoutTowerRole *self, void *stream);
game::roles::IBuildingRole *CC_THISCALL S4R_CLookoutTowerRole_ScalarDeleting(game::roles::buildings::CLookoutTowerRole *self, unsigned flags);
void CC_THISCALL S4R_CLookoutTowerRole_RunState(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CLookoutTowerRole_StepAndDraw(game::roles::buildings::CLookoutTowerRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CLookoutTowerRole_Start(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CLookoutTowerRole_SetEntry(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj);
uint8_t CC_THISCALL S4R_CLookoutTowerRole_StartTask(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj, int unused);
uint8_t CC_THISCALL S4R_CLookoutTowerRole_ReturnTrue(game::roles::buildings::CLookoutTowerRole *self);
uint8_t CC_THISCALL S4R_CLookoutTowerRole_ReturnTrue11(game::roles::buildings::CLookoutTowerRole *self);
int CC_THISCALL S4R_CLookoutTowerRole_ReturnZero13(game::roles::buildings::CLookoutTowerRole *self, int unused);
int CC_THISCALL S4R_CLookoutTowerRole_ReturnZero14(game::roles::buildings::CLookoutTowerRole *self, int unused);
void CC_THISCALL S4R_CLookoutTowerRole_NoOp17(game::roles::buildings::CLookoutTowerRole *self, int unused);
void CC_THISCALL S4R_CLookoutTowerRole_NoOp23(game::roles::buildings::CLookoutTowerRole *self, int a, int b);
uint8_t CC_THISCALL S4R_CLookoutTowerRole_Slot22(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj, int flag); /* 0x430F80 */

#endif
