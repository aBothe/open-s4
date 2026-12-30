/* game/roles/buildings/CWorkUpBuildingRole.hpp - the work-up building's role (RTTI CWorkUpBuildingRole, vtable 0x5C4E30), a building
   role derived from IBuildingRole (game/roles/IBuildingRole.hpp). The object is the 0x178 bytes of IBuildingRole plus the fields below.
   The object is created by the building code (not rebuilt here; the size is not confirmed).

   Rebuilt here (vtable slot, address): 0 (0x425610) type id, 2 (0x425620) scalar deleting destructor, 7 (0x444030) table entry,
   10 (0x41CF20) and 11 (0x4449D0) return true, 13 (0x444730) and 14 (0x4446A0) id search, 17 (0x444340) no-op, 18 (0x444970) flag
   0x10 over the id list, 23 (0x41CF30) no-op, 28 (0x425600) constant. Slot 5 (0x444500) is also the slot 5 of CAnimalRanchRole. Plus the destructor body (0x41CF40, not a slot).

   Also rebuilt: slot 1 (0x443F40, the debug dump), slot 3 (0x444350, the logic step) and slot 22 (0x444790, the production event); their EH
   frames (only unwind actions for a local event) are not reproduced.
   Also rebuilt: slot 19 (0x4441F0, shared with CAnimalRanchRole: one hook serves both; the ranch's table entry is this +0x178).
   Not rebuilt (original code): slot 6 (0x444070, setup of the entry and the list).
   Slots 4, 8, 9, 12, 15, 16, 18-21, 24-27, 29-31 are the interface's (IBuildingRole). */
#ifndef S4R_CWORKUPBUILDINGROLE_HPP
#define S4R_CWORKUPBUILDINGROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CWorkUpBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CWorkUpBuildingRole : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CWorkUpBuildingRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CWorkUpBuildingRole(Created created) : IBuildingRole(created)
    {
        idsAllocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
        idsBegin = nullptr;
        idsEnd = nullptr;
        idsCap = 0;
    }
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Slot3(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetTableEntry(object); }
    uint8_t VirtualSlot10() override { return ReturnTrue() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrue11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(FindIdSlot13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(FindIdSlot14(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOp(static_cast<int>(value)); return 0; }
    void VirtualSlot18(int32_t value, uint8_t set) override { SetFlag10ForAll(static_cast<int>(value), set); }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, id) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOp23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::workUpBuildingRole; } /* the role's type id (slot 0) */
    /* 0x425610 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x629478) */
    int TypeId() override;

    /* 0x425620 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor: runs the body,
       then frees the object when bit 0 of the flags is set (game_delete, 0x5AFEF6). Returns the object. */
    CWorkUpBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x41CF40 (thiscall, no arguments; ret 0): the body of the destructor, not a slot: frees the id list at +0x184, clears
       the list fields and stores the vptr of IBuildingRole (0x5C4244) */
    ~CWorkUpBuildingRole() override;

    /* 0x425600 (thiscall, no arguments; ret 0): virtual slot 28, a constant (2). Its meaning is not known. */
    int Kind();

    /* 0x444030 (thiscall, one argument: the object; ret 4): virtual slot 7, sets the table entry +0x178 from the object's kind
       nibble (byte +0x20 & 0xF), its word +0x0C and the table at 0x68CFB0 (entries of 0x350 bytes). Does nothing for null. */
    void SetTableEntry(game::simulation::ObjectBase *object);

    /* 0x41CF20 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrue();

    /* 0x4449D0 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    bool ReturnTrue11();

    /* 0x444340 (thiscall, one argument, unused; ret 4): virtual slot 17, no-op */
    void NoOp(int unused);

    /* 0x444500 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5, also the slot 5 of CAnimalRanchRole.
       See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x443DF0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
       runs first; its unwind action is the base vptr store (0x41D840), then the id vector's (0x41E3C0 path, the free). Then the
       vptr 0x5C4E30 and the version: 1 (the byte +0x17C is 0) or 2 (a short whose low byte is the byte +0x17C); any other version throws
       the invalid-map exception. Then the word +0x17E, the count and that many words into the id vector. The stack byte stored at +0x180
       by the original (the vector's allocator) is never read. */
    CWorkUpBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x443F40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump (IBuildingRole::Dump), then
       " 2 ", the byte at +0x17C as an int, the word at +0x17E, the count of the id list and its words. */
    void Dump(io::stream::TextWriter &os) override;

    /* 0x444070 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the work-up building (see the .cpp) */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x41CF30 (thiscall, two arguments, unused; ret 8): virtual slot 23, no-op */
    void NoOp23(int a, int b);

    /* the list walk of slots 13 and 14 (inline in both originals): true and the id when an object of the list answers slot 15
       with the value; false for no match or a null list. The objects are read without a null check, as the original does. */
    bool FindListedId(int value, int &id);

    /* 0x444730 (slot 13) (thiscall, one argument: the value; ret 4): the first id of the list whose object answers slot 15
       with the value, else 0 */
    int FindIdSlot13(int value);

    /* 0x4446A0 (slot 14) (thiscall, one argument: the value; ret 4): the first id of the list whose object answers slot 15
       with the value; with no match, or a null list, the id in fallbackObjectId when its object (read without a null check) answers
       the value, else 0 */
    int FindIdSlot14(int value);

    /* 0x444970 (thiscall, two arguments: one unused, then the flag; ret 8): virtual slot 18, sets (flag != 0) or clears bit 0x10
       of the object's flags (+0x14) for each object of the id list. The flag is the second argument (read at [esp+0xC] by the original). */
    void SetFlag10ForAll(int unused, uint8_t set);

    /* 0x444350 (thiscall, one argument: the object; ret 4): virtual slot 3, the logic step of the work-up building (see the .cpp). */
    void Slot3(game::simulation::ObjectBase *obj);

    /* 0x444790 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22, the work-up production event (the record
       CResourceUpgradeInfo is filled, then the event 0x25C or 0x25A is sent). The EH frame is not reproduced; see the .cpp. */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* 0x4441F0 (thiscall, two arguments: the object and the target id; ret 8; returns true): virtual slot 19, shared by this class and
       CAnimalRanchRole (the same code; one hook). Calls nothing before the flag: the target's flags and byte +0x46 and the placement
       (x87, as the small temple's slot 19), then the state (+0x1E0 of the entry), then slot 18 (the object, 0) last. The EH frame is
       not reproduced (see the .cpp). */
    bool Slot19(game::simulation::ObjectBase *obj, uint32_t id);

    /* 0x444650 (thiscall, one argument, unused: the object; ret 4): no virtual slot (the ranch's state machine calls it by
       address with its object). True when every object of the id list has its byte +0x45 above its byte +0x46 (unsigned
       compare); the list is walked to its end. The names are guesses from the use. */
    bool AllIdsAmountAboveByte46(game::simulation::ObjectBase *unused);

    /* the fields after IBuildingRole (0x178 bytes), offsets of the original; the object's layout past the names is not known */
    ::game::buildings::BuildingFootprint *tableEntry;      /* +0x178: the table entry of the object (set by SetTableEntry), a 0x350-byte record */
    uint8_t  byte17C;         /* +0x17C: cleared by the setup (slot 6), printed by the debug dump */
    uint16_t fallbackObjectId;         /* +0x17E: printed by the debug dump */
    uint8_t   idsAllocator;   /* +0x180: the allocator byte of the id vector (the vector's object starts here); never read */
    uint8_t   pad181[3];      /* +0x181: padding of the allocator object */
    uint16_t *idsBegin;       /* +0x184: the list of object ids (uint16 each), begin; freed by the destructor body */
    uint16_t *idsEnd;         /* +0x188: the list end (the count is (end - begin) / 2) */
    uint32_t  idsCap;         /* +0x18C: the storage end (zeroed by the destructor body) */

    /* the id list's count, used by the rebuilt functions */
    int ListCount() const;
};

/* the field offsets (the class adds fields to IBuildingRole, so it is not standard layout; the offsets are the original's) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CWorkUpBuildingRole, tableEntry) == 0x178, "tableEntry");
static_assert(offsetof(CWorkUpBuildingRole, byte17C) == 0x17C, "byte17C");
static_assert(offsetof(CWorkUpBuildingRole, fallbackObjectId) == 0x17E, "fallbackObjectId");
static_assert(offsetof(CWorkUpBuildingRole, idsAllocator) == 0x180, "idsAllocator");
static_assert(offsetof(CWorkUpBuildingRole, idsBegin) == 0x184, "idsBegin");
static_assert(offsetof(CWorkUpBuildingRole, idsEnd) == 0x188, "idsEnd");
static_assert(offsetof(CWorkUpBuildingRole, idsCap) == 0x18C, "idsCap");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
void CC_THISCALL S4R_CWorkUpBuildingRole_StepAndDraw(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x444500 */
int CC_THISCALL S4R_CWorkUpBuildingRole_TypeId(game::roles::buildings::CWorkUpBuildingRole *self);
game::roles::buildings::CWorkUpBuildingRole *CC_THISCALL S4R_CWorkUpBuildingRole_ScalarDeleting(game::roles::buildings::CWorkUpBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_CWorkUpBuildingRole_DestroyBody(game::roles::buildings::CWorkUpBuildingRole *self);
int CC_THISCALL S4R_CWorkUpBuildingRole_Kind(game::roles::buildings::CWorkUpBuildingRole *self);
void CC_THISCALL S4R_CWorkUpBuildingRole_SetTableEntry(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *object);
uint8_t CC_THISCALL S4R_CWorkUpBuildingRole_ReturnTrue(game::roles::buildings::CWorkUpBuildingRole *self);
uint8_t CC_THISCALL S4R_CWorkUpBuildingRole_ReturnTrue11(game::roles::buildings::CWorkUpBuildingRole *self);
void CC_THISCALL S4R_CWorkUpBuildingRole_NoOp(game::roles::buildings::CWorkUpBuildingRole *self, int unused);
void CC_THISCALL S4R_CWorkUpBuildingRole_NoOp23(game::roles::buildings::CWorkUpBuildingRole *self, int a, int b);
int CC_THISCALL S4R_CWorkUpBuildingRole_FindIdWithValue13(game::roles::buildings::CWorkUpBuildingRole *self, int value);
int CC_THISCALL S4R_CWorkUpBuildingRole_FindIdWithValue14(game::roles::buildings::CWorkUpBuildingRole *self, int value);
void CC_THISCALL S4R_CWorkUpBuildingRole_SetFlag10ForAll(game::roles::buildings::CWorkUpBuildingRole *self, int unused, uint8_t set); /* 0x444970 */
void CC_THISCALL S4R_CWorkUpBuildingRole_Slot3(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x444350 */
bool CC_THISCALL S4R_CWorkUpBuildingRole_AllIdsAmountAboveByte46(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *unused); /* 0x444650 */
void CC_THISCALL S4R_CWorkUpBuildingRole_Slot22(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x444790 */
uint8_t CC_THISCALL S4R_CWorkUpBuildingRole_Slot19(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x4441F0 */

void CC_THISCALL S4R_CWorkUpBuildingRole_Slot6(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x444070 */
void CC_THISCALL S4R_CWorkUpBuildingRole_Dump(game::roles::buildings::CWorkUpBuildingRole *self, void *stream); /* 0x443F40 */
game::roles::buildings::CWorkUpBuildingRole *CC_THISCALL S4R_CWorkUpBuildingRole_ConstructForLoad(game::roles::buildings::CWorkUpBuildingRole *self, void *stream); /* 0x443DF0 (ret 4; returns this) */

#endif
