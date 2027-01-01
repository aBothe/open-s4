/* game/objects/CBuilding.hpp - the building object of the shared object table (RTTI CBuilding, vtable 0x5C464C in the exe), a C++
   class derived from IAnimatedEntity, with the kind ObjectKind::Building (the byte at +0x0A is 8). It replaces the older guess game::simulation::Building (Building.hpp):
   the RTTI name is CBuilding, and the size is 0x68 (the object allocator is called with 0x68 by the load caller 0x409D40).

   The role at +0x58 is an IBuildingRole (the building role interface, RTTI vtable 0x5C4244), not an ISettlerRole: the role factory
   0x425A40 (building type -> role class, kept original) returns it, and the code calls these role slots: 2 (scalar deleting, flag 1),
   4 (IBuildingRole::BaseStep, called by RoleBaseStep with this), 6 (the constructor passes this), 7 (Refresh), 23 (the event of
   HandleEventInRole), 27 (ScaledCount, the damage of SubHealthByRole), 28 and 1 (the save), and 31 (RemoveIdAndNotifyRole).
   The role is owned when the byte at +0x54 is set (then the destructor frees it through slot 2). See BUGS.md and docs/open-points.md
   for the open part.

   The event vector at +0x34 is a msvc6::Vector<CEntityEvent> (its allocator object is the byte at +0x34, the three pointers at
   +0x38, +0x3C and +0x40) of 0x18-byte CEntityEvent records (vtable 0x5C2524). The allocator byte holds the byte the original's
   caller left at the id's address (the id's low byte, see CBuilding.cpp); it is not a flag.
   The object list at +0x5C is an ObjectIdList (game/objects/ObjectIdList.hpp, 12 bytes: the unused dword, the sentinel node at
   +0x60, the count at +0x64), the list of the objects that are attached to this building (see NotifyEach and AppendIdAndNotify).

   Rebuilt here: the creation constructor 0x41EBB0, the load constructor 0x41EFF0, the destructor body 0x41EE60 and the scalar
   deleting destructor 0x41EDF0 (slot 2). Kept original: the after-load step 0x41F880, the sub-object helpers 0x4204B0, 0x420500, 0x47A340 and the
   role factory 0x425A40. The building pool alloc and free (0x41EF40 and 0x41EFB0) are CBuildingLists::AllocBlock / FreeBlock. */
#pragma once

#include "game/cheats/NonOriginalCheatsFlag.hpp"
#include "game/buildings/BuildingMaskList.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/DrawRecord.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "msvc6_vector.h"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/tasks/CEntityEvent.hpp"

namespace game {
namespace roles {
class IBuildingRole;
}
}

namespace game::simulation {

class CBuilding : public IAnimatedEntity {
public:
    /* the kinds of the object table that are of this class (CObjectList::Get) */
    static constexpr bool AcceptsKind(ObjectKind kind) { return kind == ObjectKind::Building; }

    /* 0x41EBB0 (thiscall, seven arguments; ret 0x1C): the creation constructor. ObjectBase::Construct(id) runs first, then
       the object's own fields, the footprint from the table at 0x68CFB0, the trace line (0x41EDD0 for the entry), and the
       role's slot 6 with this. x and y are the position, type the building type, player the owner, roleOwned the byte at
       +0x54, role the building role (+0x58), id the entity id. */
    CBuilding(int x, int y, int type, int player, uint8_t roleOwned, game::roles::IBuildingRole *role, int id);

    /* 0x41EFF0 (thiscall, one argument: the stream; ret 4): the load constructor of a building from a save. The base load
       0x4709C0, the list load ObjectIdList::Load (0x47A340), the version (must be 1, else the "CBuilding" exception of the
       original is thrown), three ints (+0x48, +0x4C, +0x50), the ushort (+0x46), the type (a short), and the role from the
       factory 0x425A40 (the owned flag and the old role are handled as in the original). */
    explicit CBuilding(io::stream::TextReader &stream);

    /* 0x41EE60 (the destructor body; slot 2 is 0x41EDF0): the list at +0x5C is emptied (EraseNode per node, then the head
       is freed) and the owned role gets its slot 2 with 1; then ~IAnimatedEntity clears and frees the CEntityEvent records
       and runs ObjectBase::Destruct. The original's EH frame (0x5B2263) is not reproduced. */
    ~CBuilding() override;

    /* the block goes back to the building pool (CBuildingLists::FreeBlock) */
    static void operator delete(void *block);

    /* the virtual slots, in the order of the exe's vtable 0x5C464C; the others are the base's */
    int SaveClassId() override { return ReturnGlobal628180(); }                              /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override { Save(stream); }                  /* 1 */
    void ClearSelectionMarks() override { Refresh(); }                                       /* 3 */
    void EntitySlot4() override { RemoveFromWorld(); }                                       /* 4 */
    DrawRecord *UpdateImage() override { return StepAndDraw(); }                             /* 5 */
    void ApplyDamage(int amount) override { SubHealthByRole(amount); }                       /* 8 */
    void EntitySlot16(int value) override { RemoveIdAndNotifyRole(value); }                  /* 16 */
    void EntitySlot17(int first, int second) override { SetWord46WhenZero(first, second); }  /* 17 */
    unsigned EntitySlot18(int value) override { return ReturnWord46WhenZero(value); }        /* 18 */
    void TickLogic() override { LogicUpdate(); }                                             /* 25 */
    void ReactToEvent(tasks::CEntityEvent *event) override { HandleEventInRole(event); }     /* 27 */
    virtual int32_t RoleBaseStep();                                                          /* 28: 0x41ED90 */
    virtual void AppendIdNode(int32_t id);                                                   /* 29: 0x420340 */
    virtual void NotifyListWhere(int32_t value, void *object);                               /* 30: 0x420390 */
    virtual void NotifyIds(int32_t value);                                                   /* 31: 0x420380 */

    /* 0x4203B0 (thiscall, no arguments; ret 0): virtual slot 25, the building's work of one tick: when no event was handled
       (ConvertEventIntoGoal), the role's slot 3 gets the building. */
    /* 0x41EDA0 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x628180. The name is a guess: the global's
       meaning is not known (no other reader of 0x628180 in the rebuild; the same shape as CPile's getter of 0x627750). */
    int32_t ReturnGlobal628180();
    /* the dword at 0x628180, returned by ReturnGlobal628180; its meaning is not known yet */
    static int32_t &Global628180() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::building); }

    /* 0x420300 (thiscall, one argument: the value; ret 4; not virtual): when the script manager's count (+0x4A0) is above zero,
       FireEvent(0x11, the type word +0x0C, value, 1) runs on the manager. Then the role at +0x58 gets its virtual slot 17 with the
       value, and the eax of that call is the result (no other store). The name is a guess from the callers' comments ("the
       building's release"). The rebuilt pile wrappers that call it drop the result (see CBuildingSitePileRole.cpp). */
    uint32_t ReleaseToRole(uint32_t value);

    /* 0x420400 (thiscall, one argument: the flag; ret 4; virtual slot 18): returns 0 when the flag is nonzero, else the word at +0x46 (word46), zero-extended */
    uint16_t ReturnWord46WhenZero(int32_t flag);

    /* 0x420290 (thiscall, no arguments; ret 0): the cell index of the second point (+0x4C: x in the low word, y in the high word)
       on the grid of the map width (the global at 0x6829A8): row * width + column, the row taken as a signed high word */
    int32_t CellOfPoint4C() const;

    /* 0x4202D0 (thiscall, no arguments; plain ret; virtual slot none, called by address from CEcoManager slot 24): the high
       word of the dword at +4 of the tile record of the cell that CellOfPoint4C gives. The cell's word is the record index
       from the table at 0x681DFC (one word per cell); the records are 20 bytes each, from 0x9040F8. The name is a guess. */
    uint32_t CellRecordHighWord() const;

    /* 0x4203D0 (thiscall, two arguments: the flag, the value; ret 8; virtual slot 17): when the flag is zero, stores the low word of the value at +0x46 and sets bit 0x20 of the word at +0x14 when the value is above zero, else clears it */
    void SetWord46WhenZero(int32_t flag, int32_t value);

    /* 0x420420 (thiscall, one argument: the damage; ret 4; virtual slot 8, SubHealth): the building's override of ObjectBase::SubHealth.
       The role's slot 27 (ScaledCount) gives the count n of the damage; when n is above zero it is taken from health (+0x21). When
       n reaches the health, the health is zeroed and, unless bit 0x20000000 of serial (+0x04) is set, the role's slot 29 gets this
       and 0x41FBA0 runs with 0 (that function is not rebuilt). The bit's meaning is not known. */
    void SubHealthByRole(int32_t damage);

    /* 0x41F160 (thiscall, one argument: the stream; ret 4; virtual slot 1): the save of the building. The base part goes first
       (0x470B10, the shared base save), then the object list at +0x5C (WriteObjectIds), then the fields, each written as ' ' value ' ':
       the version 1, the three ints (+0x48, +0x4C, +0x50), the ushort (+0x46), the type byte (+0x44), and the role's slot 28 byte;
       the role's slot 1 (its dump to the stream) ends it. */
    void Save(io::stream::TextWriter &stream);

    /* 0x41F270 (thiscall, no arguments; ret 0; virtual slot 3): clears the flag bits 9 and 10 (0x472840), registers the building
       (0x526010), the role's slot 7 gets this, and when the role's object at +0x178 is set, its byte +6 is nonzero and field14 has
       bit 0x2000000, 0x42A690 runs on the role with this (not rebuilt). The name is a guess. */
    void Refresh();

    /* 0x41F8E0 (thiscall, no arguments; ret 0; virtual slot 5, the draw step): the object's image record. When the pick flag
       byte 0x794C02 (A) or 0x794BCC (B) is set, 0x470E50 runs on this (RecordOnScreenValue; the name is a guess). Then the two
       record dwords word58 (0x732CF0) and progress (0x732CF4) are cleared, the role's slot 5 gets this and the draw
       block DRAW_RECORD_BLOCK (0x732C98) and fills it with the building image, DRAW_KIND (0x732F60) gets the kind byte +0x0A,
       DRAW_FLAG (0x732F62) gets 1 when (field14 & 0x80100) == 0x100, and DRAW_STATE_KIND (0x732CAE) gets 0x1C when field14 bit
       0x200 is set, else 0. The function returns DRAW_RECORD_BLOCK. The record's readers are not in the repo (the draw code is
       original). */
    DrawRecord *StepAndDraw();

    /* 0x470E50 (thiscall, no arguments; ret 0): the name is a guess. This is not a building method of the original's code:
       the function sits in the object range and tests the object's kind (8 is a building). When the owner nibble (+0x20 >> 4)
       is the player 0x794BD0 and the colour test (0x794BFC mode, 0x794BE4 saved) passes, and the IGfxEngine projection (0x5C1230)
       of +0x18 lies inside the 0x794BD4..0x794BE0 range, the 16-bit value at +0x08 is appended to the u16 vector
       0x794BF0..0x794BF8 (0x794BE4 is saved when 0x794BCC is 0). The vector grows by size + max(size,1) words through the game heap. */
    void RecordOnScreenValue();

    /* 0x471130 (thiscall, one argument: the event; ret 4; virtual slot 20): the name is a guess. The event is traced into the
       sync ring (format 0x62C6FC: this word +8, event, type), the building gets 0x470C70 with 1 when field14 bit 0x20000000 is clear,
       and the event is appended to the event vector (+0x34) with the copy and grow of the original (CEntityEvent records). */
    void PostEvent(const game::tasks::CEntityEvent *event);
    /* 0x41F2B0 (thiscall, no arguments; ret 0; virtual slot 4): the building leaves the map: its map cell is released, the cell's
       building word is cleared when flag bit 24 of +0x14 is set, a CEntityEvent (event 9) goes to the object list at +0x5C (each
       object's slot 20), the list is cleared, the object of the id at +0x46 gets its slot 16, the manager unregisters the logic
       update, the id leaves its building count, and the AI manager's slot 11 gets the event. The name is a guess. */
    void RemoveFromWorld();

    /* NotifyListWhere (slot 30, 0x420390) forwards both arguments to the list walk 0x47A270 with the object list at +0x5C as
       its this (the walk's name is a guess; it calls the object's slot 0 and then slot 20). NotifyIds (slot 31, 0x420380):
       the object list at +0x5C gets NotifyEach with the value (see ObjectIdList). */

#if S4R_NON_ORIGINAL_CHEATS
    /* not in the original (the cheat "!cornucopia"): the production and deliver piles in the object list at +0x5C are filled
       with CPile::AddAmount, up to eight goods less the room reserved for goods on their way */
    void FillGoodPiles();
#endif

    /* 0x420360 (thiscall, one argument: the value; ret 4; virtual slot 16): removes the value from the object list at +0x5C (RemoveIdAndNotify), then calls virtual slot 31 of the role at +0x58 with this and the value */
    void RemoveIdAndNotifyRole(int32_t value);

    /* 0x42A660 (stdcall-like: the building and the id as two stack arguments, ret 8; ecx is not read, so this is static): the id
       leaves the object list at +0x5C of the building through RemoveIdAndNotify (0x47A140, rebuilt). The callers cast it as
       thiscall with (this, object, id); that pushes the same two stack arguments, so the first one is the building. */
    static void RemoveIdFromObjects(CBuilding *building, uint32_t id);

    /* RoleBaseStep (slot 28, 0x41ED90) calls virtual slot 4 of the role at +0x58 (IBuildingRole::BaseStep, 0x429E00) with
       this and returns its result. */

    /* 0x41EDB0 (thiscall, one argument: the event; ret 4; virtual slot 27, HandleEvent): calls virtual slot 23 of the role at +0x58
       with this and the event, and returns its result. The role's slot 23 is not rebuilt, so its meaning is not known. */
    int32_t HandleEventInRole(const game::tasks::CEntityEvent *event);

    /* AppendIdNode (slot 29, 0x420340) appends the id to the list at +0x5C (AppendIdAndNotify); the value is the word +8 of
       this building, and the object of the id gets virtual slot 17 with (0, that word). */

    /* 0x4202B0 (thiscall, no arguments; ret 0): the cell index of the footprint's first point (+0x48: x low word, y high word, signed),
       that is y * the map width (the dword at 0x6829A8) + x. Called by address from CBigTempleRole and others. */
    uint32_t FootprintCellIndex();

    /* 0x41F880 (thiscall, no arguments; ret 0): the after-load step. Kind 1 with word +0x0C 0x2F and kind 2 with 0x30 call the tiling
       object's virtual slot 5 (the kind is byte +0x20 & 0xF). */
    void AfterLoadStep();
    /* 0x41FBA0 (thiscall, one stack argument: the low byte of value; ret 4): the removal step of a building whose health ran out (see SubHealthByRole). Sends a removal event on the event path, else clears the cell entry of a kind-8 building and calls the tiling and role slots; then stores value in byte +0x25 and removes the map object unless the event path ran. Returns the eax the original leaves at its ret 4: the result of the role's virtual slot 11 (the role at +0x58), on every path. */
    uint32_t RemoveFromMap(uint8_t value);
    /* 0x41F570 (thiscall, no arguments; ret 0): marks the footprint of this building in the cell maps A (0x681E04) and B (0x681CF0); four passes over the type record lists, with virtual slots 0x1C, 0x0C and 0x10 of the object at 0x5F916C; ends with the after-load step. */
    void MarkFootprint();
    /* the state of a walk over the set bits of a row mask list (FootprintWalk; 0x420250 starts it) */
    struct FootprintWalkBlock {
        const game::buildings::BuildingMaskList *list; /* +0x00 */
        int32_t  xBase;      /* +0x04: the column every row starts at */
        int32_t  yBase;      /* +0x08 */
        uint32_t current;    /* +0x0C: the bits of the row's mask still to visit */
        uint32_t nextIndex;  /* +0x10: the next mask of the list */
        uint32_t column;     /* +0x14 */
        uint32_t row;        /* +0x18 */
    };
    static_assert(sizeof(FootprintWalkBlock) == 0x1C, "FootprintWalkBlock size");

    /* 0x41FE40 (thiscall, no arguments; ret 0): the footprint walk of the building (pass over the list at +0x2D4, then the walks over +0x330 and +0x340 when byte +6 of the type is set). */
    void FootprintWalk();
    /* 0x41FA60 (thiscall, no arguments; ret 0; the eax is the result of the role's virtual slot 11, and the three jumps to 0x41FA60
       return it too): the removal of a building by the network command 0x138A (the name is a guess). See the .cpp. */
    uint32_t Demolish();

    /* 0x41F3D0 (thiscall, no arguments; ret 0): the building becomes an owned one (CBuilding_BecomeOwned.cpp). Its counters
       move from unowned to owned (AddToCounter 0x426250, twice), the statistic gets 0x4B92C0 and 0x4B9420 with (player, type, 1),
       the AI manager's slot 11 gets the event 6 with (player, id), the role comes from the factory 0x424AF0 (building type, race,
       0) and replaces the old one (the old one is freed when owned), the role's slot 6 gets this, the flags get bit 16, and when
       the type is 0x22 and the player is the local one, a message is shown. The eax left by the original is not kept: it is the
       result of the last call or the flag test, and it is not reproduced. The original's EH frame (handler 0x5B22C8) has no
       catch block; it only destroys the temporary role holder, which is empty on the normal path. */
    void BecomeOwned();

    void LogicUpdate();

    /* 0x462AE0 (thiscall, one stack argument: the object table index of the settler; ret 4): the building gives the settler
       back (CBuilding_Release.cpp): the settler's cell word, its flags and task are released, it leaves the selection and
       the settler pool, then this building's flags are cleared and its update 0x469AF0 runs. */
    void ReleaseSettler(unsigned index);

    /* 0x4262E0 (cdecl, one argument: the building type index; ret 0; static, reads only the table): true when the byte +0x1DD of the
       type's 0x350-byte record at 0x68CFB0 is 0x0A or 0x0F. The name is a guess from the use (IBuildingRole's level part waits while
       it is false); the original's comment said "adds 0xC to the flags", which the disassembly does not show. */
    static bool StateTest(unsigned typeIndex);
    /* 0x426310 (cdecl, one argument (the building type); ret 0): true when the type is 0x34 to 0x39 or 0x4E to 0x4F. The meaning of
       the group is not known. Static. */
    static bool IsTypeGroupA(unsigned typeIndex);
    /* 0x426340 (cdecl, one argument (the building type); ret 0): true when the type is 0x3A to 0x3F or 0x4C to 0x4D (signed
       compares). The meaning of the group is not known. Static. */
    static bool IsTypeGroupB(unsigned typeIndex);
    /* 0x425A40 (cdecl, two arguments: the stream, the building type; ret 0): the building role loader. Static. The persistence
       reader 0x4088D0 (S4R_PersistenceRegistry_ReadObject) reads an object from the stream. The original casts it by
       __RTDynamicCast (0x5B03B0, the isReference flag 1) to the role class of the type (types 0..0x15); here the type id is
       compared. A null object stays null; a wrong class throws as ThrowUnknownRoleType does. A type above 0x15 does not read the
       stream: it runs the original's throw path at 0x425CD0 (ThrowUnknownRoleType). */
    static game::roles::IBuildingRole *LoadRole(void *stream, unsigned type);
    /* 0x425CD0 (cdecl, no arguments; ret 0; does not return): the throw of LoadRole's default case. The exception object is
       the vtable 0x5C1B88 only (as 0x404200 stores it) and is thrown with the throw info 0x60C650. Static. */
    static void ThrowUnknownRoleType();

    /* the fields past IAnimatedEntity, by the original's offsets. The names come from the code that reads or writes them.
       Of the base's fields: animationFrame and graphicsJob are only zeroed here; byte25 is read as the data of the removal
       event; prevInList and nextInList link the buildings of the same player and type (CBuildingLists); lastStepTick is the
       game tick of the last role base step (IBuildingRole::BaseStep, 0x429E00). events.alloc is the id's low byte (see
       CBuilding.cpp). */
    uint8_t  buildingType;           /* +0x44: the building type (the byte of the type argument; the save writes it) */
    uint8_t  byte45;                 /* +0x45: zeroed by the constructor; the meaning is not known */
    uint16_t word46;                 /* +0x46: zeroed by the constructor, read by the load */
    int      point48;                /* +0x48: the first point of the footprint (x in the low word, y in the high word) */
    int      point4C;                /* +0x4C: the second point (the same value as +0x50 at construction) */
    int      point50;                /* +0x50 */
    uint8_t  roleOwned;              /* +0x54: nonzero when the role object belongs to the building (freed with it) */
    game::roles::IBuildingRole *role; /* +0x58: the building role object (IBuildingRole, see above) */
    ObjectIdList objects;            /* +0x5C: the list of attached object ids (12 bytes: the unused dword, the sentinel, the count) */
};

static_assert(sizeof(CBuilding) == 0x68, "CBuilding size");
static_assert(offsetof(CBuilding, prevInList) == 0x28, "prevInList");
static_assert(offsetof(CBuilding, nextInList) == 0x2A, "nextInList");
static_assert(offsetof(CBuilding, buildingType) == 0x44, "buildingType");
static_assert(offsetof(CBuilding, byte45) == 0x45, "byte45");
static_assert(offsetof(CBuilding, word46) == 0x46, "word46");
static_assert(offsetof(CBuilding, point48) == 0x48, "point48");
static_assert(offsetof(CBuilding, point4C) == 0x4C, "point4C");
static_assert(offsetof(CBuilding, point50) == 0x50, "point50");
static_assert(offsetof(CBuilding, roleOwned) == 0x54, "roleOwned");
static_assert(offsetof(CBuilding, role) == 0x58, "role");
static_assert(offsetof(CBuilding, objects) == 0x5C, "objects");

}

/* the hook entries (thiscall unless noted) */
game::simulation::CBuilding *CC_THISCALL S4R_CBuilding_Construct(game::simulation::CBuilding *self, int x, int y, int type, int player,
                                                                 uint8_t roleOwned, game::roles::IBuildingRole *role, int id);
game::simulation::CBuilding *CC_THISCALL S4R_CBuilding_ConstructForLoad(game::simulation::CBuilding *self, void *stream);
void CC_THISCALL S4R_CBuilding_AfterLoadStep(game::simulation::CBuilding *self); /* 0x41F880 (ret 0) */
uint32_t CC_THISCALL S4R_CBuilding_RemoveFromMap41FBA0(game::simulation::CBuilding *self, uint32_t value); /* 0x41FBA0 (ret 4; eax = the role's slot 11 result) */
void CC_THISCALL S4R_CBuilding_MarkFootprint41F570(game::simulation::CBuilding *self); /* 0x41F570 (ret 0) */
void CC_THISCALL S4R_CBuilding_FootprintWalk41FE40(game::simulation::CBuilding *self); /* 0x41FE40 (ret 0) */
uint32_t CC_THISCALL S4R_CBuilding_Demolish(game::simulation::CBuilding *self); /* 0x41FA60 (ret 0; eax = the slot 11 result) */
void CC_THISCALL S4R_FootprintBlockInit420250(void *block); /* 0x420250 (ret 0): initialises the footprint walk block (vector at +0, x at +4, y at +8) */
void CC_THISCALL S4R_CBuilding_LogicUpdate(game::simulation::CBuilding *self);
int32_t CC_THISCALL S4R_CBuilding_ReturnGlobal628180(game::simulation::CBuilding *self);
uint32_t CC_THISCALL S4R_CBuilding_ReleaseToRole420300(game::simulation::CBuilding *self, uint32_t value); /* 0x420300 (ret 4) */
uint32_t CC_THISCALL S4R_CBuilding_FootprintCellIndex(game::simulation::CBuilding *self);
int32_t CC_THISCALL S4R_CBuilding_ReturnWord46WhenZero(game::simulation::CBuilding *self, int32_t flag);
int32_t CC_THISCALL S4R_CBuilding_CellOfPoint4C(game::simulation::CBuilding *self);
uint32_t CC_THISCALL S4R_CBuilding_CellRecordHighWord(game::simulation::CBuilding *self); /* 0x4202D0 */
void CC_THISCALL S4R_CBuilding_NotifyListWhere(game::simulation::CBuilding *self, int32_t value, void *object);
void CC_THISCALL S4R_CBuilding_SubHealthByRole(game::simulation::CBuilding *self, int32_t damage); /* 0x420420 */
bool CC_CDECL S4R_CBuilding_StateTest(unsigned typeIndex); /* 0x4262E0 */
bool CC_CDECL S4R_CBuilding_IsTypeGroupA(unsigned typeIndex); /* 0x426310 (ret 0) */
bool CC_CDECL S4R_CBuilding_IsTypeGroupB(unsigned typeIndex); /* 0x426340 (ret 0) */
game::roles::IBuildingRole *CC_CDECL S4R_CBuilding_LoadRole(void *stream, unsigned type); /* 0x425A40 (ret 0) */
void CC_CDECL S4R_CBuilding_ThrowUnknownRoleType(void); /* 0x425CD0 (ret 0; does not return) */
void CC_THISCALL S4R_CBuilding_Save(game::simulation::CBuilding *self, void *stream);
void CC_THISCALL S4R_CBuilding_Refresh(game::simulation::CBuilding *self);
game::simulation::DrawRecord *CC_THISCALL S4R_CBuilding_StepAndDraw(game::simulation::CBuilding *self);
void CC_THISCALL S4R_CBuilding_SetWord46WhenZero(game::simulation::CBuilding *self, int32_t flag, int32_t value);
void CC_THISCALL S4R_CBuilding_NotifyIds(game::simulation::CBuilding *self, int32_t value);
void CC_THISCALL S4R_CBuilding_RemoveIdAndNotifyRole(game::simulation::CBuilding *self, int32_t value);
int32_t CC_THISCALL S4R_CBuilding_RoleBaseStep(game::simulation::CBuilding *self); /* 0x41ED90 */
int32_t CC_THISCALL S4R_CBuilding_HandleEventInRole(game::simulation::CBuilding *self, const game::tasks::CEntityEvent *event); /* 0x41EDB0 */
void CC_THISCALL S4R_CBuilding_AppendIdNode(game::simulation::CBuilding *self, int32_t id);
void CC_THISCALL S4R_CBuilding_Destruct(game::simulation::CBuilding *self);
void CC_THISCALL S4R_CBuilding_ReleaseSettler(game::simulation::CBuilding *self, unsigned index);
game::simulation::CBuilding *CC_THISCALL S4R_CBuilding_ScalarDeleting(game::simulation::CBuilding *self, unsigned flags);
void CC_THISCALL S4R_CBuilding_RecordOnScreenValue(game::simulation::CBuilding *self);
void CC_THISCALL S4R_CBuilding_PostEvent(game::simulation::CBuilding *self, const game::tasks::CEntityEvent *event);
void CC_THISCALL S4R_CBuilding_RemoveFromWorld(game::simulation::CBuilding *self);
void CC_THISCALL S4R_CBuilding_BecomeOwned41F3D0(game::simulation::CBuilding *self); /* 0x41F3D0 (ret 0) */
void CC_STDCALL S4R_CBuilding_RemoveIdFromObjects_42A660(game::simulation::CBuilding *building, uint32_t id); /* 0x42A660 (stdcall, ret 8) */
