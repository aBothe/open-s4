/* game/roles/buildings/CDarkMushroomFarmRole.hpp - the dark tribe's mushroom farm building role (RTTI CDarkMushroomFarmRole,
   vtable 0x5C4908), derived from IBuildingRole (game/roles/IBuildingRole.hpp). The factory (the caller of the constructor
   0x428D10 at 0x42513A) allocates 0x19C bytes; the size is taken from that allocation and is not otherwise confirmed.
   The role has no fields of its own that the rebuilt code uses; it works on the interface's fields (targetId at +0x08,
   the flag byte at +0x1D).
   Rebuilt here: the scalar deleting destructor (slot 2, 0x425A10) and its body (0x425A30), slot 0 (type id), slot 10,
   11, 13, 14, 17, 19, 22, 23, 28 and 7 (SetFrameTable, 0x42DD10), and 5 (0x42E120, the building image), and 6 (0x42DD70, the frame count), and 3 (0x42DE70, the state machine), and its helper 0x42E330 (SendTargetToPlant). Also rebuilt: the dump (slot 1, 0x42DC00), which prints the seven dwords at +0x180 to +0x198 (words180). Still original: the shared slots of the
   interface (4, 8, 9, 12, 15, 16, 18, 20, 21, 24 to 27, 29 to 31). */
#ifndef S4R_CDARKMUSHROOMFARMROLE_HPP
#define S4R_CDARKMUSHROOMFARMROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "game/CPlayerManager.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"

/* CDarkMushroomFarmRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CDarkMushroomFarmRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CDarkMushroomFarmRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CDarkMushroomFarmRole(Created created) : IBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Slot3(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetFrameTable(*object); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return CountOwnerRecord() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZeroSlot13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(ReturnZeroSlot14(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return SetTarget(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<unsigned>(id)) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { NoOpSlot22(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(ReturnConstSlot28()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::darkMushroomFarmRole; } /* the role's type id (slot 0) */
    /* the dword of the record `count` (0x90 bytes each, from 0x007D1BD8) that slot 11 increments; the table's name is not known */
    static int &CountedRecordCount(uint32_t count) { return *reinterpret_cast<int *>(::game::CPlayerManager::GameData(static_cast<int>(count)).block78); }
    /* 0x42DC00 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump, 0x429070),
       then " 1 " and the seven dwords words180 (int each). */
    void Dump(io::stream::TextWriter &stream) override;
    /* 0x42DB10 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
       runs first; its unwind action is the base vptr store (0x41D840). Then the vptr 0x5C4908, the version (must be 1; else
       the invalid-map exception) and the seven dwords of words180. */
    CDarkMushroomFarmRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x425A10 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2, the scalar deleting
       destructor. Runs DestructorBody, then frees the block when bit 0 of the flags is set. */
    game::roles::IBuildingRole *ScalarDeleting(unsigned flags);


    /* 0x4259E0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628A20) */
    int TypeId() override;

    /* 0x4259F0 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x4259A0 (thiscall, one argument; ret 4): virtual slot 13, returns 0 */
    int ReturnZeroSlot13(int unused);

    /* 0x4259B0 (thiscall, one argument; ret 4): virtual slot 14, returns 0 */
    int ReturnZeroSlot14(int unused);

    /* 0x4259C0 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOpSlot17(int unused);

    /* 0x42DDE0 (thiscall, two arguments; ret 8; returns false): virtual slot 19. The second argument is the target id: it
       goes to +0x08, the target object's flags (+0x14 of the object table entry) lose the bit 0x100, and the flag byte at
       +0x1D is set to 1. */
    bool SetTarget(int unused, unsigned targetId);

    /* 0x42DD10 (thiscall, one argument: the object; ret 4): virtual slot 7. Reads the object's playerAndRace & 0xF (the kind, a) and
       word0C (w); the table entry of index 83 * a + w (848 bytes each, from 0x68CFB0) goes to +0x178 (in pad178, its name is
       not known), then +0x17C takes GfxBuildingFrames(gfx, a, the role's dword at +0xC8). The +0xC8 field is not named yet. */
    /* 0x42E120 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x42DE70 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine of the farm (the states are
       the active byte 1 to 5; any other value logs the unknown update). See the .cpp */
    void Slot3(game::simulation::ObjectBase *obj);

    /* 0x42DD70 (thiscall, one argument: the object; ret 4): virtual slot 6. See the .cpp */
    void Slot6(game::simulation::ObjectBase *obj);

    void SetFrameTable(game::simulation::ObjectBase &source);

    /* 0x42E190 (thiscall, two arguments; ret 8): virtual slot 22, empty */
    void NoOpSlot22(int a, int b);

    /* 0x425A00 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOpSlot23(int a, int b);

    /* 0x42E720 (thiscall, no arguments; ret 0; returns true): virtual slot 11. Reads the object of the table entry ownerId
       (CObjectList), a building, and its byte25. When that byte is above zero, the dword
       at the start of the record 0x7D1BD8 + 0x90 * byte is incremented (the table's name is not known). */
    bool CountOwnerRecord();

    /* 0x4259D0 (thiscall, no arguments; ret 0): virtual slot 28, returns 0x14 */
    int ReturnConstSlot28();

    /* 0x42DE10 (thiscall, one argument: the object; ret 4; the ecx is not read; static): the flag gate. For each of the six
       offsets at 0x681E20 (added to the base pointer at 0x681CF0), the byte at base + offset + the footprint cell of the object
       (CBuilding::FootprintCellIndex) with the mask 5 must not be 4, else the result is 0. Then the result is the inverse of bit 2
       of the byte at base + the cell of the point at +0x4C (CBuilding::CellOfPoint4C). */
    static bool FlagGate(game::simulation::ObjectBase *obj);

    /* 0x42E1A0 (thiscall, one argument: the object; ret 4; returns al): searches the cells of the table row of the object's kind
       (the record pointer at 0x72E154 indexed by 11 * (table byte + 70 * race); its first dword is a cdecl callback taking
       (x, y, 0)) around the object's position within the window words180[3] + 1, from words180[0]. Each in-range cell is passed to
       the callback; the first nonzero answer ends the search with a true result: the packed cell goes to the manager's slot 7
       with the object's dword at +0x18 and 0, and words180[6] becomes that result plus the tick. Words180[0] advances and wraps
       to 0 after the limit word of the table row. Returns false when nothing is found. */
    bool SearchTargetCell(game::simulation::ObjectBase *obj);

    /* 0x42E330 (thiscall, one argument: the building; ret 4; returns al): looks for a place for the target settler to plant.
       Up to 10 steps of the spiral from words180[1] (at most the ring of the radius at tableEntry +0x1EC, then back to 0);
       a random draw below 0x40000000 is a try that does not advance. A cell counts when it is inside the map, in the sector
       of the settler type's point of the record, and the record's callback (its third dword) accepts it. Then the settler
       is put on the building's first footprint point, made visible and gets event 6 with the deco code and the cell
       (also stored in candidatePosition); hasTarget is cleared. False when the record has no callback or no cell is found. The name is
       a guess. */
    bool SendTargetToPlant(game::simulation::ObjectBase *obj);

    /* 0x42E670 (thiscall, one argument: the object; ret 4): words180[4] is incremented; when it is above 7 it becomes 0 and the
       object's virtual slot 30 gets a CEntityEvent (event 5, type 0, data 0) and the record's wrapper. The EH frame of the original
       is not reproduced; it has no catch block and the event is not destroyed on the normal path. */
    void CounterEventSlot30(game::simulation::ObjectBase *obj);

    /* the radius of the spiral searched for a plant cell: the dword at +0x1EC of the tableEntry record */
    uint32_t PlantRingRadius() const { return static_cast<uint32_t>(tableEntry->workingAreaRadius); }

    ::game::buildings::BuildingFootprint *tableEntry;    /* +0x178: the type table record (0x68CFB0, 0x350-byte records) set by the frame table choice */
    int32_t  framesResult;   /* +0x17C: the graphics job count (0x586140) of the building's kind and job; set by slot 6 */
    int32_t words180[7];    /* +0x180 .. +0x198: seven dwords, printed by the dump (their meaning is not known) */
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CDarkMushroomFarmRole, words180) == 0x180, "words180");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CDarkMushroomFarmRole_Slot3(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj); /* 0x42DE70 */
void CC_THISCALL S4R_CDarkMushroomFarmRole_Slot6(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj); /* 0x42DD70 */
void CC_THISCALL S4R_CDarkMushroomFarmRole_StepAndDraw(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x42E120 */
void CC_THISCALL S4R_CDarkMushroomFarmRole_Dump(game::roles::buildings::CDarkMushroomFarmRole *self, void *stream);
game::roles::buildings::CDarkMushroomFarmRole *CC_THISCALL S4R_CDarkMushroomFarmRole_ConstructForLoad(game::roles::buildings::CDarkMushroomFarmRole *self, void *stream); /* 0x42DB10 (ret 4; returns this) */
game::roles::IBuildingRole *CC_THISCALL S4R_CDarkMushroomFarmRole_ScalarDeleting(game::roles::buildings::CDarkMushroomFarmRole *self, unsigned flags);
void CC_THISCALL S4R_CDarkMushroomFarmRole_DestructorBody(game::roles::buildings::CDarkMushroomFarmRole *self);
int CC_THISCALL S4R_CDarkMushroomFarmRole_TypeId(game::roles::buildings::CDarkMushroomFarmRole *self);
uint8_t CC_THISCALL S4R_CDarkMushroomFarmRole_ReturnTrueSlot10(game::roles::buildings::CDarkMushroomFarmRole *self);
int CC_THISCALL S4R_CDarkMushroomFarmRole_ReturnZeroSlot13(game::roles::buildings::CDarkMushroomFarmRole *self, int unused);
int CC_THISCALL S4R_CDarkMushroomFarmRole_ReturnZeroSlot14(game::roles::buildings::CDarkMushroomFarmRole *self, int unused);
void CC_THISCALL S4R_CDarkMushroomFarmRole_NoOpSlot17(game::roles::buildings::CDarkMushroomFarmRole *self, int unused);
uint8_t CC_THISCALL S4R_CDarkMushroomFarmRole_SetTarget(game::roles::buildings::CDarkMushroomFarmRole *self, int unused, unsigned targetId);
void CC_THISCALL S4R_CDarkMushroomFarmRole_NoOpSlot22(game::roles::buildings::CDarkMushroomFarmRole *self, int a, int b);
void CC_THISCALL S4R_CDarkMushroomFarmRole_NoOpSlot23(game::roles::buildings::CDarkMushroomFarmRole *self, int a, int b);
uint8_t CC_THISCALL S4R_CDarkMushroomFarmRole_CountOwnerRecord(game::roles::buildings::CDarkMushroomFarmRole *self);
int CC_THISCALL S4R_CDarkMushroomFarmRole_ReturnConstSlot28(game::roles::buildings::CDarkMushroomFarmRole *self);
void CC_THISCALL S4R_CDarkMushroomFarmRole_SetFrameTable(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *source); /* 0x42DD10 */
uint8_t CC_THISCALL S4R_CDarkMushroomFarmRole_FlagGate(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj); /* 0x42DE10 */
uint8_t CC_THISCALL S4R_CDarkMushroomFarmRole_SearchTargetCell(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj); /* 0x42E1A0 */
uint8_t CC_THISCALL S4R_CDarkMushroomFarmRole_SendTargetToPlant(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj); /* 0x42E330 */
void CC_THISCALL S4R_CDarkMushroomFarmRole_CounterEventSlot30(game::roles::buildings::CDarkMushroomFarmRole *self, game::simulation::ObjectBase *obj); /* 0x42E670 */

#endif
