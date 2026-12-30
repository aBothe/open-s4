/* game/roles/buildings/CStorageBuildingRole.hpp - the storage's building role (RTTI CStorageBuildingRole, vtable 0x5C6244),
   derived from IBuildingRole (game/roles/IBuildingRole.hpp). The object is built by the original code (the constructor 0x439E90 is
   an EH-framed function and is not rebuilt); its size is not confirmed (the fields below reach +0x1BC).
   Rebuilt here: the scalar deleting destructor (slot 2, 0x439DE0) and its body (0x439E00), slot 0 (type id), slot 3 (the object
   task), and the constant slots 10, 13, 17, 23 and 28.
   Also rebuilt: the dump (slot 1, 0x43A020), slot 5 (0x43A400), slot 7 (0x43A2C0), slot 8 (0x43A310), slot 11 (0x439E40) and
   slot 14 (0x43A6F0), slot 6 (0x43A150), slot 22 (0x43A480; its EH frame is not reproduced). Still original: the shared slots
   of the interface.

   Fields after the interface's 0x178 bytes (the body 0x439E00, the slot 3 0x43A3D0, the slot 7 0x43A2C0):
     +0x178 footprint: the record of the footprint table (0x68CFB0, 0x350-byte records) chosen by slot 7 (SelectFootprint)
     +0x1B0 ids / +0x1B4 idsEnd / +0x1B8 idsCap: a vector of 16-bit object ids (the body frees the begin pointer) */
#ifndef S4R_CSTORAGEBUILDINGROLE_HPP
#define S4R_CSTORAGEBUILDINGROLE_HPP

#include "game/info/CStorageInfo.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CStorageBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
namespace info {
class CStorageSideBarInfo;
}
}

namespace game {
namespace roles {
namespace buildings {

class CStorageBuildingRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CStorageBuildingRole() {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { StartObjectTask(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SelectFootprint(object); }
    void VirtualSlot8() override { Slot8(); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return Slot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZeroSlot13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return FindPileIdForKey(value); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(KindSlot28()); }

    static uint32_t &StatKind() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0x4u)); } /* +4 of the block at 0x794598: the event kind (6) */
    static uint8_t &StatTypeLow() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0x8u)); } /* +8: the type byte */
    static uint8_t &StatRace() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0x9u)); } /* +9: the race */
    static uint8_t &StatByteA() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0xAu)); } /* +0xA: cleared */
    static uint8_t &StatByteB() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0xBu)); } /* +0xB: set to 1 */
    static uint8_t &StatWorking() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0xCu)); } /* +0xC: the object's working flag */
    static uint8_t &StatByteD() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0xDu)); } /* +0xD: cleared */
    static uint8_t &StatCount0() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0xFu)); } /* +0xF: BuildingTableValue(player, type, 0) */
    static uint8_t &StatCount1() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0x10u)); } /* +0x10: BuildingTableValue(player, type, 1) */
    static uint8_t &StatByte11() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0x11u)); } /* +0x11: cleared */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::storageBuildingRole; } /* the role's type id (slot 0) */
    /* 0x439DE0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2, the scalar deleting
       destructor. Runs DestructorBody, then frees the block when bit 0 of the flags is set. */
    game::roles::IBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x439E00 (thiscall, no arguments; ret 0): the destructor body. Frees the id vector (its begin pointer at +0x1B0), clears
       its three pointers and sets the vptr back to IBuildingRole (0x5C4244). */
    ~CStorageBuildingRole() override;

    /* 0x439D00 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor (0x428D10), the vptr 0x5C6244, the
       43 bytes at +0x180 and the int at +0x17C zeroed, the id vector (begin, end and capacity at +0x1B0, +0x1B4, +0x1B8) set to null (its
       end is its begin, as the original's empty copy leaves it), and the allocator byte at +0x1AC stored as 0 (the original stores an
       uninitialised stack byte: MSVC6's empty allocator). */
    explicit CStorageBuildingRole(Created created);

    /* 0x439E90 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
       runs first; the unwind action of the rest (state 0) is the base vptr store (0x41D840). See the .cpp */
    CStorageBuildingRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x439D90 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x6293E0) */
    int TypeId() override;

    /* 0x43A020 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump, 0x429070),
       then " 1 ", the int at +0x17C, " 1 ", the count 43 (unsigned), the 43 bytes at +0x180 (ints), and the id vector (begin +0x1B0,
       end +0x1B4): its count (unsigned, (end - begin) / 2; 0 for a null begin) and its values. */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x43A3D0 (thiscall, one argument: the object; ret 4): virtual slot 3. When the object's flag word at +0x14 has bit 0x200,
       the role's slot 22 runs with (object, 1); then the object gets the task 14 (RegisterForLogicUpdate). */
    void StartObjectTask(game::simulation::ObjectBase *object);

    /* 0x439DC0 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x439E40 (thiscall, no arguments; ret 0): virtual slot 11. Returns true; the owner id (+0x06) selects the object and its
       sector cell, and the cell gets 0x49B2D0 for each index 1 to 42 (results not used) */
    bool Slot11();

    /* 0x439DB0 (thiscall, one argument; ret 4): virtual slot 13, returns 0 */
    int ReturnZeroSlot13(int unused);

    /* 0x43A790 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOpSlot17(int unused);

    /* 0x439DD0 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOpSlot23(int a, int b);

    /* 0x439DA0 (thiscall, no arguments; ret 0): virtual slot 28, the kind number of the storage (0xC) */
    int KindSlot28();

    /* 0x43A400 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4), the
       building image (0x586370) into the out block, then the record (0x41A2A0, 0x10 bytes each, from +0x218 of the out block)
       of each listed object (the id vector at +0x1B0 to +0x1B4) whose byte +0x49 is 1 */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x43A150 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the storage. The base init (0x42A160), the
       43 bytes at +0x180 cleared, the id vector (+0x1AC: begin +0x1B0, end +0x1B4) emptied by 0x434940 (its result is the new end),
       the footprint's trade piles (the records of the footprint, see the .cpp) each made by the pile manager, owned by the object
       and put in the id vector at its end; then the object's flag 0x200 runs slot 22 with (object, 0), the sector of the object
       (0x4202D0) goes to 0x43AED0 and the object is registered for the logic update (0x0E). */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x43A2C0 (thiscall, one argument: the object; ret 4): virtual slot 7. The footprint record of the object (the barrack's rule:
       index 83 * (byte +0x20 & 0xF) + word +0xC, records of 0x350 bytes) goes to +0x178; then 0x43AED0 (the original) gets the sector
       word of the object (0x4202D0). */
    void SelectFootprint(game::simulation::ObjectBase *obj);

    /* 0x43A310 (thiscall, no arguments; ret 0): virtual slot 8. The base step (0x4295A0), then the owner object (its kind must be
       a building, else null) gives its cell (0x420290); the sector of that cell and the cell list entry of the sector get the
       owner's clean-up (0x49C8A0); then for each index 1 to 42 with a byte in the record at +0x180, 0x49B2D0 (flag 0x1000 of the
       owner clear) or 0x49B0D0 (set) runs with (cell, owner id, index). See the .cpp */
    void Slot8();

    /* 0x43A6F0 (thiscall, one argument: the key, 0 to 42; ret 4): virtual slot 14. Returns the id of the first listed object (a pile)
       whose slot 15 gives the key and whose reservedRoomCount is below 8 minus its slot 10 value; 0 when none does. See the .cpp */
    uint32_t FindPileIdForKey(int32_t key);

    /* 0x43AE10 (thiscall, one argument: the key; ret 4; not virtual; returns the sum in eax). Over the listed ids (the vector at +0x1B0),
       for footprint count (byte +0x39, signed) entries: the object must be a pile (kind 0x10; else null, and the role read crashes as
       the original does). The pile's role (+0x58) gives its state through 0x41CB60 (the byte +8 of the role): state 0 adds 8; state 1
       or 2 adds 8 - reservedRoomCount - slot 10 when the pile's slot 15 equals the key; other states add nothing. See the .cpp */
    uint32_t SumForKey(int32_t key);

    /* 0x43ADA0 (thiscall, no arguments; ret 0; returns eax): the first listed id (the vector at +0x1B0; the count is the footprint's byte
       +0x39, signed) whose object is a pile (kind 0x10, else null: the role read faults, as the original does) and whose role's State
       (0x41CB60) is 0; 0 when none. Called by CEcoSector::FindForPile (the owner is a storage). */
    uint32_t FindIdWithStateZero();

    /* 0x43AD30 (thiscall, two stack arguments: the kind, the id; ret 8; returns bool): the first listed id equal to id (a 16-bit compare
       with the 32-bit argument) gets its pile role's SetState(2) (0x41CAC0), then the pile's kind (+0x44) gets the low byte of kind.
       False when no listed id matches. Called by CEcoSector::FindForPile. */
    bool SetPileKindAndState(uint8_t kind, uint32_t id);

    /* 0x43A9D0 (thiscall, no arguments; ret 0; returns eax): the number of the 43 bytes at +0x180 that are nonzero. The name is a guess. */
    int CountKeysSet();

    /* 0x43A9F0 (thiscall, no arguments; ret 0; returns eax): over the listed ids (the vector at +0x1B0; the count is the footprint's byte
       +0x39, signed), the number of piles whose role state (0x41CB60) is not 0. The object must be a pile, else null, and the role read
       faults as the original does. The name is a guess. */
    int CountPilesNotStateZero();

    /* 0x43ABE0 (thiscall, one argument: the key; ret 4; returns eax): the first index after the key whose byte at +0x180 is nonzero,
       cycling over 1 to 42 (the index after 42 is 1); the key itself when the cycle returns to it. The original has no exit when the
       key is 0 and no byte is set; this port keeps that. The name is a guess. */
    int NextKeySet(int32_t key);

    /* 0x43A480 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22.
       Sets the globals 0x7945A0 to 0x7945A9 and the pairs at 0x7945AC from the listed objects, then sends the event 0x25C (flag)
       or 0x25A. See the .cpp */
    void Slot22(game::simulation::ObjectBase *object, uint8_t flag);

    /* 0x43A7A0 (thiscall, two arguments: the key (0 to 42) and the value; ret 8; void; not virtual). Sets keyStates[key] to the low
       byte of the value, with the cell work of the owner before it. See the .cpp */
    void SetKeyState(uint32_t key, uint32_t value);

    /* 0x43AC20 (thiscall, one argument: the key; ret 4; returns eax): the first listed pile (kind 0x10, else null) whose slot 15 gives the
       key and whose slot 10 gives zero, as its id (a word); 0 when none. Walks the id vector like FindPileIdForKey. See the .cpp */
    uint32_t FindIdToRelease(uint32_t key);

    /* 0x43B120 (thiscall, one argument: the pile id; ret 4): releases one listed pile. Nothing runs when its slot 10 is not zero. Else the
       owner's sector (0x4202D0 of the owner, a building) gives the cell (0x7798A4); the cell gets 0x49B010 (owner, id, slot 15 value) and
       0x49AB10 (owner, id); the pile's kind becomes 0, and its role gets SetCounter(0) and SetState(0). See the .cpp */
    void ReleaseListedPile(uint32_t id);

    /* 0x43B040 (thiscall, one argument: the pile id; ret 4; void in its callers): the id is searched in the listed ids (count: byte +0x39,
       signed, read once). When found, the pile's trade role gives State (0x41CB60): 0 runs RemovePairV1A8 on the owner's sector (owner, id);
       1 or 2 (State read again) runs RemoveTripleV1B8 (owner, id, slot 15 value). The owner's sector is the table entry of 0x7798A4 for the
       owner's CellRecordHighWord (0x4202D0; the owner is not checked for its kind). An owner id of 0 returns first. The name is a guess. */
    void ClearListedPile(uint32_t id);

    /* 0x43AED0 (thiscall, one argument: the sector index; ret 4): the sector of the index (0x7798A4) gets, for each listed pile, 0x49AB10 when
       the pile's role state is 0 (owner, id), else 0x49ADA0 (owner, id, slot 15 value) when the state is 1 or 2; then 0x49B0D0 (owner, index)
       for each index 1 to 42 whose byte in keyStates is not zero. (The name is a guess from the calls.) */
    void RefreshSectorEntries(uint32_t sectorIndex);

    /* 0x43A630 (thiscall, two stack arguments: the info record and the flag; ret 8): fills the record as 0x0F in its first dword and the 43
       pairs (index, keyStates[index]) after it, then sends the event 0x25E (flag nonzero) or 0x25F with the record as its lParam, when the
       event engine exists. The EH frame of the original is not reproduced (no catch; the local event has no destructor). */
    void SendSideBarInfo(game::info::CStorageSideBarInfo *info, uint8_t flag);

    /* 0x43AA50 (thiscall, no arguments; ret 0; void): the key step of the storage. Returns at once when CountKeysSet is 0, when
       CountPilesNotStateZero equals the footprint's pile count, or when the sector 0x49A950 refuses. Else the key (currentKey) moves on
       (NextKeySet); the key's byte must be set; the sector pops one record of its key (PopV198Word); FindPileIdForKey (virtual slot 14)
       gives a pile whose amount plus reservedRoomCount is below 8 (kCapacity), and the sector then gets ProduceEntry (popped word, owner). When it
       gives no pile, every listed pile of state 0 gets the key as its kind, SetState(1), the same ProduceEntry and RegisterForLogicUpdate(1).
       The name is a guess from the calls. Its eax is not read by any caller found. */
    void ProduceForNextKey();

    /* 0x43ACA0 (thiscall, one stack argument: the kind (the low byte counts); ret 4; returns eax: the id of the pile, 0 when none): the
       first listed pile whose state is 0 gets SetState(2) and its kind (+0x44). The name is a guess from the calls. */
    uint32_t TakeFirstStateZeroPile(uint8_t kind);

    /* the fields after the interface's 0x178 bytes (see the header comment) */
    void     *footprint;    /* +0x178: the footprint record of the object (set by slot 7, SelectFootprint) */
    int32_t   currentKey;      /* +0x17C: the key the key step (ProduceForNextKey) is at; moved on by NextKeySet; printed by the dump (int) */
    uint8_t   keyStates[0x2B]; /* +0x180: one byte per key 0 to 42: set by SetKeyState, counted by CountKeysSet; printed by the dump (int each) */
    char      pad1AB;           /* +0x1AB */
    uint8_t   idsAllocator;     /* +0x1AC: the std::allocator byte of the id vector (the stream constructor stores 0; never read) */
    char      pad1AD[0x1B0 - 0x1AD];
    uint16_t *ids;          /* +0x1B0: the vector of object ids, begin */
    uint16_t *idsEnd;       /* +0x1B4: the vector of object ids, end */
    uint16_t *idsCap;       /* +0x1B8: the vector of object ids, capacity */
};

/* the class adds fields to IBuildingRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CStorageBuildingRole, footprint) == 0x178, "footprint");
static_assert(offsetof(CStorageBuildingRole, currentKey) == 0x17C, "currentKey");
static_assert(offsetof(CStorageBuildingRole, keyStates) == 0x180, "keyStates");
static_assert(offsetof(CStorageBuildingRole, ids) == 0x1B0, "ids");
static_assert(offsetof(CStorageBuildingRole, idsEnd) == 0x1B4, "idsEnd");
static_assert(offsetof(CStorageBuildingRole, idsCap) == 0x1B8, "idsCap");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
game::roles::IBuildingRole *CC_THISCALL S4R_CStorageBuildingRole_ScalarDeleting(game::roles::buildings::CStorageBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_CStorageBuildingRole_DestructorBody(game::roles::buildings::CStorageBuildingRole *self);
int CC_THISCALL S4R_CStorageBuildingRole_TypeId(game::roles::buildings::CStorageBuildingRole *self);
void CC_THISCALL S4R_CStorageBuildingRole_Dump(game::roles::buildings::CStorageBuildingRole *self, void *stream);
void CC_THISCALL S4R_CStorageBuildingRole_StartObjectTask(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *object);
uint8_t CC_THISCALL S4R_CStorageBuildingRole_ReturnTrueSlot10(game::roles::buildings::CStorageBuildingRole *self);
uint8_t CC_THISCALL S4R_CStorageBuildingRole_Slot11(game::roles::buildings::CStorageBuildingRole *self);
int CC_THISCALL S4R_CStorageBuildingRole_ReturnZeroSlot13(game::roles::buildings::CStorageBuildingRole *self, int unused);
void CC_THISCALL S4R_CStorageBuildingRole_NoOpSlot17(game::roles::buildings::CStorageBuildingRole *self, int unused);
void CC_THISCALL S4R_CStorageBuildingRole_NoOpSlot23(game::roles::buildings::CStorageBuildingRole *self, int a, int b);
int CC_THISCALL S4R_CStorageBuildingRole_KindSlot28(game::roles::buildings::CStorageBuildingRole *self);
void CC_THISCALL S4R_CStorageBuildingRole_StepAndDraw(game::roles::buildings::CStorageBuildingRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CStorageBuildingRole_SelectFootprint(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CStorageBuildingRole_Slot8(game::roles::buildings::CStorageBuildingRole *self); /* 0x43A310 */
void CC_THISCALL S4R_CStorageBuildingRole_Slot6(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x43A150 */
uint32_t CC_THISCALL S4R_CStorageBuildingRole_FindPileIdForKey(game::roles::buildings::CStorageBuildingRole *self, int32_t key); /* 0x43A6F0 */
void CC_THISCALL S4R_CStorageBuildingRole_Slot22(game::roles::buildings::CStorageBuildingRole *self, game::simulation::ObjectBase *object, int32_t flag); /* 0x43A480 */
void CC_THISCALL S4R_CStorageBuildingRole_SetKeyState(game::roles::buildings::CStorageBuildingRole *self, uint32_t key, uint32_t value); /* 0x43A7A0 */
uint32_t CC_THISCALL S4R_CStorageBuildingRole_SumForKey(game::roles::buildings::CStorageBuildingRole *self, int32_t key); /* 0x43AE10 (ret 4) */
uint32_t CC_THISCALL S4R_CStorageBuildingRole_FindIdWithStateZero(game::roles::buildings::CStorageBuildingRole *self); /* 0x43ADA0 (ret 0) */
bool CC_THISCALL S4R_CStorageBuildingRole_SetPileKindAndState(game::roles::buildings::CStorageBuildingRole *self, uint8_t kind, uint32_t id); /* 0x43AD30 (ret 8) */
int CC_THISCALL S4R_CStorageBuildingRole_CountKeysSet(game::roles::buildings::CStorageBuildingRole *self); /* 0x43A9D0 (ret 0) */
int CC_THISCALL S4R_CStorageBuildingRole_CountPilesNotStateZero(game::roles::buildings::CStorageBuildingRole *self); /* 0x43A9F0 (ret 0) */
int CC_THISCALL S4R_CStorageBuildingRole_NextKeySet(game::roles::buildings::CStorageBuildingRole *self, int32_t key); /* 0x43ABE0 (ret 4) */
uint32_t CC_THISCALL S4R_CStorageBuildingRole_FindIdToRelease(game::roles::buildings::CStorageBuildingRole *self, uint32_t key); /* 0x43AC20 (ret 4) */
void CC_THISCALL S4R_CStorageBuildingRole_ReleaseListedPile(game::roles::buildings::CStorageBuildingRole *self, uint32_t id); /* 0x43B120 (ret 4) */
void CC_THISCALL S4R_CStorageBuildingRole_ClearListedPile(game::roles::buildings::CStorageBuildingRole *self, uint32_t id); /* 0x43B040 (ret 4) */
void CC_THISCALL S4R_CStorageBuildingRole_RefreshSectorEntries(game::roles::buildings::CStorageBuildingRole *self, uint32_t sectorIndex); /* 0x43AED0 (ret 4) */
void CC_THISCALL S4R_CStorageBuildingRole_SendSideBarInfo(game::roles::buildings::CStorageBuildingRole *self, game::info::CStorageSideBarInfo *info, uint8_t flag); /* 0x43A630 (ret 8) */
game::roles::buildings::CStorageBuildingRole *CC_THISCALL S4R_CStorageBuildingRole_ConstructForLoad(game::roles::buildings::CStorageBuildingRole *self, void *stream); /* 0x439E90 (ret 4) */
game::roles::buildings::CStorageBuildingRole *CC_THISCALL S4R_CStorageBuildingRole_Construct(game::roles::buildings::CStorageBuildingRole *self); /* 0x439D00 (ret 0) */
void CC_THISCALL S4R_CStorageBuildingRole_ProduceForNextKey(game::roles::buildings::CStorageBuildingRole *self); /* 0x43AA50 (ret 0) */
uint32_t CC_THISCALL S4R_CStorageBuildingRole_TakeFirstStateZeroPile(game::roles::buildings::CStorageBuildingRole *self, uint8_t kind); /* 0x43ACA0 (ret 4) */

#endif
