/* game/roles/buildings/CGatherBuildingRole.hpp - the gather building's role (RTTI CGatherBuildingRole, vtable 0x5C4D28), see s4.h.
   The object is 0x180 bytes (the factory at 0x424D50 pushes 0x180): the 0x178 bytes of IBuildingRole, then the fields below.
   Rebuilt here: the scalar deleting destructor (slot 2) and its body, the dump (slot 1), the type id (slot 0), the
   start of a gather (slot 19), and the slots that return or do nothing (10, 11, 13, 14, 17, 23, 28).
   Rebuilt here also: the type setter (slot 7).
   Also rebuilt: slots 3 (0x4307F0, Step: the state machine), 5 (0x430A20), 6 (0x4306A0) and 22 (0x430AA0). Still original: the
   stream constructor (0x430540). */
#ifndef S4R_CGATHERBUILDINGROLE_HPP
#define S4R_CGATHERBUILDINGROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CGatherBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CGatherBuildingRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CGatherBuildingRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CGatherBuildingRole(Created created) : IBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Step(building); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetType(object); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrueSlot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return ReturnZeroSlot13(static_cast<int>(value)); }
    uint32_t VirtualSlot14(int32_t value) override { return FoundIdSlot14(static_cast<int>(value)); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Start(object, static_cast<int>(id)) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(ReturnSixSlot28()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::gatherBuildingRole; } /* the role's type id (slot 0) */

    /* 0x425480 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Runs the body, then
       frees the object (0x5AFEF6, cdecl) when bit 0 of the flags is set. Returns the object. */
    CGatherBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x4305D0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump, then the constant 1 and
       the word at +0x17C, written as the original's calls give them: " 1 " then " " + word + " " (see the .cpp) */
    void Dump(io::stream::TextWriter &stream) override;
    /* 0x430540 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) runs on this, under the unwind action the base vptr store (0x41D840); then the vtable 0x5C4D28, the
       version (must be 1) and the word foundId. */
    CGatherBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x425450 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628AB0) */
    int TypeId() override;

    /* 0x430790 (thiscall, two arguments: the building object, the object id; ret 8): virtual slot 19, the start of a gather.
       Sets byte +0x1D to 1 and the target id, clears bit 0x100 of the target object's field14, then sets the building's
       task (0x0E when the type entry's count at +0x1E0 is not zero, with state 2; otherwise 0x1F). Returns true. */
    bool Start(game::simulation::ObjectBase *building, int id);

    /* 0x4306A0 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the gather (see the .cpp) */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x430A90 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    /* 0x430A20 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x4307F0 (thiscall, one argument: the building; ret 4): virtual slot 3, the step of the gather, the state machine of +0x04
       (1 acquire, 2 count, 3 work on the found object). See the .cpp */
    void Step(game::simulation::CBuilding *building);
    bool ReturnTrueSlot11();

    /* 0x51CC30 (cdecl, five arguments: x, y, radius, checkKind (a byte in the original), cellRecord; the caller cleans up; not
       a member of the object, so static): the packed position of the nearest matching object within the radius, or -1 (see
       the .cpp). Called by Step with the type entry's radius and cellRecord = the building's cell record high word. */
    static int32_t FindNearest(int x, int y, int32_t radius, bool checkKind, uint32_t cellRecord);

    /* 0x425460 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x425410 (thiscall, one argument, unused; ret 4): virtual slot 13, returns 0 */
    uint32_t ReturnZeroSlot13(int unused);

    /* 0x425420 (thiscall, one argument, unused; ret 4): virtual slot 14, returns the word at +0x17C (the found id) */
    uint32_t FoundIdSlot14(int unused);

    /* 0x425430 (thiscall, one argument, unused; ret 4): virtual slot 17, no-op */
    void NoOpSlot17(int unused);

    /* 0x425470 (thiscall, two arguments; ret 8): virtual slot 23, no-op */
    void NoOpSlot23(int a, int b);

    /* 0x425440 (thiscall, no arguments; ret 0): virtual slot 28, returns 6 */
    int ReturnSixSlot28();

    /* 0x430630 (thiscall, one argument: the building object; ret 4): virtual slot 7, the type setter. a = the low nibble of the
       building's byte +0x20, e = 83 * a + the building's word +0x0C; typeEntry = 0x68CFB0 + 848 * e. Then kind = the entry's
       signed byte +0x1DE and idx = 11 * kind + 770 * a; the role's dword at +0x20 becomes the first dword of the record that
       the table at 0x72E154 (dword pointers) holds at idx. The +0x20 field is in IBuildingRole's padding, written by offset. */
    void SetType(game::simulation::ObjectBase *building);

    /* 0x430AA0 (thiscall, two arguments: the object and the flag (only its low byte is read); ret 8): virtual slot 22. Writes the
       gather's state to the info record CResourceCollectorInfo (0x793F20) and sends the event 0x25C (flag not zero) or 0x25A with
       that record as lParam (see the .cpp) */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* the fields after the base (0x178 bytes) */
    ::game::buildings::BuildingFootprint *typeEntry;     /* +0x178: the building type's entry of the table at 0x68CFB0 (848 bytes), set by the type setter (slot 7) */
    uint16_t foundId;       /* +0x17C: the id of the object the gather found (slot 6 stores it, slot 14 returns it, the dump writes it) */
    char     pad17E[0x180 - 0x17E];
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(IBuildingRole) == 0x178, "IBuildingRole is 0x178 bytes");
static_assert(offsetof(CGatherBuildingRole, typeEntry) == 0x178, "typeEntry");
static_assert(offsetof(CGatherBuildingRole, foundId) == 0x17C, "foundId");
#pragma clang diagnostic pop
static_assert(sizeof(CGatherBuildingRole) == 0x180, "the gather building role is 0x180 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
void CC_THISCALL S4R_CGatherBuildingRole_Destruct(game::roles::buildings::CGatherBuildingRole *self);
game::roles::buildings::CGatherBuildingRole *CC_THISCALL S4R_CGatherBuildingRole_ScalarDeleting(game::roles::buildings::CGatherBuildingRole *self, unsigned flags);
game::roles::buildings::CGatherBuildingRole *CC_THISCALL S4R_CGatherBuildingRole_ConstructForLoad(game::roles::buildings::CGatherBuildingRole *self, void *stream); /* 0x430540 (thiscall, ret 4) */
void CC_THISCALL S4R_CGatherBuildingRole_Dump(game::roles::buildings::CGatherBuildingRole *self, void *stream);
void CC_THISCALL S4R_CGatherBuildingRole_SetType(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *building); /* 0x430630 */
int CC_THISCALL S4R_CGatherBuildingRole_TypeId(game::roles::buildings::CGatherBuildingRole *self);
uint8_t CC_THISCALL S4R_CGatherBuildingRole_Start(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *building, int id);
void CC_THISCALL S4R_CGatherBuildingRole_StepAndDraw(game::roles::buildings::CGatherBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CGatherBuildingRole_Slot22(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x430AA0 */
uint8_t CC_THISCALL S4R_CGatherBuildingRole_ReturnTrueSlot11(game::roles::buildings::CGatherBuildingRole *self);
uint8_t CC_THISCALL S4R_CGatherBuildingRole_ReturnTrueSlot10(game::roles::buildings::CGatherBuildingRole *self);
uint32_t CC_THISCALL S4R_CGatherBuildingRole_ReturnZeroSlot13(game::roles::buildings::CGatherBuildingRole *self, int unused);
uint32_t CC_THISCALL S4R_CGatherBuildingRole_FoundIdSlot14(game::roles::buildings::CGatherBuildingRole *self, int unused);
void CC_THISCALL S4R_CGatherBuildingRole_NoOpSlot17(game::roles::buildings::CGatherBuildingRole *self, int unused);
void CC_THISCALL S4R_CGatherBuildingRole_NoOpSlot23(game::roles::buildings::CGatherBuildingRole *self, int a, int b);
int CC_THISCALL S4R_CGatherBuildingRole_ReturnSixSlot28(game::roles::buildings::CGatherBuildingRole *self);
void CC_THISCALL S4R_CGatherBuildingRole_Slot6(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x4306A0 */
void CC_THISCALL S4R_CGatherBuildingRole_Step(game::roles::buildings::CGatherBuildingRole *self, game::simulation::CBuilding *building); /* 0x4307F0 */

int32_t CC_CDECL S4R_CGatherBuildingRole_FindNearest(int x, int y, int32_t radius, int checkKind, uint32_t cellRecord); /* 0x51CC30 */

#endif
