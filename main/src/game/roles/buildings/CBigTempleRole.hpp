/* game/roles/buildings/CBigTempleRole.hpp - the big temple's building role (RTTI CBigTempleRole, vtable 0x5C44F4), derived
   from IBuildingRole. The object is 0x180 bytes (the factory at 0x425075 pushes 0x180): the 0x178 bytes of IBuildingRole,
   then the two fields below.
   Rebuilt here: slots 0, 1, 2, 3, 5, 6, 7, 10, 11, 13, 14, 17, 22, 23 and 28 (0x41E760, 0x41E7D0, 0x41E7A0, 0x41E8C0,
   0x41E9E0, 0x41E870, 0x41E830, 0x41E770, 0x41E780, 0x41E720, 0x41E730, 0x41E740, 0x41EA20, 0x41E790, 0x41E750), and the helper
   0x41E970 (StartPlacement, called by RunState).
   Not rebuilt: the stream constructor (0x41E690) and the factory (0x425075). */
#ifndef S4R_CBIGTEMPLEROLE_HPP
#define S4R_CBIGTEMPLEROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CBigTempleRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CBigTempleRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CBigTempleRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CBigTempleRole(Created created) : IBuildingRole(created)
    {
        orders17C = 0;
    }
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { RunState(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Start(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetEntry(object); }
    uint8_t VirtualSlot10() override { return ReturnTrue() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrue11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZero13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(ReturnZero14(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOp17(static_cast<int>(value)); return 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<int>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOp23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::bigTempleRole; } /* the role's type id (slot 0) */
    /* 0x41E760 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x62815C) */
    int TypeId() override;

    /* 0x41E750 (thiscall, no arguments; ret 0): virtual slot 28, the big temple's kind number (0x11) */
    int Kind();

    /* 0x41E7D0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump: the base dump, then the constant 2
       (unsigned) and the counter at +0x17C (as an int) */
    void Dump(io::stream::TextWriter &stream) override;
    /* 0x41E680 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) runs on this, under the unwind action the base vptr store (0x41D840); then the vtable 0x5C44F4 and the
       version: 1 sets orders17C to 0, 2 reads it (a short, the low byte kept), any other version throws. */
    CBigTempleRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x41E7A0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Sets the vptr to
       IBuildingRole (0x5C4244); with bit 0 of the flags the block is freed. Returns the object. */
    IBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x41E8C0 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine: state 2 counts the flag05 up to
       the entry's limit (0x1E0), state 3 places an order (StartPlacement) while the counter is below 10. */
    void RunState(game::simulation::ObjectBase *obj);

    /* 0x41E9E0 (thiscall, two arguments: the object and a value; ret 8): virtual slot 5, one animation step: the base step
       of the object (slot 4) and the job counters of the job table at +0x4C (0x586370) */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x41E870 (thiscall, one argument: the object; ret 4): virtual slot 6, the start of the role: active = 3, 0x4B7480 with the
       object's kind, slot 22 when the object has the flag 0x200, then the object's task 0x1F */
    void Start(game::simulation::ObjectBase *obj);

    /* 0x41E830 (thiscall, one argument: the object; ret 4): virtual slot 7, the building-type entry of the object */
    void SetEntry(game::simulation::ObjectBase *obj);

    /* 0x41E970 (thiscall, one argument: the object; ret 4): the placement helper of RunState. When the cell is free (the
       map flags at 0x681CF0 and 0x681E08 are clear) it calls 0x455370 with the object's position and counts the order. */
    void StartPlacement(game::simulation::ObjectBase *obj);

    /* 0x41E770 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
    bool ReturnTrue();

    /* 0x41E780 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
    bool ReturnTrue11();

    /* 0x41E720 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
    int ReturnZero13(int unused);

    /* 0x41E730 (thiscall, one argument; ret 4; returns 0): virtual slot 14 */
    int ReturnZero14(int unused);

    /* 0x41E740 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOp17(int unused);

    /* 0x41E790 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOp23(int a, int b);

    /* 0x41EA20 (thiscall, two arguments: the object and the flag; ret 8; returns the event engine's answer in al): virtual slot 22.
       Stores the object's kind, type and owner data, the building counts (CBuildingLists::CountOf, modes 0 and 1) and byte +0x1D
       in the globals at 0x794648 to 0x794658, then an event (type 0x25C when the flag is set, else 0x25A; lParam 0x794648) goes to
       the event engine. The EH frame (0x5B21F9, no catch block) is not reproduced. */
    uint8_t Slot22(game::simulation::ObjectBase *obj, int flag);

    /* the fields after the building role's 0x178 bytes */
    ::game::buildings::BuildingFootprint *entry;      /* +0x178: the building-type entry of the object, set by SetEntry (table 0x68CFB0, 0x350 bytes each) */
    uint8_t   orders17C;  /* +0x17C: the count of the orders placed (0 to 9); RunState places none from 10 on (name not known) */
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CBigTempleRole, entry) == 0x178, "entry");
static_assert(offsetof(CBigTempleRole, orders17C) == 0x17C, "orders17C");
#pragma clang diagnostic pop
static_assert(sizeof(CBigTempleRole) == 0x180, "the big temple role is 0x180 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CBigTempleRole_TypeId(game::roles::buildings::CBigTempleRole *self);
int CC_THISCALL S4R_CBigTempleRole_Kind(game::roles::buildings::CBigTempleRole *self);
game::roles::buildings::CBigTempleRole *CC_THISCALL S4R_CBigTempleRole_ConstructForLoad(game::roles::buildings::CBigTempleRole *self, void *stream); /* 0x41E680 (thiscall, ret 4) */
void CC_THISCALL S4R_CBigTempleRole_Dump(game::roles::buildings::CBigTempleRole *self, void *stream);
game::roles::IBuildingRole *CC_THISCALL S4R_CBigTempleRole_ScalarDeleting(game::roles::buildings::CBigTempleRole *self, unsigned flags);
void CC_THISCALL S4R_CBigTempleRole_RunState(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CBigTempleRole_StepAndDraw(game::roles::buildings::CBigTempleRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CBigTempleRole_Start(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CBigTempleRole_SetEntry(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CBigTempleRole_StartPlacement(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj);
uint8_t CC_THISCALL S4R_CBigTempleRole_ReturnTrue(game::roles::buildings::CBigTempleRole *self);
uint8_t CC_THISCALL S4R_CBigTempleRole_ReturnTrue11(game::roles::buildings::CBigTempleRole *self);
int CC_THISCALL S4R_CBigTempleRole_ReturnZero13(game::roles::buildings::CBigTempleRole *self, int unused);
int CC_THISCALL S4R_CBigTempleRole_ReturnZero14(game::roles::buildings::CBigTempleRole *self, int unused);
void CC_THISCALL S4R_CBigTempleRole_NoOp17(game::roles::buildings::CBigTempleRole *self, int unused);
void CC_THISCALL S4R_CBigTempleRole_NoOp23(game::roles::buildings::CBigTempleRole *self, int a, int b);
uint8_t CC_THISCALL S4R_CBigTempleRole_Slot22(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj, int flag); /* 0x41EA20 */

#endif
