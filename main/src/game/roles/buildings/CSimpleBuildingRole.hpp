/* game/roles/buildings/CSimpleBuildingRole.hpp - the simple building's role (RTTI CSimpleBuildingRole, vtable 0x5C4EB4), see s4.h.
   The object is 0x180 bytes (the factory at 0x424B70 pushes 0x180): the 0x178 bytes of IBuildingRole, then the fields below.
   Rebuilt here: the scalar deleting destructor (slot 2) and its body, the dump (slot 1), the type id (slot 0), the type
   setter (slot 7), and the slots that return or do nothing (10, 11, 13, 14, 17, 23, 28).
   Also rebuilt: slot 3 (0x438BF0, the state machine), slot 5 (0x4390B0), slot 6 (0x438A70, the start) and slot 22 (0x439140, the
   selection message). Also rebuilt: slot 19 (0x438B00; x87 as inline asm). Still original: the stream constructor (0x438920). */
#ifndef S4R_CSIMPLEBUILDINGROLE_HPP
#define S4R_CSIMPLEBUILDINGROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CSimpleBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CSimpleBuildingRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CSimpleBuildingRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CSimpleBuildingRole(Created created) : IBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Step(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetType(object); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrueSlot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return ReturnZeroSlot13(static_cast<int>(value)); }
    uint32_t VirtualSlot14(int32_t value) override { return ReturnZeroSlot14(static_cast<int>(value)); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, id) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(ReturnOneSlot28()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::simpleBuildingRole; } /* the role's type id (slot 0) */

    /* 0x4255D0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Runs the body, then
       frees the object (0x5AFEF6) when bit 0 of the flags is set. Returns the object. */
    CSimpleBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x438990 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump, then the constant 1, then
       the byte at +0x17C as an int, each written between the stream's spaces (" 1 " and then " " the byte " ") */
    void Dump(io::stream::TextWriter &stream) override;
    /* 0x438900 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) runs on this, under the unwind action the base vptr store (0x41D840); then the vtable 0x5C4EB4, the
       version (must be 1) and searchCooldown (read as a short, the low byte kept). */
    CSimpleBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x425590 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x6293D8) */
    int TypeId() override;

    /* 0x425580 (thiscall, no arguments; ret 0): virtual slot 28, returns 1 */
    int ReturnOneSlot28();

    /* 0x438A70 (thiscall, one argument: the object; ret 4): virtual slot 6, the start. The base step (0x42A160), the flags
       (byte +0x17C = 0, byte +0x1C = 0, active = 1), the type setter (SetType), 0x470C70 with 2, and when the object's flag 0x200
       is set the virtual slot 22 runs with (the object, 0). */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x438BF0 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine of the simple building (the state is
       the byte +0x04 of the role: 1 waits for slot 30, 2 counts the byte +0x05, 3 looks for a target). See the .cpp. */
    void Step(game::simulation::ObjectBase *obj);

    /* 0x439140 (thiscall, two arguments: the object and a flag byte; ret 8): virtual slot 22, the selection message (see the .cpp) */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* 0x438B00 (thiscall, two arguments: the building and the object id; ret 8): virtual slot 19. For a building of type 0x1B the
       settler's floats and flag 0x80000 are set. Then the target, the settler's flags, the logic-update task (0x0E or 0x1F by the type
       entry's byte 0x1E0), and the role's virtual slot 18 with (building, 0). Returns true. See the .cpp */
    bool Slot19(game::simulation::ObjectBase *obj, uint32_t id);

    /* 0x4255A0 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    /* 0x4390B0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;
    bool ReturnTrueSlot10();

    /* 0x4255B0 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    bool ReturnTrueSlot11();

    /* 0x425550 (thiscall, one argument, unused; ret 4): virtual slot 13, returns 0 */
    uint32_t ReturnZeroSlot13(int unused);

    /* 0x425560 (thiscall, one argument, unused; ret 4): virtual slot 14, returns 0 */
    uint32_t ReturnZeroSlot14(int unused);

    /* 0x425570 (thiscall, one argument, unused; ret 4): virtual slot 17, no-op */
    void NoOpSlot17(int unused);

    /* 0x4255C0 (thiscall, two arguments; ret 8): virtual slot 23, no-op */
    void NoOpSlot23(int a, int b);

    /* 0x4389F0 (thiscall, one argument: the building object; ret 4): virtual slot 7, the type setter. a = the low nibble of the
       building's byte +0x20, e = 83 * a + the building's word +0x0C; typeEntry = 0x68CFB0 + 848 * e. When the building's word
       +0x0C is 0x1B the role's dword at +0x20 becomes 0 and that is all. Otherwise kind = the entry's signed byte +0x1DE,
       idx = 11 * kind + 770 * a, and the dword at +0x20 becomes the second dword (+8) of the record that the table at 0x72E154
       (dword pointers) holds at idx. The +0x20 field is in IBuildingRole's padding, written by offset. */
    void SetType(game::simulation::ObjectBase *building);

    /* the fields after the base (0x178 bytes) */
    ::game::buildings::BuildingFootprint *typeEntry;     /* +0x178: the building type's entry of the table at 0x68CFB0 (848 bytes), set by the type setter (slot 7) */
    uint8_t  searchCooldown;       /* +0x17C: set to 10 when a neighbour search finds a settler, counted down by one per logic update
                                      (the search waits while it is not 0; the .cpp shows it) */
    char     pad17D[0x180 - 0x17D];
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(IBuildingRole) == 0x178, "IBuildingRole is 0x178 bytes");
static_assert(offsetof(CSimpleBuildingRole, typeEntry) == 0x178, "typeEntry");
static_assert(offsetof(CSimpleBuildingRole, searchCooldown) == 0x17C, "searchCooldown");
#pragma clang diagnostic pop
static_assert(sizeof(CSimpleBuildingRole) == 0x180, "the simple building role is 0x180 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
void CC_THISCALL S4R_CSimpleBuildingRole_Destruct(game::roles::buildings::CSimpleBuildingRole *self);
game::roles::buildings::CSimpleBuildingRole *CC_THISCALL S4R_CSimpleBuildingRole_ScalarDeleting(game::roles::buildings::CSimpleBuildingRole *self, unsigned flags);
game::roles::buildings::CSimpleBuildingRole *CC_THISCALL S4R_CSimpleBuildingRole_ConstructForLoad(game::roles::buildings::CSimpleBuildingRole *self, void *stream); /* 0x438900 (thiscall, ret 4) */
void CC_THISCALL S4R_CSimpleBuildingRole_Dump(game::roles::buildings::CSimpleBuildingRole *self, void *stream);
void CC_THISCALL S4R_CSimpleBuildingRole_SetType(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *building); /* 0x4389F0 */
uint8_t CC_THISCALL S4R_CSimpleBuildingRole_Slot19(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x438B00 */
int CC_THISCALL S4R_CSimpleBuildingRole_TypeId(game::roles::buildings::CSimpleBuildingRole *self);
int CC_THISCALL S4R_CSimpleBuildingRole_ReturnOneSlot28(game::roles::buildings::CSimpleBuildingRole *self);
void CC_THISCALL S4R_CSimpleBuildingRole_StepAndDraw(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CSimpleBuildingRole_Slot6(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x438A70 */
void CC_THISCALL S4R_CSimpleBuildingRole_Step(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x438BF0 */
void CC_THISCALL S4R_CSimpleBuildingRole_Slot22(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x439140 */
uint8_t CC_THISCALL S4R_CSimpleBuildingRole_ReturnTrueSlot10(game::roles::buildings::CSimpleBuildingRole *self);
uint8_t CC_THISCALL S4R_CSimpleBuildingRole_ReturnTrueSlot11(game::roles::buildings::CSimpleBuildingRole *self);
uint32_t CC_THISCALL S4R_CSimpleBuildingRole_ReturnZeroSlot13(game::roles::buildings::CSimpleBuildingRole *self, int unused);
uint32_t CC_THISCALL S4R_CSimpleBuildingRole_ReturnZeroSlot14(game::roles::buildings::CSimpleBuildingRole *self, int unused);
void CC_THISCALL S4R_CSimpleBuildingRole_NoOpSlot17(game::roles::buildings::CSimpleBuildingRole *self, int unused);
void CC_THISCALL S4R_CSimpleBuildingRole_NoOpSlot23(game::roles::buildings::CSimpleBuildingRole *self, int a, int b);

#endif
