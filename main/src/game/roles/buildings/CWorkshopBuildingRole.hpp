/* game/roles/buildings/CWorkshopBuildingRole.hpp - the workshop's building role (RTTI CWorkshopBuildingRole, vtable 0x5C64F4),
   derived from IBuildingRole (game/roles/IBuildingRole.hpp). The object is built by the original code; its size is not
   confirmed (the fields used by the original reach +0x194).
   Rebuilt here: the constructor (0x4428D0, see Construct), the reset of the state (0x442D40, see ResetState), the scalar
   deleting destructor (slot 2, 0x442980) and its body (0x4429A0), slot 0 (type id), slot 10,
   slot 17, slot 23 and slot 28 (kind).
   Also rebuilt: the dump (slot 1, 0x442B40), slot 5 (0x443630), slot 7 (0x442CB0, SetTableEntry), slots 13 to 16 (the id walks), slot 11 (0x443950, the id release), and slot 18 (0x4438F0). Also rebuilt: slot 22 (0x443BA0, the production event; its EH frame is not reproduced). Also rebuilt: slot 3 (0x443110, the state machine, see Step). Also rebuilt: slot 19 (0x442F40,
   the state and the x87 placement; its EH frame is not reproduced). Still original: slot 8 and the shared slots of the interface.

   Fields after the interface's 0x178 bytes (only the ones used by the rebuilt code are named):
     +0x188 ids / +0x18C idsEnd / +0x190 idsCap: a vector of 16-bit object ids (the destructor body frees the begin pointer) */
#ifndef S4R_CWORKSHOPBUILDINGROLE_HPP
#define S4R_CWORKSHOPBUILDINGROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CWorkshopBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
namespace info {
class CAddVehicleBarInfo;
}
}

namespace game {
namespace roles {
namespace buildings {

class CWorkshopBuildingRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CWorkshopBuildingRole() {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Step(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetTableEntry(object); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return Slot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return FindIdWhereValue(static_cast<int>(value)); }
    uint32_t VirtualSlot14(int32_t value) override { return FindIdWhereValue(static_cast<int>(value)); }
    uint8_t VirtualSlot15(int32_t value) override { return HasIdWhereValue(static_cast<int>(value)) ? 1 : 0; }
    uint32_t VirtualSlot16(int32_t value) override { return FindIdWhereValueAndByteSum(static_cast<int>(value)); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    void VirtualSlot18(int32_t value, uint8_t set) override { SetIdsFlag10(static_cast<int>(value), set); }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, id) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(KindSlot28()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::workshopBuildingRole; } /* the role's type id (slot 0) */

    /* 0x4428D0 (thiscall, no arguments; ret 0; returns this): the constructor. Runs the base constructor (0x428D10, rebuilt as
       S4R_RoleBaseConstruct428D10), stores the allocator byte of the id vector at +0x184 (the original stores the high byte of an
       uninitialized stack dword there; the byte is not read, so this port stores 0), zeroes the id vector (+0x188, +0x18C, +0x190),
       stores the vptr 0x5C64F4 and calls ResetState (0x442D40). The original's SEH frame is not reproduced: after the base
       constructor nothing in the body can throw (ResetState only writes memory), so there is no unwind action to run. */
    explicit CWorkshopBuildingRole(Created created);

    /* 0x4429E0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
       runs first; its unwind action is the base vptr store (0x41D840). Then the id vector (state 1 of the original: its unwind
       action frees it), the vptr 0x5C64F4 and the version, which must be 1 (else the invalid-map exception). Then: a short to +0x17D, a
       short to +0x17C (low bytes), the word +0x17E, the dword +0x180, a count and that many words into the id vector, the count again and
       that many shorts whose low bytes go to kindShares[i]. The second loop has no bound check (as the original: a count above 5 writes past
       kindShares). */
    CWorkshopBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x442D40 (thiscall, no arguments; ret 0): the reset of the state. The id vector is emptied (end = begin, nothing freed; the
       copy loop of the original runs over an empty range), and byte +0x17C, byte +0x17D, word +0x17E and dword +0x180 are zeroed,
       as are the five bytes of kindShares. Called by Construct and by Slot6 (0x442DB0). */
    void ResetState();

    /* 0x442B40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump, 0x429070),
       then " 1 ", the byte +0x17D, the byte +0x17C (ints), the word +0x17E, the dword +0x180 (unsigned), the id vector (begin +0x188,
       end +0x18C; its count is unsigned, (end - begin) / 2, 0 for a null begin, then its values), " 5 " and the five bytes at
       +0x194 (ints). */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x442980 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2, the scalar deleting
       destructor. Runs DestructorBody, then frees the block when bit 0 of the flags is set. */
    game::roles::IBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x4429A0 (thiscall, no arguments; ret 0): the destructor body. Frees the id vector (its begin pointer at +0x188), clears
       its three pointers and sets the vptr back to IBuildingRole (0x5C4244). */
    ~CWorkshopBuildingRole() override;

    /* 0x442950 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x629474) */
    int TypeId() override;

    /* 0x442960 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x443100 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOpSlot17(int unused);

    /* 0x442970 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOpSlot23(int a, int b);

    /* 0x442DB0 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the workshop (see the .cpp) */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x443110 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine of the workshop (see the .cpp) */
    void Step(game::simulation::ObjectBase *obj);

    /* 0x443630 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x442940 (thiscall, no arguments; ret 0): virtual slot 28, the kind number of the workshop (5) */
    int KindSlot28();

    /* 0x442CB0 (thiscall, one argument: the object; ret 4): virtual slot 7, the table entry setter. The entry is the
       building type table (0x68CFB0, 848 bytes) at index 83 * (byte +0x20 low nibble) + the job byte (+0x44). tableEntry is
       set to it. When the entry's byte +6 is not 0 and the map cell of the building's position (the entry's bytes +0x2A and
       +0x2B are offsets) has a word of 0xC000 or more, and 0x426340(job) is true, the bit 0x10 of the cell's high byte is set. */
    void SetTableEntry(game::simulation::ObjectBase *obj);

    /* 0x443950 (thiscall, no arguments; ret 0): virtual slot 11. If the id at +0x17E is set, the object of that id gets a
       message on the logic object's sub-object (type 0x3E, subtype 3, its position, three zeros), the id is released by
       0x46C350 (on the table at 0x731EF8), and +0x17E is cleared. Returns true either way. */
    bool Slot11();

    /* 0x443770 (thiscall, one argument: the key; ret 4): virtual slot 14, and 0x443890 is slot 13 with the same code (the walk
       is shared by one thunk). Walks the id vector; the first object whose slot 15
       (no arguments) returns the key gives its id. Returns 0 when none does. */
    uint32_t FindIdWhereValue(int key);

    /* 0x4437D0 (thiscall, one argument: the key; ret 4): virtual slot 15. The same walk as slot 14; returns true when an
       object's slot 15 value equals the key. */
    bool HasIdWhereValue(int key);

    /* 0x443820 (thiscall, one argument: the key; ret 4): virtual slot 16. The walk of slot 14, but an object whose slot 15
       value equals the key must also have the byte +0x45 plus the byte +0x47 below 8; that object's id is returned.
       Returns 0 when none does. */
    uint32_t FindIdWhereValueAndByteSum(int key);

    /* 0x4438F0 (thiscall, two arguments: an unused int, the flag; ret 8; void): virtual slot 18. Each object id of the vector
       (begin +0x188, end +0x18C) is looked up in CObjectList; bit 0x10 of the object's
       field14 is set when the flag is nonzero and cleared otherwise. The name is a guess. */
    void SetIdsFlag10(int unused, uint8_t set);

    /* 0x443BA0 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22, the production event of the workshop (the
       record CVehicleProductionInfo is filled, then the event 0x25C or 0x25A is sent). The EH frame is not reproduced; see the .cpp. */
    void Slot22(game::simulation::ObjectBase *obj, uint8_t flag);

    /* 0x442F40 (thiscall, two arguments: the object and the target id; ret 8; returns true): virtual slot 19. The target's flags and
       byte +0x46 and the placement (x87) as in the small temple's slot 19; the id's cleanup of the holder field +0x17E (a vehicle
       of kind 2 or 4 without bit 0x1000000 clears +0x17E and +0x17C); the 0x4435D0 check, else the dispatcher's slot 11 with (7,
       the player, the object id, 0); then the state (+0x1E0 as in slot 3) and slot 18 (the object, 0) last. The EH frame is not
       reproduced (see the .cpp). */
    bool Slot19(game::simulation::ObjectBase *obj, uint32_t id);

    /* 0x443370 (thiscall, two arguments: the key and the delta; ret 8; void; not virtual). The table at 0x629408 holds (key, index)
       pairs of dwords: the entries are read in order until a key equals the key or a key is zero. When the entry's key is -1 nothing
       runs. Else the byte at this + index + 0x194 (the five bytes of kindShares) changes: 0 for a delta of 0; 100 for a delta of 100, or
       when the byte is 100 or more; else byte + delta, 0 when that is negative, 99 when it is 100 or more. Called by Step (delta -1). */
    void AdjustField194(uint32_t key, int32_t delta);

    /* 0x4435D0 (thiscall, no stack arguments; ret 0; returns al): true when one of the five bytes of kindShares is not zero, else false */
    bool AnyField194Set();

    /* 0x443400 (thiscall, no stack arguments; ret 0; returns al): round robin over the five bytes of kindShares, from the index in kindCursor.
       The first nonzero byte sets currentKind to the entry of the table 0x629460 at that index (1 to 5), moves kindCursor on past it and returns
       true. When no byte is nonzero, currentKind becomes 0 and the answer is false. */
    bool TakeNextField194Kind();

    /* 0x4435F0 (thiscall, one stack argument: the kind; ret 4; returns al): true when the table 0x629460 holds the kind at an index
       whose byte of kindShares is not zero (the first index with the kind decides; a zero byte goes on with the next index), else false. */
    bool IsKindSetInField194(int32_t kind);

    /* 0x4434B0 (thiscall, two stack arguments after the object: the x and the y pointer; ret 0xC; void): the footprint point of the object.
       x = the signed byte +0x2A of tableEntry + the object's x cell (unsigned word of pos); y = the signed byte +0x2B + the object's y
       (signed high word of pos). */
    void FootprintPoint(game::simulation::ObjectBase *obj, int32_t *x, int32_t *y);

    /* 0x443460 (thiscall, two stack arguments: the object and the index; ret 8; returns al): false for an index below 1 or 6 and above;
       else the footprint point of the object (FootprintPoint) goes to the pool at 0x731EF8 (0x46C1F0 with the point and the index as its
       three stack arguments; the pool ignores ecx) and the low byte of its answer is the result. */
    uint8_t CheckPoolPosition(game::simulation::ObjectBase *obj, int32_t index);

    /* 0x4434F0 (stdcall, one stack argument: the object; ret 4; returns eax): the product kind of the building (its +0x44 byte, the
       building type less 0x3A). A type outside 0x3A to 0x4D gives 2. Static, because it reads no member (the only caller is Step). */
    static int32_t CC_STDCALL ProductKindOfBuilding(game::simulation::ObjectBase *obj);

    /* 0x4439C0 (thiscall, no arguments; ret 0; not virtual). Unlike slot 11, nothing runs when the holder id (+0x17E) is zero. Else the
       logic object's sub-object gets the message (0x3E, 3, the holder's x, y, 0, 0, 0) through its virtual slot 4, the id is released
       (0x46C350 on 0x731EF8), +0x17E is cleared, and the owner gets RegisterForLogicUpdate(1). al is 0 on every exit (the caller
       ignores it); this port returns 0. */
    uint8_t ReleaseHolder();

    /* 0x443A40 (thiscall, two stack arguments: the record and a byte flag; ret 8; not virtual). Fills the three vehicle entries of the
       side bar record (the kinds from the table 0x62944C for a building of type 0x17, else 0x629438; an entry whose key in the table
       0x629408 is -1 is left as it is), sets the record's field04 to 0x11 and sends event 0x25E (flag set) or 0x25F with the record.
       Returns the eax of SendAMessage, 0 without an event engine. The EH frame is not reproduced. */
    uint32_t FillVehicleBarInfo(game::info::CAddVehicleBarInfo &info, uint8_t flag);

    /* the fields after the interface's 0x178 bytes (see the header comment) */
    ::game::buildings::BuildingFootprint *tableEntry;  /* +0x178: the table entry (a 0x350-byte record), read by slot 5 at +0x1DC; set by slot 7 (SetTableEntry) */
    uint8_t   currentKind;     /* +0x17C: the kind TakeNextField194Kind picked (1 to 5 from table 0x629460), 0 when none; printed by the dump (int) */
    uint8_t   kindCursor;      /* +0x17D: the round-robin index over the five kindShares bytes; printed by the dump (int) */
    uint16_t  holderId;        /* +0x17E: the id of the holder object (cleared by ReleaseHolder and the slot 11 release); printed by the dump */
    int32_t   field180;     /* +0x180: printed by the dump (unsigned) */
    uint8_t   idsAllocator; /* +0x184: the id vector is a msvc6::Vector<uint16_t> at +0x184 (see msvc6_vector.h): this byte is its
                               allocator object (not read); the vector's first, last and end are the three pointers below */
    char      pad185[0x188 - 0x185];
    uint16_t *ids;          /* +0x188: the vector of object ids, begin */
    uint16_t *idsEnd;       /* +0x18C: the vector of object ids, end */
    uint16_t *idsCap;       /* +0x190: the vector of object ids, capacity */
    uint8_t   kindShares[5];  /* +0x194: one share per workshop kind (index into table 0x629408's kind order), 0 to 100; printed by the dump (int each) */
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CWorkshopBuildingRole, tableEntry) == 0x178, "tableEntry");
static_assert(offsetof(CWorkshopBuildingRole, idsAllocator) == 0x184, "idsAllocator");
static_assert(offsetof(CWorkshopBuildingRole, currentKind) == 0x17C, "currentKind");
static_assert(offsetof(CWorkshopBuildingRole, holderId) == 0x17E, "holderId");
static_assert(offsetof(CWorkshopBuildingRole, field180) == 0x180, "field180");
static_assert(offsetof(CWorkshopBuildingRole, ids) == 0x188, "ids");
static_assert(offsetof(CWorkshopBuildingRole, kindShares) == 0x194, "kindShares");
static_assert(offsetof(CWorkshopBuildingRole, idsEnd) == 0x18C, "idsEnd");
static_assert(offsetof(CWorkshopBuildingRole, idsCap) == 0x190, "idsCap");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
uint32_t CC_THISCALL S4R_CWorkshopBuildingRole_FillVehicleBarInfo(game::roles::buildings::CWorkshopBuildingRole *self, game::info::CAddVehicleBarInfo *info, uint8_t flag); /* 0x443A40 (ret 8) */
game::roles::buildings::CWorkshopBuildingRole *CC_THISCALL S4R_CWorkshopBuildingRole_Construct(game::roles::buildings::CWorkshopBuildingRole *self); /* 0x4428D0 (ret 0) */
void CC_THISCALL S4R_CWorkshopBuildingRole_ResetState(game::roles::buildings::CWorkshopBuildingRole *self); /* 0x442D40 (ret 0) */
game::roles::buildings::CWorkshopBuildingRole *CC_THISCALL S4R_CWorkshopBuildingRole_ConstructForLoad(game::roles::buildings::CWorkshopBuildingRole *self, void *stream); /* 0x4429E0 (ret 4; returns this) */
void CC_THISCALL S4R_CWorkshopBuildingRole_Dump(game::roles::buildings::CWorkshopBuildingRole *self, void *stream);
game::roles::IBuildingRole *CC_THISCALL S4R_CWorkshopBuildingRole_ScalarDeleting(game::roles::buildings::CWorkshopBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_CWorkshopBuildingRole_DestructorBody(game::roles::buildings::CWorkshopBuildingRole *self);
int CC_THISCALL S4R_CWorkshopBuildingRole_TypeId(game::roles::buildings::CWorkshopBuildingRole *self);
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_ReturnTrueSlot10(game::roles::buildings::CWorkshopBuildingRole *self);
void CC_THISCALL S4R_CWorkshopBuildingRole_Slot6(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x442DB0 */
void CC_THISCALL S4R_CWorkshopBuildingRole_Step(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x443110 */
void CC_THISCALL S4R_CWorkshopBuildingRole_StepAndDraw(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x443630 */
void CC_THISCALL S4R_CWorkshopBuildingRole_NoOpSlot17(game::roles::buildings::CWorkshopBuildingRole *self, int unused);
void CC_THISCALL S4R_CWorkshopBuildingRole_NoOpSlot23(game::roles::buildings::CWorkshopBuildingRole *self, int a, int b);
int CC_THISCALL S4R_CWorkshopBuildingRole_KindSlot28(game::roles::buildings::CWorkshopBuildingRole *self);
uint32_t CC_THISCALL S4R_CWorkshopBuildingRole_FindIdWhereValue(game::roles::buildings::CWorkshopBuildingRole *self, int key); /* 0x443770 */
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_HasIdWhereValue(game::roles::buildings::CWorkshopBuildingRole *self, int key); /* 0x4437D0 */
uint32_t CC_THISCALL S4R_CWorkshopBuildingRole_FindIdWhereValueAndByteSum(game::roles::buildings::CWorkshopBuildingRole *self, int key); /* 0x443820 */
void CC_THISCALL S4R_CWorkshopBuildingRole_SetTableEntry(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x442CB0 */
bool CC_THISCALL S4R_CWorkshopBuildingRole_Slot11(game::roles::buildings::CWorkshopBuildingRole *self); /* 0x443950 */
void CC_THISCALL S4R_CWorkshopBuildingRole_SetIdsFlag10(game::roles::buildings::CWorkshopBuildingRole *self, int unused, uint8_t set); /* 0x4438F0 */
void CC_THISCALL S4R_CWorkshopBuildingRole_Slot22(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag); /* 0x443BA0 */
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_Slot19(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x442F40 */
void CC_THISCALL S4R_CWorkshopBuildingRole_AdjustField194(game::roles::buildings::CWorkshopBuildingRole *self, uint32_t key, int32_t delta); /* 0x443370 (ret 8) */
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_ReleaseHolder(game::roles::buildings::CWorkshopBuildingRole *self); /* 0x4439C0 (ret 0) */
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_AnyField194Set(game::roles::buildings::CWorkshopBuildingRole *self); /* 0x4435D0 (ret 0) */
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_TakeNextField194Kind(game::roles::buildings::CWorkshopBuildingRole *self); /* 0x443400 (ret 0) */
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_IsKindSetInField194(game::roles::buildings::CWorkshopBuildingRole *self, int32_t kind); /* 0x4435F0 (ret 4) */
void CC_THISCALL S4R_CWorkshopBuildingRole_FootprintPoint(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, int32_t *x, int32_t *y); /* 0x4434B0 (ret 0xC) */
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_CheckPoolPosition(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, int32_t index); /* 0x443460 (ret 8) */
int32_t CC_STDCALL S4R_CWorkshopBuildingRole_ProductKindOfBuilding(game::simulation::ObjectBase *obj); /* 0x4434F0 (stdcall, ret 4) */

#endif
