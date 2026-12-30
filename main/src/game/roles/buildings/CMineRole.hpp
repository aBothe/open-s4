/* game/roles/buildings/CMineRole.hpp - the mine's building role (RTTI CMineRole, vtable 0x5C5C98), a building role derived from
   IBuildingRole (game/roles/IBuildingRole.hpp). The object is the 0x178 bytes of IBuildingRole plus the fields below. The object is
   created by the building code (not rebuilt here; the size is not confirmed: the constructor stores fields up to +0x1A4).

   Rebuilt here (vtable slot, address): 0 (0x434B10) type id, 2 (0x434B30) scalar deleting destructor, 7 (0x434F80) table entry,
   10 (0x434B20) and 11 (0x435530) return true, 13 (0x434AF0) returns zero, 17 (0x435540) the owner's task, 28 (0x434B00) constant.

   Also rebuilt: slot 3 (0x4352E0, the task of the object) and slot 14 (0x435560, the search of the id list with a fallback).
   Also rebuilt: slot 6 (0x434FC0, the setup).
   Also rebuilt: slot 1 (0x434D80, the debug dump).
   Also rebuilt: slot 22 (0x435CA0; its EH frame is not reproduced).
   Also rebuilt: slot 19 (0x4351A0; its EH frame is not reproduced; x87 as inline asm).
   Not rebuilt (original code): slot 23 (0x435880).
   Slots 4, 8, 9, 12, 15, 16, 18, 20, 21, 24-27, 29-31 are the interface's (IBuildingRole). */
#ifndef S4R_CMINEROLE_HPP
#define S4R_CMINEROLE_HPP

#include "game/info/CResourceUpgradeInfo.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CMineRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CMineRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CMineRole() {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { StartObjectTask(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetTableEntry(object); }
    uint8_t VirtualSlot10() override { return ReturnTrue() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrue11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnZero(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return FindIdForKey(value); }
    uint32_t VirtualSlot17(uint32_t value) override { EnsureOwnerTask(static_cast<int>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, id) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { Slot22(object, static_cast<uint8_t>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOp23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static uint32_t &StatKind() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x4u)); } /* +4 of the block at 0x794AB8: the event kind (3) */
    static uint8_t &StatTypeLow() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x8u)); } /* +8: low byte of the type word */
    static uint8_t &StatRace() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x9u)); } /* +9: the race */
    static uint8_t &StatByteA() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0xAu)); } /* +0xA: the hasTarget value (guess) */
    static uint8_t &StatByteB() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0xBu)); } /* +0xB: set to 1 */
    static uint8_t &StatWorking() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0xCu)); } /* +0xC: the object's working flag */
    static uint8_t &StatByteD() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0xDu)); } /* +0xD: cleared */
    static uint8_t &StatByteE() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0xEu)); } /* +0xE: cleared, then AverageTable1A8() */
    static uint8_t &StatCount0() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0xFu)); } /* +0xF: CountOf(player, type, 0) */
    static uint8_t &StatCount1() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x10u)); } /* +0x10: CountOf(player, type, 1) */
    static uint8_t &StatFootprint() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x11u)); } /* +0x11: the footprint byte 0x1DE */
    static uint32_t &StatDword14() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x14u)); } /* +0x14: cleared (guess) */
    static uint32_t &StatDword18() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x18u)); } /* +0x18: cleared (guess) */
    static uint16_t &StatWord1C() { return GAME_VAR(uint16_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x1Cu)); } /* +0x1C: cleared (guess) */
    static uint32_t &StatDword1E() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x1Eu)); } /* +0x1E as a dword: cleared (guess) */
    static uint8_t &StatByte1E() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x1Eu)); } /* +0x1E as a byte: VFUNC slot 15 of the watched object (guess) */
    static uint8_t &StatByte1F() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x1Fu)); } /* +0x1F: VFUNC slot 10 of the watched object (guess) */
    static uint32_t &StatDword22() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x22u)); } /* +0x22: cleared (guess) */
    static uint32_t &StatDword26() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x26u)); } /* +0x26: cleared (guess) */
    static uint32_t &StatDword2A() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x2Au)); } /* +0x2A: cleared (guess) */
    static uint32_t &StatDword2E() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x2Eu)); } /* +0x2E: cleared (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::mineRole; } /* the role's type id (slot 0) */
    /* 0x434B10 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x629218) */
    int TypeId() override;

    /* 0x434B30 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor: runs the original
       body (0x434B50), then frees the object when bit 0 of the flags is set (game_delete, 0x5AFEF6). Returns the object. */
    CMineRole *ScalarDeleting(unsigned flags);

    /* 0x434B50 (thiscall, no arguments; ret 0): the destructor body. The second list (+0x19C) is freed and its three words are
       cleared, then the first list (+0x18C) likewise, then the vptr becomes 0x5C4244. The frees are the CRT's (0x5AFEF6). */
    ~CMineRole() override;

    /* 0x4349F0 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor (0x428D10), the bytes +0x17C and
       +0x17D, the words +0x17E to +0x184 and the counter +0x1B8 zeroed, the two id lists emptied (their ends set to their begins; the
       copy loops of the original run on empty ranges), the 15 table bytes at +0x1A8 cleared, the allocator bytes of the two lists
       (+0x188 and +0x198) stored as 0 (the original stores an uninitialised stack byte: MSVC6's empty allocator), the vptr 0x5C5C98. */
    explicit CMineRole(Created created);

    /* 0x434BB0 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream
       (0x428D70) first; its unwind action is the base vptr store (0x41D840). Then the two id vectors (+0x188 and +0x198,
       the allocator bytes stored as 0; their unwind actions are the vector free 0x41E3C0), the vptr 0x5C5C98 and the version, which
       must be 1 (else the invalid-version throw). Then the bytes +0x17C and +0x17D (shorts), the words +0x17E, +0x180, +0x182 and
       +0x184, the count and the words of the first list (InsertN at its end), the count and the words of the second list, the 15 table
       bytes (0x40BC30 with each), and the counter +0x1B8 = 0. */
    CMineRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x434B00 (thiscall, no arguments; ret 0): virtual slot 28, a constant (7). Its meaning is not known. */
    int Kind();

    /* 0x434F80 (thiscall, one argument: the object; ret 4): virtual slot 7, sets the table entry +0x178 from the object's kind
       nibble (byte +0x20 & 0xF), its word +0x0C and the table at 0x68CFB0 (entries of 0x350 bytes). Does nothing for null. */
    void SetTableEntry(game::simulation::ObjectBase *object);

    /* 0x434B20 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrue();

    /* 0x435530 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    bool ReturnTrue11();

    /* 0x434AF0 (thiscall, one argument, unused; ret 4): virtual slot 13, returns zero */
    int ReturnZero(int unused);

    /* 0x435540 (thiscall, one argument, unused; ret 4): virtual slot 17, the owner's object gets the task 0x10 (RegisterForLogicUpdate,
       0x470C70) unless its flags (+0x14) have bit 0x20000000 */
    void EnsureOwnerTask(int unused);

    /* 0x434FC0 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the mine. The base init (0x42A160), the state
       (active = 1, flag05 = 0), the object's task 2 (0x470C70), the word +0x17E zeroed, the id list at +0x188 emptied (0x434940 gives
       the new end), the table at +0x1A8 (15 bytes) cleared, the footprint's trade piles made (see the .cpp), the second list at
       +0x19C emptied, the byte +0x17C zeroed, 0x4355F0 runs with the object, slot 22 with (object, 0) when the flag 0x200 is set,
       and the counter +0x1B8 is zeroed. See the .cpp */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x4355F0 (thiscall, one argument: the object; ret 4; not virtual). The object's type (obj->type, 14..18; any other type does
       nothing) selects three keys, FindIdForKey(key) for each, appended to the second list (+0x19C, through the vector insert of
       0x41E3F0 at its end, the vector object starting at listWord198, +0x198). The keys in order, and the byte +0x17C set after them:
       type 14: 9, 0x18, 0x0B, byte 0x50; 15: 0x18, 9, 0x0B, 0x20; 16: 0x0B, 9, 0x18, 0x30; 17: 9, 0x18, 0x0B, 0x10;
       18: 0x18, 9, 0x0B, 0x40. The jump table at 0x435860 holds, for types 14..18, the cases 0x435773, 0x435689, 0x4356FE,
       0x435614, 0x4357E8 in that order */
    void FillSecondList(game::simulation::ObjectBase *obj);

    /* 0x435CA0 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22.
       Sets the globals 0x794AB8 to 0x794AE6 (the record of the object, the table values and the value of 0x435EE0), the pairs at
       0x794ACC from the listed ids and the word +0x17E object, then sends the event 0x25C (flag) or 0x25A. See the .cpp */
    void Slot22(game::simulation::ObjectBase *object, uint8_t flag);

    /* 0x434D80 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump (IBuildingRole::Dump), then
       " 1 ", the bytes at +0x17C and +0x17D as ints, the words at +0x17E, +0x180, +0x182 and +0x184, the count and the words of the
       list at +0x18C, the count and the words of the list at +0x19C, then the 15 bytes of the table at +0x1A8 through 0x40BAA0. */
    void Dump(io::stream::TextWriter &os) override;

    /* 0x435430 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x4352E0 (thiscall, one argument: the object; ret 4): virtual slot 3, the mine's task for the object. The state machine
       is the base's active (+0x04) and flag05 (+0x05). See the .cpp */
    void StartObjectTask(game::simulation::ObjectBase *object);

    /* 0x435890 (thiscall, one argument: the object; ret 4; not virtual): the mine's work step, run by StartObjectTask in state 3. See the .cpp */
    void RunWork(game::simulation::ObjectBase *obj);

    /* 0x435EE0 (thiscall, one stack argument that the original never reads; ret 4; not virtual): the average of the fifteen signed
       bytes of table1A8, the sum divided by 15 (signed division, truncated toward zero, as the listing's magic multiply does). */
    int32_t AverageTable1A8();

    /* 0x435560 (thiscall, one argument: the key; ret 4): virtual slot 14. Returns the id of the listed object (or the word at
       +0x17E) whose slot 15 gives the key; 0 when none does. See the .cpp */
    uint32_t FindIdForKey(int32_t key);

    /* 0x4351A0 (thiscall, two arguments: the building and the object id; ret 8): virtual slot 19. Sets the object's target (the
       settler of the id) and its flags and the role's two floats; the building gets the logic-update task 0x0E. See the .cpp */
    bool Slot19(game::simulation::ObjectBase *obj, uint32_t id);

    /* 0x435880 (thiscall, two arguments, unused; ret 8; virtual slot 23): a no-op. The name is a guess. */
    void NoOp23(int a, int b);

    /* 0x4359E0 (thiscall, one argument: the object; ret 4; not virtual): takes one item from the first listed object of the second
       list whose pile has an item to take (byte +0x45 above byte +0x46), then sets byte +0x17D from a delay. Returns nothing. */
    void TakeOneFromSecondList(game::simulation::ObjectBase *obj);

    /* 0x435980 (thiscall, no arguments; ret 0; not virtual): fills the mine's first pile. The pile is the first id of the second list
       (+0x19C; 0 when the list is empty), taken from the object table. When that object is a pile (kind 0x10), CPile::AddAmount
       takes up to 8 - byte +0x47 - the pile's amount (virtual slot 10) items; nothing when that is not positive. Called by
       PriestSpellCast::FillMines. The name is a guess. */
    void FillFirstPile();

    /* 0x435EA0 (thiscall, two stack arguments: the object (not read) and the flag, of which only the low byte counts; ret 8; not
       virtual): shifts the table +0x1A8 down by one byte (its last byte stays) and stores 100 or 0 at its 15th byte (+0x1B6). */
    void ShiftTable1A8(const void *unused, uint32_t flag);

    /* 0x435B30 (thiscall, one argument: the object; ret 4; not virtual): draws a random cell around the object's position, and when
       the cell's high nibble equals byte +0x17C and the draw passes, marks the cell. Returns true when it marked a cell (al). */
    bool MarkRandomCell(game::simulation::ObjectBase *obj);

    /* the fields after IBuildingRole (0x178 bytes), offsets of the original */
    void    *tableEntry;      /* +0x178: the table entry of the object (set by SetTableEntry), a 0x350-byte record */
    uint8_t  markCellKind;         /* +0x17C: zeroed by slot 6 */
    uint8_t  takeDelay;         /* +0x17D: set to 10 by slot 6 */
    uint16_t watchedObjectId;        /* +0x17E: the id of a second object (its search is not rebuilt) */
    uint16_t word180;         /* +0x180: printed by the debug dump */
    uint16_t word182;         /* +0x182: printed by the debug dump */
    uint16_t word184;         /* +0x184: printed by the debug dump */
    char     pad186[0x188 - 0x186];   /* +0x186: not named */
    uint32_t listWord188;     /* +0x188: the first dword of the list struct (not used by the rebuilt code) */
    uint16_t *idsBegin;       /* +0x18C: the list of object ids (uint16 each), begin; freed by the destructor body */
    uint16_t *idsEnd;         /* +0x190: the list end (the count is (end - begin) / 2) */
    uint16_t *idsStorageEnd;  /* +0x194: the storage end of the list at +0x18C */
    uint32_t listWord198;     /* +0x198: the first dword of the second list's vector object (msvc6::Vector: first at +0x19C, last at +0x1A0) */
    uint16_t *ids2Begin;      /* +0x19C: the second list of object ids (uint16 each), begin; freed by the destructor body */
    uint16_t *ids2End;        /* +0x1A0: the end of the second list */
    uint16_t *ids2StorageEnd; /* +0x1A4: the storage end of the second list */
    uint8_t  table1A8[0x1B8 - 0x1A8]; /* +0x1A8: a 15-byte table read by AverageTable1A8 (0x435EE0, rebuilt); its first 15 bytes are cleared by slot 6 */
    int32_t  counter1B8;      /* +0x1B8: counts the steps in which the table's average is not positive (slot 3) */
};

/* the field offsets (the class adds fields to IBuildingRole, so it is not standard layout; the offsets are the original's) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CMineRole, tableEntry) == 0x178, "tableEntry");
static_assert(offsetof(CMineRole, markCellKind) == 0x17C, "markCellKind");
static_assert(offsetof(CMineRole, watchedObjectId) == 0x17E, "watchedObjectId");
static_assert(offsetof(CMineRole, word180) == 0x180, "word180");
static_assert(offsetof(CMineRole, word182) == 0x182, "word182");
static_assert(offsetof(CMineRole, word184) == 0x184, "word184");
static_assert(offsetof(CMineRole, listWord188) == 0x188, "listWord188");
static_assert(offsetof(CMineRole, idsBegin) == 0x18C, "idsBegin");
static_assert(offsetof(CMineRole, idsEnd) == 0x190, "idsEnd");
static_assert(offsetof(CMineRole, idsStorageEnd) == 0x194, "idsStorageEnd");
static_assert(offsetof(CMineRole, ids2Begin) == 0x19C, "ids2Begin");
static_assert(offsetof(CMineRole, ids2End) == 0x1A0, "ids2End");
static_assert(offsetof(CMineRole, ids2StorageEnd) == 0x1A4, "ids2StorageEnd");
static_assert(offsetof(CMineRole, counter1B8) == 0x1B8, "counter1B8");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CMineRole_TypeId(game::roles::buildings::CMineRole *self);
void CC_THISCALL S4R_CMineRole_DtorBody(game::roles::buildings::CMineRole *self); /* 0x434B50 */
game::roles::buildings::CMineRole *CC_THISCALL S4R_CMineRole_ConstructForLoad(game::roles::buildings::CMineRole *self, void *stream); /* 0x434BB0, ret 4 */
game::roles::buildings::CMineRole *CC_THISCALL S4R_CMineRole_Construct(game::roles::buildings::CMineRole *self); /* 0x4349F0, ret 0 */
void CC_THISCALL S4R_CMineRole_FillSecondList(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj); /* 0x4355F0 */
game::roles::buildings::CMineRole *CC_THISCALL S4R_CMineRole_ScalarDeleting(game::roles::buildings::CMineRole *self, unsigned flags);
int CC_THISCALL S4R_CMineRole_Kind(game::roles::buildings::CMineRole *self);
void CC_THISCALL S4R_CMineRole_SetTableEntry(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object);
uint8_t CC_THISCALL S4R_CMineRole_ReturnTrue(game::roles::buildings::CMineRole *self);
uint8_t CC_THISCALL S4R_CMineRole_ReturnTrue11(game::roles::buildings::CMineRole *self);
int CC_THISCALL S4R_CMineRole_ReturnZero(game::roles::buildings::CMineRole *self, int unused);
void CC_THISCALL S4R_CMineRole_EnsureOwnerTask(game::roles::buildings::CMineRole *self, int unused);
void CC_THISCALL S4R_CMineRole_StepAndDraw(game::roles::buildings::CMineRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x435430 */
void CC_THISCALL S4R_CMineRole_StartObjectTask(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object); /* 0x4352E0 */
int32_t CC_THISCALL S4R_CMineRole_AverageTable1A8(game::roles::buildings::CMineRole *self, const void *unused); /* 0x435EE0 (ret 4) */
void CC_THISCALL S4R_CMineRole_Slot6(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj); /* 0x434FC0 */
void CC_THISCALL S4R_CMineRole_Slot22(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object, int32_t flag); /* 0x435CA0 */
uint32_t CC_THISCALL S4R_CMineRole_FindIdForKey(game::roles::buildings::CMineRole *self, int32_t key); /* 0x435560 */
void CC_THISCALL S4R_CMineRole_NoOp23(game::roles::buildings::CMineRole *self, int a, int b); /* 0x435880 */
uint8_t CC_THISCALL S4R_CMineRole_Slot19(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x4351A0 */
void CC_THISCALL S4R_CMineRole_Dump(game::roles::buildings::CMineRole *self, void *stream); /* 0x434D80 */
void CC_THISCALL S4R_CMineRole_TakeOneFromSecondList(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj); /* 0x4359E0 (ret 4) */
void CC_THISCALL S4R_CMineRole_FillFirstPile(game::roles::buildings::CMineRole *self); /* 0x435980 (ret 0) */
void CC_THISCALL S4R_CMineRole_ShiftTable1A8(game::roles::buildings::CMineRole *self, const void *unused, uint32_t flag); /* 0x435EA0 (ret 8) */
uint8_t CC_THISCALL S4R_CMineRole_MarkRandomCell(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj); /* 0x435B30 (ret 4) */

void CC_THISCALL S4R_CMineRole_RunWork(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object); /* 0x435890 (ret 4) */

#endif
