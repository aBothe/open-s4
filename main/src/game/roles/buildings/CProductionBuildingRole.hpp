/* game/roles/buildings/CProductionBuildingRole.hpp - the production building's role (RTTI CProductionBuildingRole, vtable 0x5C4DAC),
   see s4.h. The base is IBuildingRole (0x178 bytes); the fields below follow it. The object size is not confirmed (the last
   field ends at 0x1B0; the factory at 0x424CE0 is not read yet). Three lists of the role: two of object ids (words) at
   +0x184 and +0x194, one of bytes at +0x1A4; each is a begin, an end and a capacity pointer.
   Rebuilt here: the scalar deleting destructor (slot 2) and its body (the frees of the lists), the dump (slot 1), the type id
   (slot 0), the type setter (slot 7), the list searches (slots 13 and 14), the flag marking of the list objects (slot 18),
   and the slots that return or do nothing (10, 11, 17, 23, 28).
   Also rebuilt: slots 3 (0x436690), 5 (0x436B90), 6 (0x436370) and 22 (0x437120). Also rebuilt: slot 19 (0x436520; EH frame not reproduced, x87 as inline asm). The stream constructor (ConstructForLoad) is rebuilt; still original: the factory's
   inline constructor. */
#ifndef S4R_CPRODUCTIONBUILDINGROLE_HPP
#define S4R_CPRODUCTIONBUILDINGROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CProductionBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CProductionBuildingRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CProductionBuildingRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CProductionBuildingRole(Created created) : IBuildingRole(created)
    {
        byte180 = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
        listA = nullptr;
        listAEnd = nullptr;
        listACap = nullptr;
        byte190 = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
        listB = nullptr;
        listBEnd = nullptr;
        listBCap = nullptr;
        byte1A0 = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
        listC = nullptr;
        listCEnd = nullptr;
        listCCap = nullptr;
    }
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Slot3(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetType(object); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrueSlot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return FindInSecondList(static_cast<int>(value)); }
    uint32_t VirtualSlot14(int32_t value) override { return FindInEitherList(static_cast<int>(value)); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    void VirtualSlot18(int32_t value, uint8_t set) override { SetListMarks(static_cast<int>(value), set != 0); }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, id) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(ReturnFourSlot28()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::productionBuildingRole; } /* the role's type id (slot 0) */
    /* 0x436B90 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x436370 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the production building (see the .cpp) */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x436690 (thiscall, one argument: the object; ret 4): virtual slot 3, the logic step (see the .cpp) */
    void Slot3(game::simulation::ObjectBase *obj);

    /* 0x436810 (thiscall; the object argument of the original is not read, ret 4; not virtual): the sum of the virtual slot 10
       results of the objects of the first list (listA, by id; the list's bounds are read again at each step). True when the sum
       is below 8. */
    bool SumListASlot10BelowEight();

    /* 0x436B40 (thiscall; the object argument of the original is not read, ret 4; not virtual): true when the virtual slot 10 of
       every object of the second list (listB, by id) returns nonzero; the first zero gives false. An empty list gives true. */
    bool AllListBSlot10Hold();

    /* 0x436860 (thiscall, no arguments; ret 0; not virtual; returns al, 1 or 0): picks the next byte of the byte list (listC) for
       the production. The building (ownerId) gives its cell's sector S (the record of the cell's tile id at 0x9040FC, the sector
       table at 0x7798A4). The building type 0x16 searches the round-robin table S.roundRobinAmountsType16 (the gate S.byte384 == 100 and four shares
       of the counters S.dwords3B8[0..3]); type 0x15 searches S.roundRobinAmountsType15. The name is a guess from the use. See the .cpp */
    bool PickListEntry();

    /* 0x437120 (thiscall, two arguments: the object and a flag byte; ret 8): virtual slot 22, the selection message (see the .cpp) */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* 0x436520 (thiscall, two arguments: the building and the object id; ret 8): virtual slot 19. Sets the target and the settler's
       flags and two floats, calls CBuilding::CellOfPoint4C, the logic-update task (0x0E or 0x1F by the type entry's byte 0x1E0), then
       the role's virtual slot 18 with (building, 0). Returns true. See the .cpp */
    bool Slot19(game::simulation::ObjectBase *obj, uint32_t id);

    /* 0x435F90 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. See the .cpp */
    CProductionBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x4252C0 (thiscall, no arguments; ret 0): the destructor body. Frees the byte list, the second word list and the first
       word list (0x5AFEF6 on each begin pointer), clears their pointers, and stores the IBuildingRole vptr (0x5C4244) */
    ~CProductionBuildingRole() override;

    /* 0x4252A0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Runs the body, then
       frees the object (0x5AFEF6) when bit 0 of the flags is set. Returns the object. */
    CProductionBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x436160 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump, the constant 2, the bytes
       at +0x17C and +0x17D, then the three lists: a count and its items, each written between the stream's spaces */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x425260 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x62921C) */
    int TypeId() override;

    /* 0x436330 (thiscall, one argument: the building object; ret 4): virtual slot 7, the type setter. The type entry is the
       record of the table at 0x68CFB0 (848 bytes) at index 83 * (the building's byte +0x20 & 0xF) + its word +0x0C */
    void SetType(game::simulation::ObjectBase *building);

    /* 0x436DC0 (thiscall, one argument: the kind; ret 4): virtual slot 13. The id of the first object of the second list whose
       virtual slot 15 returns the argument, or 0 when none */
    uint32_t FindInSecondList(int kind);

    /* 0x436D10 (thiscall, one argument: the kind; ret 4): virtual slot 14. As slot 13, but the first list is searched too when
       the second has no match (the first list is at +0x184) */
    uint32_t FindInEitherList(int kind);

    /* 0x437310 (thiscall, two arguments, the first unused, the second a flag; ret 8): virtual slot 18. Sets (true) or clears
       the bit 0x10 of field14 of every object of the first and the second list */
    void SetListMarks(int unused, bool set);

    /* 0x425270 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x425280 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    bool ReturnTrueSlot11();

    /* 0x436680 (thiscall, one argument, unused; ret 4): virtual slot 17, no-op */
    void NoOpSlot17(int unused);

    /* 0x425290 (thiscall, two arguments; ret 8): virtual slot 23, no-op */
    void NoOpSlot23(int a, int b);

    /* 0x425250 (thiscall, no arguments; ret 0): virtual slot 28, returns 4 */
    int ReturnFourSlot28();

    /* the fields after the base (0x178 bytes) */
    ::game::buildings::BuildingFootprint *typeEntry;     /* +0x178: the building type's entry of the table at 0x68CFB0 (848 bytes), set by SetType */
    uint8_t  workA;         /* +0x17C: a counter of the production (named after the dump; the slot 6 resets it) */
    uint8_t  workB;         /* +0x17D: a second counter (the slot 6 resets it) */
    char     pad17E[0x180 - 0x17E];
    uint8_t  byte180;       /* +0x180: the role factory stores the high byte of the role pointer (not read by the rebuilt code) */
    char     pad181[0x184 - 0x181];
    uint16_t *listA;        /* +0x184: the first list of object ids (words): begin */
    uint16_t *listAEnd;     /* +0x188: the end of the first list */
    uint16_t *listACap;     /* +0x18C: the end of the first list's storage */
    uint8_t  byte190;       /* +0x190: as byte180 */
    char     pad191[0x194 - 0x191];
    uint16_t *listB;        /* +0x194: the second list of object ids (words): begin */
    uint16_t *listBEnd;     /* +0x198: the end of the second list */
    uint16_t *listBCap;     /* +0x19C: the end of the second list's storage */
    uint8_t   byte1A0;      /* +0x1A0: set by the constructor from its argument (the meaning is not known) */
    char     pad1A1[0x1A4 - 0x1A1];
    uint8_t  *listC;        /* +0x1A4: the list of bytes: begin */
    uint8_t  *listCEnd;     /* +0x1A8: the end of the byte list */
    uint8_t  *listCCap;     /* +0x1AC: the end of the byte list's storage */
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(IBuildingRole) == 0x178, "IBuildingRole is 0x178 bytes");
static_assert(offsetof(CProductionBuildingRole, typeEntry) == 0x178, "typeEntry");
static_assert(offsetof(CProductionBuildingRole, workA) == 0x17C, "workA");
static_assert(offsetof(CProductionBuildingRole, workB) == 0x17D, "workB");
static_assert(offsetof(CProductionBuildingRole, listA) == 0x184, "listA");
static_assert(offsetof(CProductionBuildingRole, listAEnd) == 0x188, "listAEnd");
static_assert(offsetof(CProductionBuildingRole, listACap) == 0x18C, "listACap");
static_assert(offsetof(CProductionBuildingRole, listB) == 0x194, "listB");
static_assert(offsetof(CProductionBuildingRole, listBEnd) == 0x198, "listBEnd");
static_assert(offsetof(CProductionBuildingRole, listBCap) == 0x19C, "listBCap");
static_assert(offsetof(CProductionBuildingRole, listC) == 0x1A4, "listC");
static_assert(offsetof(CProductionBuildingRole, listCEnd) == 0x1A8, "listCEnd");
static_assert(offsetof(CProductionBuildingRole, listCCap) == 0x1AC, "listCCap");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
void CC_THISCALL S4R_CProductionBuildingRole_Destruct(game::roles::buildings::CProductionBuildingRole *self);
game::roles::buildings::CProductionBuildingRole *CC_THISCALL S4R_CProductionBuildingRole_ScalarDeleting(game::roles::buildings::CProductionBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_CProductionBuildingRole_Dump(game::roles::buildings::CProductionBuildingRole *self, void *stream);
int CC_THISCALL S4R_CProductionBuildingRole_TypeId(game::roles::buildings::CProductionBuildingRole *self);
void CC_THISCALL S4R_CProductionBuildingRole_SetType(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *building);
uint32_t CC_THISCALL S4R_CProductionBuildingRole_FindInSecondList(game::roles::buildings::CProductionBuildingRole *self, int kind);
uint32_t CC_THISCALL S4R_CProductionBuildingRole_FindInEitherList(game::roles::buildings::CProductionBuildingRole *self, int kind);
void CC_THISCALL S4R_CProductionBuildingRole_SetListMarks(game::roles::buildings::CProductionBuildingRole *self, int unused, uint8_t set);
uint8_t CC_THISCALL S4R_CProductionBuildingRole_ReturnTrueSlot10(game::roles::buildings::CProductionBuildingRole *self);
uint8_t CC_THISCALL S4R_CProductionBuildingRole_ReturnTrueSlot11(game::roles::buildings::CProductionBuildingRole *self);
void CC_THISCALL S4R_CProductionBuildingRole_Slot6(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x436370 */
void CC_THISCALL S4R_CProductionBuildingRole_Slot3(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x436690 */
void CC_THISCALL S4R_CProductionBuildingRole_Slot22(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x437120 */
uint8_t CC_THISCALL S4R_CProductionBuildingRole_Slot19(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x436520 */
void CC_THISCALL S4R_CProductionBuildingRole_StepAndDraw(game::roles::buildings::CProductionBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CProductionBuildingRole_NoOpSlot17(game::roles::buildings::CProductionBuildingRole *self, int unused);
void CC_THISCALL S4R_CProductionBuildingRole_NoOpSlot23(game::roles::buildings::CProductionBuildingRole *self, int a, int b);
int CC_THISCALL S4R_CProductionBuildingRole_ReturnFourSlot28(game::roles::buildings::CProductionBuildingRole *self);
uint8_t CC_THISCALL S4R_CProductionBuildingRole_SumListASlot10BelowEight(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x436810 (ret 4; obj unused) */
uint8_t CC_THISCALL S4R_CProductionBuildingRole_AllListBSlot10Hold(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x436B40 (ret 4; obj unused) */
uint8_t CC_THISCALL S4R_CProductionBuildingRole_PickListEntry(game::roles::buildings::CProductionBuildingRole *self); /* 0x436860 (ret 0) */
game::roles::buildings::CProductionBuildingRole *CC_THISCALL S4R_CProductionBuildingRole_ConstructForLoad(game::roles::buildings::CProductionBuildingRole *self, void *stream); /* 0x435F90 (ret 4) */

#endif
