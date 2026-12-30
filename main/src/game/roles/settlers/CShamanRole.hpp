/* game/roles/settlers/CShamanRole.hpp - the shaman's settler role (RTTI CShamanRole). The object is 0x74 bytes (the factory at
   0x4561E4 pushes 0x74). Its primary vtable is 0x5C93A8 (stored at +0x00 by the constructor); the second base sub-object
   at +0x30 has the vtable 0x5C9390 (RTTI offset 48). The second base's functions are shared with CSaboteurRole and
   CSoldierRole and are not rebuilt here. The fields of the second base (+0x34..+0x4F) are not known.
   Rebuilt: the constructor 0x459AF0, the stream constructor 0x459B80, the body of the destructor 0x459B60, the scalar
   deleting destructor 0x459B40 and the slots 0 and 18 (TypeId, Kind), 1 (Dump), 5 (CreateWalk), 11 (BeginWalk), 16 (Release) and
   22 (SecondaryBase), the second base's slot 3 (0x45A050, SecondarySlot3), the goal check 0x459ED0 (CheckFlyingGoal, the nested helper of slot 7), 6 (StepTarget, 0x458C10), 15 (StepSectorOfSettler, 0x4597F0), 10 (TakeJob, 0x45C1E0), 9 (AdvanceJob, 0x45C550), 3 (SetGoalEntry, 0x45B710) and 8 (UpdateJob, 0x45BE40) and 27 (RankSelectionMark, 0x45D060). The other own slots are still the original code (see CShamanRole.cpp). */
#ifndef S4R_CSHAMANROLE_HPP
#define S4R_CSHAMANROLE_HPP

#include "game/ai/config/CAIConfigInt.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/SelectionMark.hpp"
#include "msvc6.h"
#include "game/roles/SettlerRoleId.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"

/* CShamanRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CShamanRole final : public CSoldierRole {
public:
    CShamanRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CShamanRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CShamanRole::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CShamanRole::Dump(stream);
    } /* 1 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CShamanRole::GoalStep(settler);
    } /* 7 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CShamanRole::GoalEvent(settler, static_cast<int *>(event));
    } /* 14 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CShamanRole::Kind());
    } /* 18 */

    /* the behaviour's slot (the mode is not used) */
    uint32_t VirtualSlot3(game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t) override
    {
        return this->CShamanRole::SecondarySlot3(settler, targetId);
    }

    static int32_t &SecondaryStateStep() { return ::game::ai::config::CAIConfigInt::DTManaCostEnslaveVar().m_value; } /* the amount subtracted from goalState in SecondarySlot3 (guess) */
    static int &GoalStepA() { return ::game::ai::config::CAIConfigInt::DTManaCostRotVar().m_value; } /* subtracted from the goal state for the tag 2 (meaning not known) */
    static int &GoalStepB() { return ::game::ai::config::CAIConfigInt::DTManaCostTeleportVar().m_value; } /* subtracted from the goal state for the tag 7 (meaning not known) */
    static int &InitValue6C() { return ::game::ai::config::CAIConfigInt::DTShamanManaPoolVar().m_value; } /* copied to +0x6C by the constructor; meaning not known */
    static void *Manager(); /* the manager of the goal positions (vtable slot 3) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::shamanRole; } /* the role's type id (slot 0) */
    /* 0x459AF0 (thiscall, no arguments; ret 0; returns this): the constructor. It calls the original 0x45B200 (the base
       part), stores both vtables (0x5C93A8 at +0x00, 0x5C9390 at +0x30) and sets +0x64, +0x68, +0x70 to 0 and +0x6C to
       the global at 0x731DD8 */
    CShamanRole *Construct();

    /* 0x459B80 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. Calls the soldier's loader
       0x45B350 (through its original address, the hook takes it over), stores both vtables (0x5C93A8 at +0x00, 0x5C9390 at
       +0x30), then reads the version (unsigned): 1 reads nothing more; 2 reads +0x64 (unsigned), +0x6C and +0x70 (ints);
       3 reads the same and then +0x68 (unsigned); any other version throws the settler exception */
    CShamanRole &Load(io::stream::TextReader &stream);

    /* 0x459B60 (thiscall; ret 0): the destructor body. Stores both vtables, then the original base destructor 0x45B2D0
       runs (the original jumps to it) */
    void DestructorBody();

    /* 0x459B40 (slot 2, thiscall, one argument: the flags; ret 4): the scalar deleting destructor. The destructor body runs,
       then the object is freed when bit 0 of the flags is set. Returns this */
    CShamanRole *ScalarDelete(unsigned flags);

    /* 0x459C60 (slot 1, thiscall, one argument: the stream; ret 4): the debug dump. Calls the base dump 0x45B590 (original),
       then writes the tag 3 and the fields +0x64 (unsigned), +0x6C, +0x70 (ints) and +0x68 (unsigned), each between spaces */
    void Dump(io::stream::TextWriter &stream);

    /* 0x459D10 (slot 7, thiscall, one argument: the settler; ret 4): the goal step (a state switch over the goal fields
       +0x50, +0x6C, +0x70 and the goal flying entity). See CShamanRole.cpp */
    void GoalStep(game::simulation::ObjectBase *settler);

    /* 0x459FC0 (slot 14, thiscall, two arguments: the object and the event; ret 8): the goal event (the event's type at
       +4, its data at +0xC). See CShamanRole.cpp */
    void GoalEvent(void *object, int *event);
    /* 0x459ED0 (thiscall, one argument: the settler; ret 4; returns 0, 1 or 2): checks the goal flying entity (the
       manakopter the shaman follows) and clears the goal when it is gone. Called by the goal code (slot 7, 0x459D10, not
       rebuilt yet). See CShamanRole.cpp for the meaning of the return values */
    int CheckFlyingGoal(game::simulation::ObjectBase *settler);

    /* 0x459B30 (slot 0, thiscall; ret 0): the role's type id (the global at 0x62BEC4) */
    int TypeId();

    /* 0x459B20 (slot 18, thiscall; ret 0): the shaman's kind number (0x10) */
    game::roles::SettlerRoleId Kind();

    /* 0x45A050 (slot 3 of the second base's vtable 0x5C9390; on the sub-object this + 0x30; three arguments: the settler, the target
       id, one unused; ret 0xC; returns eax). Runs on the primary object here (the thunk passes it). The sub-object's fields are
       the primary's: its goalState (+0x6C, the behaviour's +0x3C), pendingJob (+0x50, the goal record), goalEntry (+0x60), goalFlyingId (+0x64). See the .cpp
       for the steps and the value returned. */
    uint32_t SecondarySlot3(game::simulation::ObjectBase *settler, uint32_t targetId);

    /* The goal flying entity (a manakopter, the only flying object the shaman follows; the user's hypothesis, supported by
       0x459ED0 which looks the entity up with FlyingEntityOfId): its id, its serial and the state (-1 when none). */
    int32_t  goalFlyingId;    /* +0x64: the id of the goal flying entity (0 when none); set to 0 by the constructor */
    int32_t  goalFlyingSerial;/* +0x68: the serial the goal entity had when it was chosen; set to 0 by the constructor */
    int32_t  goalState;       /* +0x6C: -1 when no goal; set to the global at 0x731DD8 by the constructor */
    game::map::MapPosition pos;     /* +0x70: the goal position (game/MapPosition.hpp); set to 0 by the constructor. Hides ISettlerRole::pos (+0x18) inside this class */
};

static_assert(sizeof(CShamanRole) == 0x74, "the shaman object is 0x74 bytes");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CShamanRole *CC_THISCALL S4R_CShamanRole_Ctor(game::roles::settlers::CShamanRole *self);
void CC_THISCALL S4R_CShamanRole_DestructorBody(game::roles::settlers::CShamanRole *self);
game::roles::settlers::CShamanRole *CC_THISCALL S4R_CShamanRole_ScalarDelete(game::roles::settlers::CShamanRole *self, unsigned flags);
int CC_THISCALL S4R_CShamanRole_TypeId(game::roles::settlers::CShamanRole *self);
int CC_THISCALL S4R_CShamanRole_Kind(game::roles::settlers::CShamanRole *self);
game::movement::CWalking *CC_THISCALL S4R_CShamanRole_CreateWalk(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CShamanRole_BeginWalk(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler);
uint8_t CC_THISCALL S4R_CShamanRole_Release(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler, int value);
void *CC_THISCALL S4R_CShamanRole_SecondaryBase(game::roles::settlers::CSoldierRole *self);
void *CC_THISCALL S4R_CShamanRole_Load(game::roles::settlers::CShamanRole *self, void *stream);
void CC_THISCALL S4R_CShamanRole_Dump(game::roles::settlers::CShamanRole *self, void *stream);
int CC_THISCALL S4R_CShamanRole_CheckFlyingGoal(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CShamanRole_GoalStep(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CShamanRole_GoalEvent(game::roles::settlers::CShamanRole *self, void *object, int *event);
int CC_STDCALL S4R_CShamanRole_RankSelectionMark(game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CShamanRole_UpdateJob(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CShamanRole_SetGoalEntry(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler);
uint8_t CC_THISCALL S4R_CShamanRole_StepSectorOfSettler(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CShamanRole_StepTarget(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CShamanRole_TakeJob(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CShamanRole_AdvanceJob(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler);
uint32_t CC_THISCALL S4R_CShamanRole_SecondarySlot3(void *sub, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t unused); /* 0x45A050 (sub = this + 0x30) */

#endif
