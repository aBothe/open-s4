/* game/roles/buildings/CSmallTempleRole.hpp - the small temple's building role (RTTI CSmallTempleRole, vtable 0x5C4A10),
   derived from IBuildingRole. The object is 0x184 bytes (the factory at 0x425032 pushes 0x184): the 0x178 bytes of
   IBuildingRole, then the three fields below.
   Rebuilt here: slots 0, 1, 2, 5, 6, 7, 10, 11, 13, 14, 17, 18, 23 and 28 (0x4257E0, 0x4394D0, 0x425820, 0x439970,
   0x439590, 0x439550, 0x4257F0, 0x425800, 0x4257A0, 0x4257B0, 0x4257C0, 0x439C40, 0x425810, 0x4257D0).
   Also rebuilt: slots 3 (0x439810), 19 (0x4396B0) and 22 (0x439AB0); their SEH frames only clean up, see the .cpp.
   Not rebuilt: the stream constructor (0x439440) and the factory (0x42502x, the allocation). */
#ifndef S4R_CSMALLTEMPLEROLE_HPP
#define S4R_CSMALLTEMPLEROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CSmallTempleRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CSmallTempleRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CSmallTempleRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CSmallTempleRole(Created created) : IBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Slot3(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetEntry(object); }
    uint8_t VirtualSlot10() override { return ReturnTrue() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrue11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZero13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(Word17C(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOp17(static_cast<int>(value)); return 0; }
    void VirtualSlot18(int32_t value, uint8_t set) override { SetFlag10(static_cast<int>(value), set != 0); }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, id) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOp23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::smallTempleRole; } /* the role's type id (slot 0) */
    /* 0x4257E0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x6293DC) */
    int TypeId() override;

    /* 0x439970 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5, the drawing of the building into
       the out block: the base step, the building image (0x586370) with the object's tribe and word +0x0C, the player's colour
       at +0x2CB, the level image (0x586770) at +0x68..+0x74 when the level is set, the base images (0x429930), the target's
       image at +0xC8 when byte +0x1D is 1, and the pile record at +0x218 when the object at word +0x17C is a pile with byte +0x49 1. */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x439590 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the piles of the temple: the base init
       (0x42A160), then the active flag and dword +0x180 and word +0x17C are cleared; for each of the entry's records (count
       the signed byte +0x39, 0x10 bytes each) the pile is created (CPileManager::Create) at the object's cell plus the record's
       offsets; the pile gets the object's id (0x41A400); bit 0x100 of the pile's flags is cleared when byte +0x41 is 1; word
       +0x17C gets the pile when byte +0x3F is 1. Then slot 30 on this (the object), and slot 22 (the object, 0) when bit 0x200
       is set in the object's flags. */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x439AB0 (thiscall, two arguments: the object and a flag byte; ret 8): virtual slot 22, the selection message (see the .cpp) */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* 0x439810 (thiscall, one argument: the object; ret 4): virtual slot 3, the logic step of the temple (see the .cpp) */
    void Slot3(game::simulation::ObjectBase *obj);

    /* 0x4396B0 (thiscall, two arguments: the object and the target id; ret 8; returns true): virtual slot 19. Calls slot 18 (the
       object, 0) first. When byte +0x1D is set, the statistic 0x4B7430 gets the object's player; else +0x1D is set, the target id
       is stored, and when the object has bit 0x1000 it gets the event (slot 31) with the owner id. Then the target loses 0x100,
       gets 0x80000 and its byte +0x46 becomes 10; the role's +0x24 and +0x28 get the placement of the owner (x87, see the .cpp).
       Last, the state: a nonzero byte +0x1E0 of the entry gives flag05 = 0, state 2 and RegisterForLogicUpdate(0x0E), else
       RegisterForLogicUpdate(0x1F). The original's EH frame is not reproduced (see the .cpp). */
    bool Slot19(game::simulation::ObjectBase *obj, uint32_t id);

    /* 0x4257D0 (thiscall, no arguments; ret 0): virtual slot 28, the small temple's kind number (0x10) */
    int Kind();

    /* 0x4394D0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump: the base dump, then the
       constant 1 (unsigned), the word at +0x17C and the dword at +0x180 */
    void Dump(io::stream::TextWriter &stream) override;
    /* 0x439430 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) runs on this, under the unwind action the base vptr store (0x41D840); then the vtable 0x5C4A10, the
       version (must be 1), the word servedPileId and the dword dword180. */
    CSmallTempleRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x425820 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Sets the vptr to
       IBuildingRole (0x5C4244); with bit 0 of the flags the block is freed. Returns the object. */
    IBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x439550 (thiscall, one argument: the object; ret 4): virtual slot 7, the building-type entry of the object */
    void SetEntry(game::simulation::ObjectBase *obj);

    /* 0x439C40 (thiscall, two arguments: an unused value and the flag; ret 8): virtual slot 18. The object of the id at +0x17C
       gets (flag) the bit 0x10 of its flags at +0x14 (set when the flag is nonzero, cleared otherwise). */
    void SetFlag10(int unused, bool on);

    /* 0x439A80 (thiscall, one stack argument that the original never reads; ret 4; not virtual): the object of the role's word
       servedPileId (CObjectList, by id) has its virtual slot 10 run; true when that value (the full eax) is not zero. */
    bool TargetSlot10NonZero();

    /* 0x4257F0 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
    bool ReturnTrue();

    /* 0x425800 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
    bool ReturnTrue11();

    /* 0x4257A0 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
    int ReturnZero13(int unused);

    /* 0x4257B0 (thiscall, one argument; ret 4): virtual slot 14, returns the word at +0x17C */
    int Word17C(int unused);

    /* 0x4257C0 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOp17(int unused);

    /* 0x425810 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOp23(int a, int b);

    /* the fields after the building role's 0x178 bytes */
    ::game::buildings::BuildingFootprint *entry;      /* +0x178: the building-type entry of the object, set by SetEntry (table 0x68CFB0, 0x350 bytes each) */
    uint16_t  servedPileId;    /* +0x17C: the id of the object the role serves (its index in CObjectList), set by the state code */
    uint32_t  dword180;   /* +0x180: printed by the dump; written by the original state code (not rebuilt) */
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CSmallTempleRole, entry) == 0x178, "entry");
static_assert(offsetof(CSmallTempleRole, servedPileId) == 0x17C, "servedPileId");
static_assert(offsetof(CSmallTempleRole, dword180) == 0x180, "dword180");
#pragma clang diagnostic pop
static_assert(sizeof(CSmallTempleRole) == 0x184, "the small temple role is 0x184 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CSmallTempleRole_TypeId(game::roles::buildings::CSmallTempleRole *self);
int CC_THISCALL S4R_CSmallTempleRole_Kind(game::roles::buildings::CSmallTempleRole *self);
game::roles::buildings::CSmallTempleRole *CC_THISCALL S4R_CSmallTempleRole_ConstructForLoad(game::roles::buildings::CSmallTempleRole *self, void *stream); /* 0x439430 (thiscall, ret 4) */
void CC_THISCALL S4R_CSmallTempleRole_Dump(game::roles::buildings::CSmallTempleRole *self, void *stream);
game::roles::IBuildingRole *CC_THISCALL S4R_CSmallTempleRole_ScalarDeleting(game::roles::buildings::CSmallTempleRole *self, unsigned flags);
void CC_THISCALL S4R_CSmallTempleRole_SetEntry(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CSmallTempleRole_SetFlag10(game::roles::buildings::CSmallTempleRole *self, int unused, uint8_t on);
uint8_t CC_THISCALL S4R_CSmallTempleRole_ReturnTrue(game::roles::buildings::CSmallTempleRole *self);
uint8_t CC_THISCALL S4R_CSmallTempleRole_ReturnTrue11(game::roles::buildings::CSmallTempleRole *self);
int CC_THISCALL S4R_CSmallTempleRole_ReturnZero13(game::roles::buildings::CSmallTempleRole *self, int unused);
int CC_THISCALL S4R_CSmallTempleRole_Word17C(game::roles::buildings::CSmallTempleRole *self, int unused);
void CC_THISCALL S4R_CSmallTempleRole_NoOp17(game::roles::buildings::CSmallTempleRole *self, int unused);
void CC_THISCALL S4R_CSmallTempleRole_NoOp23(game::roles::buildings::CSmallTempleRole *self, int a, int b);
void CC_THISCALL S4R_CSmallTempleRole_StepAndDraw(game::roles::buildings::CSmallTempleRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x439970 */
void CC_THISCALL S4R_CSmallTempleRole_Slot6(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj); /* 0x439590 */
void CC_THISCALL S4R_CSmallTempleRole_Slot22(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x439AB0 */
void CC_THISCALL S4R_CSmallTempleRole_Slot3(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj); /* 0x439810 */
uint8_t CC_THISCALL S4R_CSmallTempleRole_Slot19(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x4396B0 */
uint8_t CC_THISCALL S4R_CSmallTempleRole_TargetSlot10NonZero(game::roles::buildings::CSmallTempleRole *self, const void *unused); /* 0x439A80 (ret 4) */

#endif
