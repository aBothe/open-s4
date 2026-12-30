/* game/roles/settlers/CSoldierRole.hpp - the soldier's settler role (RTTI CSoldierRole; primary vtable 0x5C967C at +0x00, the
   ISettlerRole vtable 0x5C9664 at +0x30; the five own slots of 0x5C9664 are 0x47B350, 0x45CD60, 0x45CFB0, 0x45CD90,
   0x45CF80). See CSoldierRole.cpp for the rebuilt functions and for what is still the original code.
   The base is ISelectableSettlerRole: the constructor 0x45B200 calls its constructor 0x452C70 first.
   Also rebuilt: the dump (slot 1, 0x45B590), the mixin's slot 3 (0x45CD90, SecondarySlot3), the destructor body (0x45B2D0),
   the settler step (0x45B860, RoleStep) and the goal path (0x45BF10, StartGoalPath).
   The fields after the base have neutral names where their meaning is not known; the object size is
   not yet read from the factory call. */
#ifndef S4R_CSOLDIERROLE_HPP
#define S4R_CSOLDIERROLE_HPP

#include "game/roles/SettlerTypeEntry.hpp"
#include "game/RingStepTable.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/objects/SelectionMark.hpp"
#include "game/map/MapPosition.hpp"

/* CSoldierRole.cpp */

namespace game::tasks {
class CEntityTask;
}

namespace game {
namespace movement {
class CWalking;
}
namespace roles {
struct RoleEvent;
}
}

namespace game {
namespace roles {
namespace settlers {

class CSoldierRole : public ISelectableSettlerRole, public game::roles::CWarriorBehavior {
public:
    CSoldierRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CSoldierRole(Created) { Construct(); }
    ~CSoldierRole() override { DestructorBody(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CSoldierRole::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CSoldierRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CSoldierRole::SetGoalEntry(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CSoldierRole::CreateWalk(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CSoldierRole::Slot7(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CSoldierRole::UpdateJob(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CSoldierRole::AdvanceJob(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CSoldierRole::TakeJob(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CSoldierRole::BeginWalk(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CSoldierRole::ConvertEventIntoGoal(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CSoldierRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CSoldierRole::Kind());
    } /* 18 */
    game::roles::CWarriorBehavior *VirtualBehavior() override
    {
        return static_cast<game::roles::CWarriorBehavior *>(this);
    } /* 22 */
    int VirtualSelectionMark(game::simulation::ObjectBase *settler) override
    {
        return static_cast<int>(RankSelectionMark(settler));
    } /* 27 */

    /* the behaviour's slots */
    uint32_t VirtualSlot1(game::simulation::ObjectBase *settler) override { return SecondarySlot1(this, settler); }
    uint32_t VirtualSlot2(game::simulation::ObjectBase *settler) override { return SecondarySlot2(this, settler); }
    uint32_t VirtualSlot3(game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t engageMode) override
    {
        return SecondarySlot3(this, settler, targetId, engageMode);
    }
    void VirtualSlot4(game::simulation::ObjectBase *settler) override { SecondarySlot4(this, settler); }

    static uint16_t &GarrisonCount() { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0x1Au)); } /* the count of the object loop in ConvertEventIntoGoal (guess) */
    static uint16_t &NeighbourWalkLimit() { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0x16u)); } /* the limit (fourth field) of the NeighbourWalk in Slot7 (guess) */
    static uint32_t &TickDelay() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::Logic_MedicTicksToRegeneration)); } /* the tick period of the attack-charge recharge in Slot7 (guess) */
    static uint32_t &AttackChargesLimit() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::Logic_MedicNumberOfHealings)); } /* the bound of attackCharges in Slot7, read as a dword (guess) */
    static uint8_t &InitialAttackCharges() { return reinterpret_cast<uint8_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::Logic_MedicNumberOfHealings)); } /* the byte that starts attackCharges (guess) */
    /* the role ids (slot 18) of this class and of the classes derived from it (CHJBRole answers SQUAD_LEADER) */
    static bool IsSoldierRoleId(game::roles::SettlerRoleId id)
    {
        return id == game::roles::SettlerRoleId::SOLDIER || id == game::roles::SettlerRoleId::SABOTEUR
            || id == game::roles::SettlerRoleId::SHAMAN || id == game::roles::SettlerRoleId::SQUAD_LEADER;
    }
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::soldierRole; }
    /* 0x45B200 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor 0x452C70, the warrior
       behaviour mixin at +0x30 (0x47B320), a list sentinel at +0x58 (game_new 0x20 bytes), the vtables 0x5C967C at +0 and
       0x5C9664 at +0x30, and the fields zeroed. Its frame has an EH record in the original: the cleanup on an exception is
       not reproduced. The derived constructors (0x452940, 0x45D170) call it first. */
    CSoldierRole *Construct();

    /* 0x45B2A0 (thiscall, no arguments; ret 0): virtual slot 0 of the primary vtable, the role's type id (the global at
       0x62BF80). The squad leader overrides it (CSquadLeaderRole::TypeId). */
    int TypeId();

    /* 0x45B290 (thiscall, no arguments; ret 0): virtual slot 18 of the primary vtable, the soldier's kind number (7) */
    game::roles::SettlerRoleId Kind();

    /* 0x45B350 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Versions 1 and 2
       (a version of 0 or 3 or more throws, ThrowSettlerLoadError). The entity list at +0x58 (count +0x5C) is filled as in
       CThiefRole::Load. See the .cpp for the two version tails. */
    CSoldierRole &Load(io::stream::TextReader &stream);

    /* 0x45B590 (slot 1, thiscall, one argument: the stream; ret 4): the debug dump. The base dump ISelectableSettlerRole::Dump
       (0x452D30) first, then ' ' 2 ' ', the mixin's target (int), the mixin's flags (unsigned), the queue's count (unsigned),
       then each queue entry through its record's virtual slot 1, then the count of entries before the goal's queue stop (or 0),
       then ' ' (pendingJob != 0 ? 1 : 0) ' ', attackCharges (int) and lastRechargeTick (unsigned). */
    void Dump(io::stream::TextWriter &stream);

    /* 0x45B2B0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of the primary vtable, the scalar deleting
       destructor. Its body DestructorBody (0x45B2D0: it frees the entity list at +0x58 and stores the vtables) runs first; the
       object is freed only when bit 0 of the flags is set. */
    CSoldierRole *ScalarDeleting(unsigned flags);

    /* 0x45B2D0 (thiscall, no arguments; ret 0; no result): the destructor body. Stores the primary vtable and the secondary one,
       clears pendingJob, unlinks and frees every node of the queue (the size goes down by one for each), frees the sentinel, clears
       the sentinel and the size, then ISelectableSettlerRole::ResetBaseVtable. Called by ScalarDeleting, and by address by the
       derived destructors (CSaboteurRole, CShamanRole, CSquadLeaderRole, CHJBRole). The eax it leaves is not read by any caller. */
    void DestructorBody();

    /* 0x45B860 (thiscall, one argument: the settler; ret 4; returns eax): the settler's step by its flags. Its eax at the ret is the
       settler's logic update slot (+0x30) as the last callee stored it. Slot 7 returns it (see the .cpp). */
    uint32_t RoleStep(game::simulation::ObjectBase *settler);

    /* 0x45BF10 (thiscall, four arguments: the settler, x, y, mode; ret 0x10; returns al): rebuilds the settler's goal records in the
       role's queue (the records and the steps are in the .cpp). Returns true when the step is started. */
    bool StartGoalPath(game::simulation::ObjectBase *settler, uint32_t x, uint32_t y, uint32_t mode);

    /* 0x45CF80 (thiscall on the mixin, one argument: the settler; ret 4): slot 4 of the secondary vtable 0x5C9664 (this is the
       mixin at +0x30, so the primary object is this - 0x30). Calls the settler's RegisterForLogicUpdate(1) (0x470C70, hooked),
       sets the settler's byte +0x46 to 0, then calls the primary object's virtual slot 9 with the settler. Static: it takes the
       mixin, not the role. Also the slot 4 of the squad leader's and the saboteur's secondary vtables (through 0x45D520). */
    static void SecondarySlot4(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler);

    /* 0x45CD60 (on the mixin, one argument: the settler; ret 4; returns eax): slot 1 of the secondary vtable 0x5C9664. Calls the
       settler's goal check 0x454550 (thiscall on the settler, no arguments), then 0x45CC70 on the primary object with the settler and
       that result; returns the result with all 32 bits of eax. Also the slot 1 of the squad leader's and the saboteur's vtables
       (through the same mixin). */
    static uint32_t SecondarySlot1(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler);

    /* 0x45CFB0 (on the mixin, one argument: the settler; ret 4; returns eax): slot 2 of the secondary vtable 0x5C9664. Clears the
       settler's byte +0x46, calls the walker's (settler +0x54) virtual slot 4 with the settler's position dword and 0, then 0x454590
       on the settler with that value, then 0x45CC70 on the primary object; returns the 0x454590 result. */
    static uint32_t SecondarySlot2(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler);

    /* 0x45CD90 (on the mixin, three arguments: the settler, the target id, the mode; ret 0xC; returns eax): slot 3 of the secondary
       vtable 0x5C9664. Its steps and the value it returns are in the .cpp. */
    static uint32_t SecondarySlot3(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler, uint32_t targetId,
                                   uint32_t mode);

    /* 0x45CCD0 (thiscall on the role, two arguments: the settler, the target id; ret 8): the role's goal for a target object. The
       mixin's Init (virtual slot 0, with the target's dword +0x48 and the flags 0x200000); the goal word of the entry at goalEntry
       (GoalTable::Word(entry, 0)) gives the lookup, sent to the settler's slot 28 with the word; the settler's flags lose 0x2200;
       unless the target's type is 0x18, the AI is told (SendAiEvent 0x12) with the settler's player and id and this role's targetId.
       The name is a guess from the use. */
    void SetTargetGoal(game::simulation::ObjectBase *settler, uint32_t targetId);

    /* the primary object (this - 0x30) of a secondary sub-object (the mixin at +0x30) */
    static CSoldierRole *PrimaryOfSecondary(game::roles::CWarriorBehavior *sub);

    /* 0x45C600 (thiscall, two arguments: the settler, the event; ret 8; no result): slot 14 of the secondary vtable 0x5C9664, the
       goal event conversion (ConvertEventIntoGoal, its trace text at 0x62C004). Shared by the soldier roles (CSaboteurRole and
       CSquadLeaderRole derive from this class) and by CHJBRole, which derives from the squad leader. The original's eax at the exits is not reproduced (see the .cpp). */
    void ConvertEventIntoGoal(game::simulation::ObjectBase *settler, game::roles::RoleEvent *event);

    /* 0x45B8C0 (slot 7 of the primary vtable 0x5C967C, thiscall, one argument: the settler; ret 4; returns eax): the settler's
       attack step by the role's state (0x10: the target object of the word +0x22; 0x22: the damage of the target; then the tail
       with the tick). Shared by CSaboteurRole and CSoldierRole (CSaboteurRole derives from this class); the steps are in the .cpp. */
    uint32_t Slot7(game::simulation::ObjectBase *settler);

    /* The functions below are the soldier family's other slots; their code is in CShamanRole.cpp. */

    /* 0x45B710 (slot 3, thiscall, one argument: the settler; ret 4): the goal entry of the walk and the goal record */
    void SetGoalEntry(game::simulation::ObjectBase *settler);
    /* 0x45BE40 (slot 8, thiscall, one argument: the settler; ret 4): the job update by the state */
    void UpdateJob(game::simulation::ObjectBase *settler);
    /* 0x45C550 (slot 9) */
    void AdvanceJob(game::simulation::ObjectBase *settler);
    /* 0x45C1E0 (slot 10, thiscall, one argument: the settler; ret 4): the job step by the state */
    void TakeJob(game::simulation::ObjectBase *settler);
    /* 0x45D060 (slot 27, stdcall, one argument: the settler; ret 4; returns a SelectionMark by the settler kind) */
    static game::simulation::SelectionMark RankSelectionMark(game::simulation::ObjectBase *settler);

    /* 0x45CFF0 (slot 5, thiscall, one argument: the settler; ret 4; returns the walk): a walk of type 0 for the settler's
       kind (byte +0x20 >> 4). Unlike the slave's CreateWalk, the walk is not started through its slot 2 */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x45B7D0 (slot 11, thiscall, one argument: the settler; ret 4): the start of a walk. Stores the settler's id at +0x12,
       clears +0x50, sets the settler's flags (0x32000 and the byte table at 0x72E0B4 for the settler's type), runs the walk
       cleanup (0x526010) and calls the second base's slot 0 with (settler, -1, 0). Then the state becomes 0x1B and +0x60
       gets the goal table entry of the settler's kind (byte +0x20 & 0xF) and word +0x0C */
    void BeginWalk(game::simulation::ObjectBase *settler);

    /* 0x45D010 (slot 16, thiscall, two arguments: the settler, the value; ret 8): when a target object exists (+0x20), its
       slot 16 is called with the settler's id. Returns 0 */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x45D050 (slot 22, thiscall; ret 0): the second base sub-object (this + 0x30), or 0 when this is 0 */
    void *SecondaryBase();

    /* the fields after the base (0x30 bytes); meanings past the mixin and the list are not known */
    /* +0x30: the second base, the warrior behaviour */
    game::roles::CWarriorBehavior &Mixin() { return *this; }
    uint8_t  byte48;                            /* +0x48 */
    uint8_t  attackCharges;                     /* +0x49: starts at InitialAttackCharges, goes down by one after each hit of state 0x22,
                                                   goes up by one each TickDelay ticks (types 0x23 to 0x25) up to AttackChargesLimit;
                                                   CWarriorBehavior_Search reads it as "has a charge" (the name is a guess from those uses) */
    uint8_t  pad4A[0x4C - 0x4A];
    uint32_t lastRechargeTick;                  /* +0x4C: the game tick of the last recharge step of attackCharges */
    ::game::tasks::CEntityTask *pendingJob;                           /* +0x50: a pending job pointer; slot 7 clears it and runs slot 10 when it is set */
    game::tasks::EntityTaskList queue;     /* +0x54: the soldier's task list */
        ::game::roles::SettlerTypeEntry *goalEntry;                         /* +0x60: the goal table entry (a pointer) read by GoalTable::Word and by the damage (byte 3) */
};

/* the hook entries of the soldier's slots whose code is in CShamanRole.cpp are declared in CShamanRole.hpp */

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CSoldierRole, byte48) == 0x48, "byte48");
static_assert(offsetof(CSoldierRole, attackCharges) == 0x49, "attackCharges");
static_assert(offsetof(CSoldierRole, lastRechargeTick) == 0x4C, "lastRechargeTick");
static_assert(offsetof(CSoldierRole, pendingJob) == 0x50, "pendingJob");
static_assert(offsetof(CSoldierRole, queue) == 0x54, "queue");
static_assert(offsetof(CSoldierRole, goalEntry) == 0x60, "goalEntry");
#pragma clang diagnostic pop
static_assert(sizeof(CSoldierRole) == 0x64, "the derived soldier roles start at 0x64");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CSoldierRole *CC_THISCALL S4R_CSoldierRole_Construct(game::roles::settlers::CSoldierRole *self);
int CC_THISCALL S4R_CSoldierRole_TypeId(game::roles::settlers::CSoldierRole *self);
int CC_THISCALL S4R_CSoldierRole_Kind(game::roles::settlers::CSoldierRole *self);
void *CC_THISCALL S4R_CSoldierRole_Load(game::roles::settlers::CSoldierRole *self, void *stream);
game::roles::settlers::CSoldierRole *CC_THISCALL S4R_CSoldierRole_ScalarDeleting(game::roles::settlers::CSoldierRole *self, unsigned flags); /* 0x45B2B0 */
void CC_THISCALL S4R_CSoldierRole_SecondarySlot4(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler); /* 0x45CF80 */
uint32_t CC_THISCALL S4R_CSoldierRole_SecondarySlot1(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler); /* 0x45CD60 */
uint32_t CC_THISCALL S4R_CSoldierRole_SecondarySlot2(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler); /* 0x45CFB0 */
void CC_THISCALL S4R_CSoldierRole_SetTargetGoal(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler, uint32_t targetId); /* 0x45CCD0 (ret 8) */
uint32_t CC_THISCALL S4R_CSoldierRole_SecondarySlot3(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode); /* 0x45CD90 */
void CC_THISCALL S4R_CSoldierRole_Dump(game::roles::settlers::CSoldierRole *self, void *stream); /* 0x45B590 */
void CC_THISCALL S4R_CSoldierRole_ConvertEventIntoGoal(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler,
                                                       game::roles::RoleEvent *event); /* 0x45C600 (slot 14) */
uint32_t CC_THISCALL S4R_CSoldierRole_Slot7(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler); /* 0x45B8C0 (slot 7) */
void CC_THISCALL S4R_CSoldierRole_DestructorBody(game::roles::settlers::CSoldierRole *self); /* 0x45B2D0 (ret 0) */
uint32_t CC_THISCALL S4R_CSoldierRole_RoleStep(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler); /* 0x45B860 (ret 4) */
bool CC_THISCALL S4R_CSoldierRole_StartGoalPath(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler, uint32_t x, uint32_t y, uint32_t mode); /* 0x45BF10 (ret 0x10) */

#endif
