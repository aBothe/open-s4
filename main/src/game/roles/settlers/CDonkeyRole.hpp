/* game/roles/settlers/CDonkeyRole.hpp - the donkey settler role (RTTI CDonkeyRole, vtable 0x5C6D18, role id 0x14 = DONKEY, see
   RoleCatalog.hpp). PARTIAL: the small virtual slots are rebuilt here (0, 3, 5, 8, 11, 18, 19); the logic step (slot 10,
   0x448850), the job step (slot 7, 0x4486A0) stay original; the event handler (slot 14, 0x449490) is rebuilt (HandleEvent); slot 33
   (0x4493D0) is rebuilt (Slot33), with their helpers (the step after a release, slot 9, and the check of slot 17 are rebuilt: QueueStep, CheckTarget)
   (0x448AC0 to 0x4494xx, see CDonkeyRole.cpp).
   Fields: the derived fields start at 0x30 (ISettlerRole is 0x30 bytes): donkeyId (+0x30, the object or settler id set by
   Assign), and +0x40 (the dword tested by IsIdle). The other derived fields (+0x34..+0x78: the two table entries at +0x54,
   the manager pointer at +0x58) have neutral names, their meaning is not known. */
#ifndef S4R_CDONKEYROLE_HPP
#define S4R_CDONKEYROLE_HPP

#include "game/info/CVehicleLoadInfo.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/settlers/DonkeyTableEntry.hpp"
#include "game/roles/RoleEvent.hpp"

/* CDonkeyRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CDonkeyRole final : public ISettlerRole {
public:
    CDonkeyRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CDonkeyRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CDonkeyRole::GlobalValue());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CDonkeyRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CDonkeyRole::Unlink(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CDonkeyRole::MakeWalker(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CDonkeyRole::JobStep(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CDonkeyRole::WalkAdvance(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CDonkeyRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CDonkeyRole::LogicUpdate(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CDonkeyRole::Assign(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CDonkeyRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    int VirtualAdjustValue(int value) override
    {
        return this->CDonkeyRole::CheckTarget(value);
    } /* 17 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CDonkeyRole::RoleId());
    } /* 18 */
    uint32_t VirtualIsIdle() override
    {
        return static_cast<uint32_t>(this->CDonkeyRole::IsIdle());
    } /* 19 */
    virtual bool VirtualSlot33(bool flag)
    {
        return this->CDonkeyRole::Slot33(flag);
    } /* 33 */

    static uint32_t &SnapshotSize() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::Instance()) + 0x4u)); } /* the size record of the snapshot (0x18) */
    static uint32_t &SnapshotField50() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::Instance()) + 0x8u)); } /* snapshot of this +0x50 (see the comment at the use) */
    static uint32_t &SnapshotFirst54() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::Instance()) + 0xCu)); } /* snapshot of entries[0].first (this +0x54) */
    static uint32_t &SnapshotField5C() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::Instance()) + 0x14u)); } /* snapshot of entries[0].field08 (this +0x5C) */
    static uint32_t &SnapshotSecond60() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::Instance()) + 0x18u)); } /* snapshot of entries[1].first (this +0x60) */
    static int &StoredValue() { return ::game::persistence::PersistentClassIds::donkeyRole; }
    /* 0x448050 (thiscall, no arguments; ret 0; returns this): the factory's constructor. The ISettlerRole constructor
       0x4586C0, then the vtable 0x5C6D18 and the fields zeroed. */
    CDonkeyRole *Construct();

    /* 0x448110 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710)
       first; its unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the fields +0x6C, +0x70, +0x74 and the byte +0x78 are
       zeroed, the vtable 0x5C6D18 is stored and the version must be 1 to 5 (else the invalid-version throw). Then the byte +0x2C (short),
       the bytes +0x2D, +0x2E, +0x2F (bool), the dwords +0x30, +0x34, +0x38, +0x3C, +0x40 and +0x44, the byte +0x48 (short), the words
       +0x4A and +0x4C (unsigned short), the table entries (see the .cpp). From 2 on the byte +0x68 (bool); from 3 on the dword +0x6C;
       from 4 on the dword +0x74; at 5 the byte +0x78 (bool). */
    CDonkeyRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x4480D0 (thiscall, no arguments; ret 0): virtual slot 0, the global at 0x62965C (its owner is not known) */
    int GlobalValue();

    /* 0x4480B0 (thiscall, no arguments; ret 0): virtual slot 18, the role id of the donkey (0x14, DONKEY) */
    int RoleId();

    /* 0x4480C0 (thiscall, no arguments; ret 0): virtual slot 19: 1 when the dword at +0x40 is zero, else 0 */
    int IsIdle();

    /* 0x448580 (thiscall, one argument: the settler; ret 4): virtual slot 3, unlinks the settler from its cell (0x526010) */
    void Unlink(game::simulation::ObjectBase *settler);

    /* 0x448670 (thiscall, one argument: the settler; ret 4): virtual slot 5. The settler's walker (0x5257F0 with type 0 and the
       settler's player, the byte at +0x20 shifted by 4) gets its slot 2 call with (-1, 0). Returns the walker. The this
       pointer is not read. */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x448820 (thiscall, one argument: the settler; ret 4): virtual slot 8, the walk advance of the state 0x20: the settler's
       byte at +0x24 grows by the role's byte at +0x08 and is reset to 0 when it reaches the role's byte at +0x07. */
    void WalkAdvance(game::simulation::ObjectBase *settler);

    /* 0x448590 (thiscall, one argument: the settler; ret 4): virtual slot 11, the task assignment: donkeyId (+0x30) becomes the
       settler's id, the settler's cell link is cleared (0x526010), its flags get the mask 0xFFFCDDFF and bit 0x4000, and the
       dwords +0x34, +0x38 and +0x40 are zeroed. */
    void Assign(game::simulation::ObjectBase *settler);

    /* 0x449050 (thiscall, one argument: a position; ret 4): the donkey's target setter. It does nothing while the word at
       +0x4C is zero. Otherwise the object of donkeyId (+0x30) is taken when it is of kind 1 (else none), the position is
       stored at +0x18, and while the byte at +0x2F is set that object walks to the position (MovingEntity::WalkTo, flags 0)
       and runs BaseStep (the role's virtual slot 4) on it. The walk does not test the object, as the original does not. */
    void SetTargetPos(uint32_t pos);

    /* 0x449110 (thiscall, two arguments: the position, the flags; ret 8): the walk of the target object of donkeyId (kind 1):
       WalkTo(pos, flags), the state becomes 6, the target's action becomes Walk, then BaseStep (slot 4) runs with the target.
       Does nothing when pos or donkeyId is zero. */
    void StartWalk(int pos, int flags);

    /* 0x4490A0 (thiscall, two arguments: the position, the id; ret 8). The target (donkeyId) is the object of that id when it is a
       settler (else none). The target gets the goal of GoalTable::Send with its race and the word 0xED; then LogicStep (the role's
       virtual slot 10) runs with the target; StartWalk(pos, 0) walks it; taskState becomes 5 and releaseObjectId takes the id. Bug of the
       original kept: the race of a missing target is read without a null test (a fault at address 0x20). The name is a guess. */
    void AssignWalk(uint32_t pos, uint32_t id);

    /* 0x4480E0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the deleting destructor. It stores
       the ISettlerRole vtable 0x5C67A8 at +0x00 (the base destructor body 0x448100), then deletes the object when bit 0 of
       the flags is set. */
    CDonkeyRole *DeletingDestructor(uint32_t flags);

    /* 0x4482F0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base dump 0x458920 (ISettlerRole,
       not rebuilt, called by address) runs first; then ' ' 5 ' ', ' ' the byte +0x2C (int) ' ', the bytes +0x2D, +0x2E and +0x2F
       (bool, as the byte's low bit set) ' ' each, the dwords +0x30, +0x34, +0x38, +0x3C, +0x40 and +0x44 (int), the byte +0x48
       (int), the words +0x4A and +0x4C (16 bits), then for the two table entries (+0x54, +0x60) their first dword, the dword
       +0x04 and the dword 8 bytes before that (+0x50 for the first, the first entry's +0x08 for the second), then the byte +0x68
       (bool), the dwords +0x6C and +0x74 (int) and the byte +0x78 (bool). */
    void Dump(io::stream::TextWriter &stream);

    /* 0x4493D0 (thiscall, one argument: the flag (its low byte); ret 4; returns bool; virtual slot 33): resets the info record
       CVehicleLoadInfo (0x4A95A0), copies the table and firstCarryKind into it, sets its +0x04 to 0x18, and sends event 0x25C (flag set)
       or 0x25A with the record as lParam to the event engine. Returns SendAMessage's answer. The EH frame of the original is not
       reproduced: its FuncInfo has no try block, and it only destroys the local event while unwinding. */
    bool Slot33(bool flag);

    /* 0x449490 (thiscall, two arguments: the settler, the event; ret 8; virtual slot 14): the event handler. Types 7 and 9
       release the targets at words +0x4A and +0x4C; type 10 sends the goal of the two targets; type 11 takes the job of the
       event's object. The other types are reported unless the settler's flag 0x20000000 is set. No try block in the original. */
    void HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

    /* 0x448D00 (thiscall, no arguments; ret 0; returns a bool): true when the first dword of one of the two 12-byte entries
       of the table at +0x54 is not zero (the entries at +0x54 and +0x60). Called by the check of slot 17 (0x4485E0). */
    bool HasTableEntry();

    /* 0x448DD0 (thiscall, no arguments; ret 0): returns the dword at +0x34 (firstTargetId, zeroed by Assign). The name is a guess. */
    int ReturnField34();

    /* 0x448EB0 (thiscall, no arguments; ret 0): returns the dword at +0x38 (secondTargetId, zeroed by Assign). The name is a guess. */
    int ReturnField38();

    /* 0x448DE0 (thiscall, no arguments; ret 0): releases the first target (firstTargetId). When byte +0x2F is set and firstTargetId names a
       building (kind 8), the building's +0x58 object gets 0x43D230 with (donkeyId, 2); then firstTargetId is cleared. When secondTargetId names a
       building, secondTargetId becomes 0, firstTargetId takes that id, the +0x58 object of the building gets 0x43CFC0 with (donkeyId, 2, byte
       +0x68), and StartWalk runs with the position (+0x4C) of the building of firstTargetId and flags 0. Otherwise TaskEndCheck, ReturnTargetToPrev
       (ReturnTargetToPrev) and SetOwnerValue(0) run. The name is a guess. */
    void ReleaseTarget34();

    /* 0x448EC0 (thiscall, no arguments; ret 0): releases the second target (secondTargetId): secondTargetId is cleared; when byte +0x2E is set,
       the +0x58 object of the building of the old secondTargetId gets 0x43D230 with (donkeyId, 2). Then, when firstTargetId is zero,
       SetOwnerValue(0) and ReturnTargetToPrev run. The name is a guess. */
    void ReleaseTarget38();

    /* 0x449240 (thiscall, no arguments; ret 0): swaps the two targets. Does nothing unless donkeyId names a settler. The walk
       position is the +0x4C dword of the building of secondTargetId when swapPositionSource is 1, of firstTargetId when swapPositionSource is 2 (a missing building is
       read at address 0x4C, as the original does), else prevPos (+0x1C). The settler of donkeyId gets WalkTo(position, 0); then
       firstTargetId and secondTargetId are swapped, ResetSwapState runs on the role and byte +0x78 becomes 1. The name is a guess. */
    void SwapTargets();

    /* 0x449370 (thiscall, no arguments; ret 0; returns false): the task-end check. QueueStep (slot 9) runs it when the task list
       has ended. The target (donkeyId) is taken when it is a settler (else none); when HasTableEntry is true the settler goes to
       DropCargo; then GoalTable::Send(target, its race, its word at +0x0C). The target is read
       without a null test, as the original does. */
    bool TaskEndCheck();

    /* 0x449190 (thiscall, no arguments; ret 0): when donkeyId is set and the cell of the old position (prevPos) and the cell of the
       target hold records with the same high word (the object index), the task-end check runs, the target's walk byte +0x24 becomes
       1, the target walks back to prevPos (flags 0), this state becomes 6, the target's action becomes Walk, BaseStep runs on the
       target, and byte +0x78 becomes 1. The eax left at the ret is not reproduced (see CDonkeyRole.cpp). The name is a guess. */
    void ReturnTargetToPrev();

    /* 0x448640 (thiscall, no arguments; ret 0): when donkeyId is set, the target (a settler, else none) gets RegisterForLogicUpdate(1).
       The name is a guess. */
    void WakeTarget();

    /* 0x448EA0 (thiscall, one argument: the id; ret 4): the second target (secondTargetId) gets the id. The eax left at the ret is the
       argument (not reproduced). The name is a guess. */
    void SetField38(uint32_t value);

    /* 0x449800 (thiscall, no arguments; ret 0): the flag byte +0x68 (entries[1].byte08) and the dword +0x74 (swapPositionSource) become zero,
       the source of the walk position in SwapTargets. The name is a guess. */
    void ResetSwapState();

    /* 0x449790 (thiscall, one stack argument: the flag byte; ret 4; eax not reproduced, every caller ignores it). When the target
       (TargetSettler of donkeyId) is found: flag 0 sets swapPositionSource to 0; another flag clears the bits 0x30000 of the target's flags, and
       swapPositionSource becomes 1 when it was 0 or 2, 2 when it was 1 (other values stay). Then entries[1].byte08 takes the flag. */
    void SetTaskFlag(uint8_t flag);

    /* 0x448D50 (thiscall, one argument: the settler; ret 4): the role's carried goods are dropped at the settler's position. For each
       of the 0x2B kinds, the count of the kind (CarriedCount) is dropped in batches of at most eight: DepositNear (0x41B6F0) at the
       settler's position, then TakeCarried takes the batch from the role. Last, the settler's flags lose the bits 0x30000.
       The name is a guess. */
    void DropCargo(game::simulation::ObjectBase *settler);

    /* 0x448AC0 (thiscall, one argument: the kind; ret 4; returns the count): the carried count of the kind, the sum of the counts of
       the two records whose key equals the kind (keys at +0x50 and +0x5C, counts at +0x54 and +0x60). The name is a guess. */
    int CarriedCount(int kind);

    /* 0x448C10 (thiscall, one argument: the kind; ret 4; returns bool): true when a carry record has key 0 (free), or the record whose
       key is the kind has 8 - count positive (signed). The scan answers at the first record that passes. The name is a guess. */
    bool CanAcceptKind(int32_t kind);

    /* 0x448C50 (thiscall, one argument: the kind; ret 4; returns int): the free room of the kind, the sum of 8 - count over the
       records whose key equals the kind, each counted only when that is positive (signed). The name is a guess. */
    int KindFreeCapacity(int32_t kind);

    /* 0x448C90 (thiscall, no arguments; ret 0; returns int): 8 for each carry record whose key is zero (free), so 0, 8 or 16.
       The name is a guess. */
    int EmptyRecordCapacity();

    /* 0x448CB0 (thiscall, no arguments; ret 0; returns bool): when the byte +0x68 (entries[1].byte08) is set, the counts are added in
       order and true is returned as soon as the sum reaches 0x10; otherwise false at the first record with key 0 or with 8 - count
       positive, and true when both pass. So true means the carry is full (the trading building's dispatch test). The name is a guess. */
    bool IsLoadFull();

    /* 0x448B90 (thiscall, two arguments: the kind, the amount; ret 8; returns the amount left, in eax). A negative amount does nothing
       and returns 0. Otherwise each record of the kind gives up min(count, amount) (its key is cleared when its count reaches zero),
       the taken amount is added to carryTakenTotal, and the amount left is returned. Then, when the target (donkeyId, read at +0x14 with no
       test, as the original does) has the selection bits 0x600, slot 33 runs with 1. The name is a guess. */
    int TakeCarried(int kind, int amount);

    /* 0x448AE0 (thiscall, two arguments: the kind, the amount; ret 8; returns the amount left, in eax). Each record of the kind takes
       min(8 - count, amount) (signed), then each record with key 0 takes min(amount, 8) and gets the kind as key; the taken part of
       the second pass is added to carryAddedTotal. Then, when the target (TargetSettler, no test, as the original) has the selection bits 0x600,
       slot 33 runs with 1. The name is a guess. */
    int32_t AddCarried(int32_t kind, int32_t amount);

    /* 0x448D20 (thiscall, one argument: the kind; ret 4; returns bool): true when one of the two records has the kind as its key and a
       positive count (signed). The name is a guess. */
    bool HasCarried(int32_t kind);

    /* 0x449160 (thiscall, no arguments; ret 0; returns the player of the target): the player (the byte +0x20 shifted by 4) of the target
       settler, or 0 when the target is none. The whole eax is read by the trading building's dispatch. The name is a guess. */
    uint32_t TargetPlayer();

    /* 0x448F20 (thiscall, no arguments; ret 0): the job cleanup. Clears carryTakenTotal; when byte +0x2E is set, the building of secondTargetId
       gets DispatchTaskKindA (donkeyId, 2); when byte +0x2D is set and byte +0x48 is zero, the pile of word +0x4A gets its slot 15
       (the byte +0x48 is its low byte), CPile::QueueStep (donkeyId), word +0x4A becomes 0 and the role's slot 9 (ReleaseStep) runs
       on the target. When byte +0x2F is set, the buildings of firstTargetId (DispatchTaskKindA) and secondTargetId (DispatchTaskKindB) get the
       task; when releaseObjectId is positive, the object of releaseObjectId (kind 2 or 4) gets CBuilding::ReleaseSettler (donkeyId) and releaseObjectId
       becomes 0; then byte +0x78, when set, becomes 0 and TaskEndCheck runs. The name is a guess. */
    void CleanupJob();

    /* 0x448A90 (thiscall, one argument: the settler; ret 4; virtual slot 9): the step after a release. The settler's task moves to
       the next node; when that is not the list's sentinel the logic step (this role's slot 10) runs, else 0x449370 runs on the role. */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x4486A0 (thiscall, one argument: the settler; ret 4; virtual slot 7): the job step (see CDonkeyRole.cpp) */
    void JobStep(game::simulation::ObjectBase *settler);

    /* 0x448850 (thiscall, one argument: the settler; ret 4; virtual slot 10): the logic step (see CDonkeyRole.cpp) */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x4485E0 (thiscall, one argument, not read; ret 4; virtual slot 17): always returns 0. With a table entry (HasTableEntry), a
       target id, and a state other than the walk (0x20), the target gets the goal GoalTable::Send(target, its kind nibble, 0xA2). */
    int32_t CheckTarget(int32_t unused);

    uint32_t donkeyId;  /* +0x30: the id set by Assign (the settler's id; the original stores a dword) */
    int      firstTargetId;   /* +0x34: zeroed by Assign (not named yet) */
    int      secondTargetId;   /* +0x38: zeroed by Assign (not named yet) */
    int      releaseObjectId;   /* +0x3C: not named yet */
    int      taskState;   /* +0x40: tested by IsIdle, zeroed by Assign */
    uint32_t field44;   /* +0x44: zeroed by the constructor (meaning not known) */
    uint8_t  byte48;    /* +0x48: a byte of the job step (the carry's second argument; meaning not known) */
    uint8_t  pad49;
    uint16_t word4A;    /* +0x4A: zeroed by the constructor (meaning not known) */
    uint16_t word4C;    /* +0x4C: SetTargetPos does nothing while it is zero (meaning not known) */
    uint8_t  pad4E[0x50 - 0x4E];
    uint32_t firstCarryKind;   /* +0x50: zeroed by the constructor (meaning not known) */
    DonkeyTableEntry entries[2]; /* +0x54 and +0x60 */
    uint32_t carryTakenTotal;   /* +0x6C: zeroed by the constructor (meaning not known) */
    uint32_t carryAddedTotal;   /* +0x70: the same */
    uint32_t swapPositionSource;   /* +0x74: the same */
    uint8_t  taskEndPending;    /* +0x78: the same */
};

/* offsetof is not used here: ISettlerRole and CDonkeyRole both have data members, so the class is not standard-layout */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CDonkeyRole, donkeyId) == 0x30, "donkeyId");
static_assert(offsetof(CDonkeyRole, taskState) == 0x40, "taskState");
static_assert(offsetof(CDonkeyRole, field44) == 0x44, "field44");
static_assert(offsetof(CDonkeyRole, word4A) == 0x4A, "word4A");
static_assert(offsetof(CDonkeyRole, word4C) == 0x4C, "word4C");
static_assert(offsetof(CDonkeyRole, firstCarryKind) == 0x50, "firstCarryKind");
static_assert(offsetof(CDonkeyRole, entries) == 0x54, "entries");
static_assert(offsetof(CDonkeyRole, carryTakenTotal) == 0x6C, "carryTakenTotal");
static_assert(offsetof(CDonkeyRole, taskEndPending) == 0x78, "taskEndPending");
#pragma clang diagnostic pop
static_assert(sizeof(CDonkeyRole) == 0x7C, "the donkey role up to its last known byte");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CDonkeyRole *CC_THISCALL S4R_CDonkeyRole_Construct(game::roles::settlers::CDonkeyRole *self);
game::roles::settlers::CDonkeyRole *CC_THISCALL S4R_CDonkeyRole_ConstructForLoad(game::roles::settlers::CDonkeyRole *self, void *stream); /* 0x448110, ret 4 */
int CC_THISCALL S4R_CDonkeyRole_GlobalValue(game::roles::settlers::CDonkeyRole *self);
int CC_THISCALL S4R_CDonkeyRole_RoleId(game::roles::settlers::CDonkeyRole *self);
int CC_THISCALL S4R_CDonkeyRole_IsIdle(game::roles::settlers::CDonkeyRole *self);
void CC_THISCALL S4R_CDonkeyRole_Unlink(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler);
void *CC_THISCALL S4R_CDonkeyRole_MakeWalker(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDonkeyRole_WalkAdvance(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDonkeyRole_Assign(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CDonkeyRole_SetTargetPos(game::roles::settlers::CDonkeyRole *self, uint32_t pos);
void CC_THISCALL S4R_CDonkeyRole_StartWalk(game::roles::settlers::CDonkeyRole *self, int pos, int flags); /* 0x449110, ret 8 */
void CC_THISCALL S4R_CDonkeyRole_AssignWalk(game::roles::settlers::CDonkeyRole *self, uint32_t pos, uint32_t id); /* 0x4490A0, ret 8 */
game::roles::settlers::CDonkeyRole *CC_THISCALL S4R_CDonkeyRole_DeletingDestructor(game::roles::settlers::CDonkeyRole *self, uint32_t flags);
bool CC_THISCALL S4R_CDonkeyRole_HasTableEntry(game::roles::settlers::CDonkeyRole *self);
void CC_THISCALL S4R_CDonkeyRole_ReturnTargetToPrev(game::roles::settlers::CDonkeyRole *self); /* 0x449190, ret 0 */
void CC_THISCALL S4R_CDonkeyRole_WakeTarget(game::roles::settlers::CDonkeyRole *self); /* 0x448640, ret 0 */
void CC_THISCALL S4R_CDonkeyRole_SetField38(game::roles::settlers::CDonkeyRole *self, uint32_t value); /* 0x448EA0, ret 4 */
void CC_THISCALL S4R_CDonkeyRole_ResetSwapState(game::roles::settlers::CDonkeyRole *self); /* 0x449800, ret 0 */
void CC_THISCALL S4R_CDonkeyRole_SetTaskFlag(game::roles::settlers::CDonkeyRole *self, uint32_t flag); /* 0x449790, ret 4 */
void CC_THISCALL S4R_CDonkeyRole_DropCargo(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler); /* 0x448D50, ret 4 */
void CC_THISCALL S4R_CDonkeyRole_CleanupJob(game::roles::settlers::CDonkeyRole *self); /* 0x448F20, ret 0 */
int CC_THISCALL S4R_CDonkeyRole_ReturnField34(game::roles::settlers::CDonkeyRole *self); /* 0x448DD0 */
int CC_THISCALL S4R_CDonkeyRole_ReturnField38(game::roles::settlers::CDonkeyRole *self); /* 0x448EB0 */
void CC_THISCALL S4R_CDonkeyRole_ReleaseTarget34(game::roles::settlers::CDonkeyRole *self); /* 0x448DE0, ret 0 */
void CC_THISCALL S4R_CDonkeyRole_ReleaseTarget38(game::roles::settlers::CDonkeyRole *self); /* 0x448EC0, ret 0 */
void CC_THISCALL S4R_CDonkeyRole_SwapTargets(game::roles::settlers::CDonkeyRole *self); /* 0x449240, ret 0 */
bool CC_THISCALL S4R_CDonkeyRole_TaskEndCheck(game::roles::settlers::CDonkeyRole *self); /* 0x449370, ret 0 */
void CC_THISCALL S4R_CDonkeyRole_QueueStep(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler); /* 0x448A90, ret 4 */
void CC_THISCALL S4R_CDonkeyRole_JobStep(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler); /* 0x4486A0, ret 4 */
void CC_THISCALL S4R_CDonkeyRole_LogicUpdate(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler); /* 0x448850, ret 4 */
int32_t CC_THISCALL S4R_CDonkeyRole_CheckTarget(game::roles::settlers::CDonkeyRole *self, int32_t unused); /* 0x4485E0, ret 4 */
void CC_THISCALL S4R_CDonkeyRole_Dump(game::roles::settlers::CDonkeyRole *self, void *stream); /* 0x4482F0, ret 4 */
bool CC_THISCALL S4R_CDonkeyRole_Slot33(game::roles::settlers::CDonkeyRole *self, bool flag); /* 0x4493D0, ret 4 */
void CC_THISCALL S4R_CDonkeyRole_HandleEvent(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev); /* 0x449490, ret 8 */
int CC_THISCALL S4R_CDonkeyRole_CarriedCount(game::roles::settlers::CDonkeyRole *self, int kind); /* 0x448AC0, ret 4 */
bool CC_THISCALL S4R_CDonkeyRole_CanAcceptKind(game::roles::settlers::CDonkeyRole *self, int32_t kind); /* 0x448C10, ret 4 */
int CC_THISCALL S4R_CDonkeyRole_KindFreeCapacity(game::roles::settlers::CDonkeyRole *self, int32_t kind); /* 0x448C50, ret 4 */
int CC_THISCALL S4R_CDonkeyRole_EmptyRecordCapacity(game::roles::settlers::CDonkeyRole *self); /* 0x448C90, ret 0 */
bool CC_THISCALL S4R_CDonkeyRole_IsLoadFull(game::roles::settlers::CDonkeyRole *self); /* 0x448CB0, ret 0 */
int CC_THISCALL S4R_CDonkeyRole_TakeCarried(game::roles::settlers::CDonkeyRole *self, int kind, int amount); /* 0x448B90, ret 8 */
int32_t CC_THISCALL S4R_CDonkeyRole_AddCarried(game::roles::settlers::CDonkeyRole *self, int32_t kind, int32_t amount); /* 0x448AE0, ret 8 */
bool CC_THISCALL S4R_CDonkeyRole_HasCarried(game::roles::settlers::CDonkeyRole *self, int32_t kind); /* 0x448D20, ret 4 */
uint32_t CC_THISCALL S4R_CDonkeyRole_TargetPlayer(game::roles::settlers::CDonkeyRole *self); /* 0x449160, ret 0 */

#endif
