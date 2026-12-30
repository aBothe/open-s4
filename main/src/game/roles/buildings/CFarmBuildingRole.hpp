/* game/roles/buildings/CFarmBuildingRole.hpp - the farm building role (RTTI CFarmBuildingRole, vtable 0x5C4CA4), derived from
   IBuildingRole (game/roles/IBuildingRole.hpp). The factory (the caller of the constructor 0x428D10 at 0x424DCC) allocates
   0x180 bytes; the object is 0x180 bytes (the size is from that allocation, not otherwise confirmed).
   Rebuilt here: the scalar deleting destructor (slot 2, 0x4256C0) and its body (0x4256E0), slot 0 (type id), slot 10, 11,
   13, 14, 17, 18, 23 and 28. Also rebuilt: the dump (slot 1, 0x42FD70) and the footprint lookup (slot 7, 0x42FDD0).
   Also rebuilt: slots 3 (0x42FFC0, Step: the state machine), 5 (0x4302A0), 6 (0x42FE10), 19 (0x42FF50) and 22 (0x430310). Still
   original: the stream loader (0x42FCF0, sets the vptr and reads the stream) and the shared slots of the interface.

   Fields of its own (after the interface's 0x178 bytes):
     +0x178 footprint: the footprint record of the object (slot 7), from the table at 0x68CFB0 (848-byte records)
     +0x17C objectId: the object id (word) read by slot 14 and used as an index of the object table by slots 18 and 19
            (the name is a guess from that use) */
#ifndef S4R_CFARMBUILDINGROLE_HPP
#define S4R_CFARMBUILDINGROLE_HPP

#include "game/info/CResourceCollectorInfo.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/roles/IBuildingRole.hpp"

/* CFarmBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CFarmBuildingRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CFarmBuildingRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CFarmBuildingRole(Created created) : IBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Step(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SelectFootprint(object); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrueSlot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZeroSlot13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(ObjectId(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    void VirtualSlot18(int32_t value, uint8_t set) override { SetObjectFlag10(static_cast<int>(value), set); }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, static_cast<int>(id)) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(ReturnConstSlot28()); }

    static uint8_t &StatTypeLow() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0x8u)); } /* +8 of the block at 0x793F20: low byte of the object's type word */
    static uint8_t &StatRace() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0x9u)); } /* +9: the object's race */
    static uint8_t &StatByteA() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0xAu)); } /* +0xA: the hasTarget value (guess) */
    static uint8_t &StatByteB() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0xBu)); } /* +0xB: set to 1 */
    static uint8_t &StatWorking() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0xCu)); } /* +0xC: the object's working flag */
    static uint8_t &StatByteD() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0xDu)); } /* +0xD: set to 1 */
    static uint8_t &StatByteE() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0xEu)); } /* +0xE: 0xFF (gather only) */
    static uint8_t &StatCount0() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0xFu)); } /* +0xF: CountOf(player, kind, 0) */
    static uint8_t &StatCount1() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0x10u)); } /* +0x10: CountOf(player, kind, 1) */
    static uint8_t &StatFootprint() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0x11u)); } /* +0x11: the footprint byte 0x1DE */
    static uint8_t &StatSlot15() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0x14u)); } /* +0x14: slot 15 of the target (guess) */
    static uint8_t &StatSlot10() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::Instance()) + 0x15u)); } /* +0x15: slot 10 of the target (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::farmBuildingRole; } /* the role's type id (slot 0) */
    /* 0x4256C0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2, the scalar deleting
       destructor. Runs DestructorBody, then frees the block when bit 0 of the flags is set. */
    game::roles::IBuildingRole *ScalarDeleting(unsigned flags);


    /* 0x425680 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628AAC) */
    int TypeId() override;

    /* 0x425690 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x4256A0 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    /* 0x4302A0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;
    bool ReturnTrueSlot11();

    /* 0x42FFC0 (thiscall, one argument: the object; ret 4): virtual slot 3, the step of the farm (the state machine of +0x04:
       1 acquire, 2 count, 3 work on the object of objectId). See the .cpp */
    void Step(game::simulation::ObjectBase *obj);

    /* 0x42FD70 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump, 0x429070),
       then " 1 " and the word objectId (+0x17C, unsigned). */
    void Dump(io::stream::TextWriter &stream) override;
    /* 0x42FCE0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) runs on this, under the unwind action the base vptr store (0x41D840); then the vtable 0x5C4CA4, the
       version (must be 1) and the word objectId. */
    CFarmBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x425640 (thiscall, one argument; ret 4): virtual slot 13, returns 0 */
    int ReturnZeroSlot13(int unused);

    /* 0x425650 (thiscall, one argument; ret 4): virtual slot 14, returns the object id (the word at +0x17C) */
    unsigned ObjectId(int unused);

    /* 0x425660 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOpSlot17(int unused);

    /* 0x4256B0 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOpSlot23(int a, int b);

    /* 0x430480 (thiscall, two arguments: an unused int, the flag byte; ret 8): virtual slot 18. The object of the table entry
       objectId (CObjectList) gets the bit 0x10 of its flags (field14, +0x14) set when the byte is not zero, cleared otherwise */
    void SetObjectFlag10(int unused, uint8_t set);

    /* 0x425670 (thiscall, no arguments; ret 0): virtual slot 28, returns 8 */
    int ReturnConstSlot28();

    /* 0x42FDD0 (thiscall, one argument: the object; ret 4): virtual slot 7, the footprint record of the object: the record
       of the table at 0x68CFB0 at index 83 * (byte +0x20 & 0xF) + word +0xC (the record is 848 bytes), stored at +0x178 */
    void SelectFootprint(game::simulation::ObjectBase *obj);

    /* 0x42FE10 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the farm (see the .cpp) */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x42FF50 (thiscall, two arguments: the object and the object id; ret 8): virtual slot 19 (see the .cpp) */
    bool Slot19(game::simulation::ObjectBase *obj, int id);

    /* 0x430310 (thiscall, two arguments: the object and the flag (only its low byte is read); ret 8): virtual slot 22. Writes the
       farm's state to the info record CResourceCollectorInfo (0x793F20) and sends the event 0x25C (flag not zero) or 0x25A with that
       record as lParam (see the .cpp) */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* the fields of its own (see the header comment) */
    uint8_t   *footprint;    /* +0x178: the footprint record of the object (slot 7) */
    uint16_t  objectId;      /* +0x17C: the object id (the name is a guess) */
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CFarmBuildingRole, footprint) == 0x178, "footprint");
static_assert(offsetof(CFarmBuildingRole, objectId) == 0x17C, "objectId");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall) */
game::roles::buildings::CFarmBuildingRole *CC_THISCALL S4R_CFarmBuildingRole_ConstructForLoad(game::roles::buildings::CFarmBuildingRole *self, void *stream); /* 0x42FCE0 (thiscall, ret 4) */
void CC_THISCALL S4R_CFarmBuildingRole_Dump(game::roles::buildings::CFarmBuildingRole *self, void *stream);
game::roles::IBuildingRole *CC_THISCALL S4R_CFarmBuildingRole_ScalarDeleting(game::roles::buildings::CFarmBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_CFarmBuildingRole_DestructorBody(game::roles::buildings::CFarmBuildingRole *self);
int CC_THISCALL S4R_CFarmBuildingRole_TypeId(game::roles::buildings::CFarmBuildingRole *self);
uint8_t CC_THISCALL S4R_CFarmBuildingRole_ReturnTrueSlot10(game::roles::buildings::CFarmBuildingRole *self);
void CC_THISCALL S4R_CFarmBuildingRole_StepAndDraw(game::roles::buildings::CFarmBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
uint8_t CC_THISCALL S4R_CFarmBuildingRole_ReturnTrueSlot11(game::roles::buildings::CFarmBuildingRole *self);
int CC_THISCALL S4R_CFarmBuildingRole_ReturnZeroSlot13(game::roles::buildings::CFarmBuildingRole *self, int unused);
unsigned CC_THISCALL S4R_CFarmBuildingRole_ObjectId(game::roles::buildings::CFarmBuildingRole *self, int unused);
void CC_THISCALL S4R_CFarmBuildingRole_NoOpSlot17(game::roles::buildings::CFarmBuildingRole *self, int unused);
void CC_THISCALL S4R_CFarmBuildingRole_NoOpSlot23(game::roles::buildings::CFarmBuildingRole *self, int a, int b);
void CC_THISCALL S4R_CFarmBuildingRole_SetObjectFlag10(game::roles::buildings::CFarmBuildingRole *self, int unused, uint8_t set);
int CC_THISCALL S4R_CFarmBuildingRole_ReturnConstSlot28(game::roles::buildings::CFarmBuildingRole *self);
void CC_THISCALL S4R_CFarmBuildingRole_SelectFootprint(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CFarmBuildingRole_Slot6(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x42FE10 */
uint8_t CC_THISCALL S4R_CFarmBuildingRole_Slot19(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj, int id); /* 0x42FF50 */
void CC_THISCALL S4R_CFarmBuildingRole_Slot22(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x430310 */
void CC_THISCALL S4R_CFarmBuildingRole_Step(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x42FFC0 */

#endif
