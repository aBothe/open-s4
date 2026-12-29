/* game/roles/settlers/CSlaveRole.hpp - the slave's settler role (RTTI CSlaveRole, vtable 0x5C9504), see s4.h.
   The object is 0x38 bytes (the factory at 0x4561B0 pushes 0x38): the 0x30 bytes of ISettlerRole, then two dwords.
   Rebuilt: the constructor 0x45A270, the stream constructor 0x45A2F0, the scalar deleting destructor 0x45A2C0 and the
   slots 0 and 18 (TypeId, Kind), 1 (Dump), 3 (CleanWalk), 5 (CreateWalk), 7 (StateSwitch), 8 (CounterStep),
   9 (ReleaseStep), 10 (LogicStep), 11 (Reset), 14 (EventSwitch), 15 (Slot15), 16 (Release) and 19 (IsFree), and the
   helper 0x45B090 (ReleaseCellFlag), the helper 0x45B060 (ReserveCell) and slot 33 (SpiralStep). */
#ifndef S4R_CSLAVEROLE_HPP
#define S4R_CSLAVEROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "WrapperTrace.hpp"

/* CSlaveRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CSlaveRole final : public ISettlerRole {
public:
    CSlaveRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CSlaveRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CSlaveRole::TypeId());
    } /* 0 */
    void VirtualDump(msvc6::OStream &stream) override
    {
        this->CSlaveRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CSlaveRole::CleanWalk(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CSlaveRole::CreateWalk(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CSlaveRole::StateSwitch(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CSlaveRole::CounterStep(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CSlaveRole::ReleaseStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CSlaveRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CSlaveRole::Reset(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CSlaveRole::EventSwitch(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualStepSector(game::simulation::ObjectBase *settler) override
    {
        return static_cast<uint8_t>(this->CSlaveRole::Slot15(static_cast<int>(reinterpret_cast<uintptr_t>(settler))));
    } /* 15 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CSlaveRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CSlaveRole::Kind());
    } /* 18 */
    uint32_t VirtualIsIdle() override
    {
        return static_cast<uint32_t>(this->CSlaveRole::IsFree());
    } /* 19 */
    virtual bool VirtualSlot33(game::simulation::ObjectBase *center)
    {
        return this->CSlaveRole::SpiralStep(center);
    } /* 33 */

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::slaveRole; } /* the role's type id (slot 0) */
    /* the static task list at 0x731DE8 that a released settler takes over (SetTaskList): it holds one record, put there
       when the list is empty (the name is a guess) */
    static game::tasks::EntityTaskList &ReleaseList() { alignas(4) static uint8_t storage[sizeof(game::tasks::EntityTaskList)]; return *reinterpret_cast<game::tasks::EntityTaskList *>(storage); }

    /* 0x45A270 (thiscall, no arguments; ret 0; returns this): the constructor. It calls the ISettlerRole constructor
       0x4586C0, stores the vtable and sets the two dwords (-1 at +0x2C, -1 at +0x30, 0 at +0x34) */
    CSlaveRole *Construct();

    /* 0x45A2F0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. ISettlerRole::Load (0x458710)
       first, then the vtable 0x5C9504 at +0x00; the version (unsigned) must be 1, else the settler exception; then the ints
       +0x2C, +0x30 and +0x34 from the stream */
    CSlaveRole &Load(msvc6::IStream &stream);

    /* 0x45A390 (slot 1, thiscall, one argument: the stream; ret 4): the debug dump. The base dump 0x458920 runs first,
       then the fields are written, each set off by a space: the constant 1 (the version the loader reads), the dword
       +0x2C, the int +0x30 and the int +0x34 */
    void Dump(msvc6::OStream &stream);

    /* 0x45A4A0 (slot 7, thiscall, one argument: the target object; ret 4): the state switch on the role's state (+0x04).
       State 2: when slot 33 of this role accepts the target, the target's +0x5C takes the dword behind its +0x58 record
       and slot 10 runs; else the target's task is set to 0x1F (the manager 0x470C70). State 6: the target's byte +0x45
       is cleared and slot 4 runs. State 16: the original 0x45B090 runs, then slot 33 decides: accepted, +0x5C takes the
       dword it points to and slot 9 runs; else slot 9 runs and the target's task is set to 1. Other states do nothing. */
    void StateSwitch(game::simulation::ObjectBase *target);

    /* 0x45A570 (slot 8, thiscall, one argument: the settler; ret 4): a jump table on the role's state (+0x04), states 13..22.
       States 13 and 16: the settler's byte +0x24 becomes (word +8 of the role + the byte +0x24) modulo the role's byte +7.
       State 21: the byte +0x24 minus the low byte of the role's word +8. State 22: the byte +0x24 plus the low byte of
       word +8; when the sum reaches the role's byte +7 it becomes 0. Other states do nothing. */
    void CounterStep(game::simulation::ObjectBase *settler);

    /* 0x45A840 (slot 9, thiscall, one argument: the settler; ret 4): the release step on the settler's +0x5C cursor. The
       dword that +0x5C points to replaces +0x5C. When the new +0x5C is the pointer at the record +0x58 (+4), +0x5C becomes
       the dword that pointer points to (or 0 without a record). Then slot 10 runs. */
    void ReleaseStep(game::simulation::ObjectBase *settler);

    /* 0x45A600 (slot 10, thiscall, one argument: the settler; ret 4): the logic step. SetCursor with the settler's +0x5C
       cursor plus 8, then the role's state (+0x04) selects the step: 7 and 33 walk (the position moves by the role's
       short +0x0E and +0x10), 14 walks back to the previous position, 16 and 17 set the settler's task, 24 releases the
       target (ReleaseTarget), 28 sends the goal (GoalTable::SendIndexed with index 2). Other states trace "unknown task" */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* the state 24 part of LogicStep (0x45A729, inline in slot 10): a target id of 0 releases the settler; else the walk
       fields are cleared, the settler leaves its task, and the target's kind decides (building, flying entity, or nothing).
       Calls the original 0x470230 for a flying entity (SEH, not rebuilt yet) */
    void ReleaseTarget(game::simulation::ObjectBase *settler);

    /* the end of a walk (states 7, 33 and 14): state becomes 6, the settler's byte +0x46 becomes 5, slot 4 runs */
    void FinishWalk(game::simulation::ObjectBase *settler);

    /* 0x45A2C0 (slot 2, thiscall, one argument: the flags; ret 4): the scalar deleting destructor. The base destructor
       0x45A2E0 (ISettlerRole's, vtable 0x5C67A8) runs, then the object is freed when bit 0 of the flags is set */
    CSlaveRole *ScalarDelete(unsigned flags);

    /* 0x45A2B0 (slot 0, thiscall; ret 0): the role's type id (the global at 0x62BF14) */
    int TypeId();

    /* 0x45A2A0 (slot 18, thiscall; ret 0): the slave's kind number (0x11) */
    game::roles::SettlerRoleId Kind();

    /* 0x45A420 (slot 3, thiscall, one argument: the settler; ret 4): the walk's cleanup (0x526010) on the settler */
    void CleanWalk(game::simulation::ObjectBase *settler);

    /* 0x45A470 (slot 5, thiscall, one argument: the settler; ret 4; returns the walk): a walk of type 0 for the settler's
       kind (byte +0x20 >> 4), started with (-1, 0) through the walk's virtual slot 2 */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x45A430 (slot 11, thiscall, one argument: the settler; ret 4): the walk's cleanup on the settler (CleanWalk), then
       the dwords at +0x2C, +0x30 and +0x34 are reset to -1, -1 and 0 */
    void Reset(game::simulation::ObjectBase *settler);

    /* 0x45B050 (slot 15, thiscall, one argument; ret 4): always false (its use is not known) */
    uint8_t Slot15(int unused);

    /* 0x45AD90 (slot 19, thiscall; ret 0): 1 when the role has no target object (+0x20 is 0) and the state is not 0x1B,
       otherwise 0 */
    int IsFree();

    /* 0x45AFA0 (slot 16, thiscall, two arguments: the settler, the value; ret 8): the release. Calls the original 0x45B090,
       then, when a target object exists (+0x20), traces it and calls the object's slot 16 with the settler's id. Returns 0 */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x45A890 (slot 14, thiscall, two arguments: the settler, the event; ret 8): the event switch on the event's type (+0x04):
       1 an object goal, 2 a second object goal (kept as the original: no null check), 3 a goal with the flags as target,
       5 the gather, 9 the target dies (the release record, then the settler's goal or the goal finder), 25 the call report,
       28 a flying entity. Other types set the settler's flag 0x80000000 */
    void EventSwitch(game::simulation::ObjectBase *settler, game::roles::RoleEvent *event);

    /* 0x45B090 (thiscall, no arguments; ret 0): clears the cell flag bit 0x20 of the cell at the role's (x +0x2C, y +0x30)
       and sets both to -1; does nothing when x is negative. Called by Release, StateSwitch and EventSwitch */
    void ReleaseCellFlag();

    /* 0x45B060 (thiscall, two arguments: x, y; ret 8): reserves the cell (x, y): +0x2C = x, +0x30 = y, cell flag 0x20 set */
    void ReserveCell(int x, int y);

    /* 0x45ADB0 (slot 33, thiscall, one argument: the centre object; ret 4; returns bool): the spiral search for the target
       building's site (see CSlaveRole.cpp). True when a cell was reserved and the centre became the position target */
    __attribute__((noinline)) bool SpiralStep(game::simulation::ObjectBase *center);
    /* virtual slot 33 (CSlaveRole::SpiralStep; thiscall, one argument: the settler; ret 4; returns the byte of the answer).
       Named Call<Name> because SpiralStep is the rebuilt body of this slot. Not overridden in the vtables of the slave role. */
    uint8_t CallSpiralStep(game::simulation::ObjectBase *settler)
    {
        S4R_COUNT_WRAPPER(CSlaveRole_SpiralStep);
        if (S4R_WRAPPER_VIRTUAL(CSlaveRole_SpiralStep))
            return reinterpret_cast<uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *)>(VFUNC(this, 33))(this, settler);
        return SpiralStep(settler);
    }

    /* the two dwords after the settler role's 0x30 bytes (the constructor and Reset set them) */
    int32_t reservedCellY;    /* +0x30: the y of the cell reserved by ReserveCell (-1 when none); ReleaseCellFlag clears it */
    int32_t spiralCursor;    /* +0x34: the cursor of the building-site spiral (SpiralStep); 0 after the constructor and Reset */

    /* +0x2C: the dword the constructor and Reset write (-1); the base role's byte2C is its low byte */
    int32_t &Dword2C();
};

static_assert(sizeof(CSlaveRole) == 0x38, "the slave object is 0x38 bytes");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CSlaveRole *CC_THISCALL S4R_CSlaveRole_Ctor(game::roles::settlers::CSlaveRole *self);
game::roles::settlers::CSlaveRole *CC_THISCALL S4R_CSlaveRole_ScalarDelete(game::roles::settlers::CSlaveRole *self, unsigned flags);
int CC_THISCALL S4R_CSlaveRole_TypeId(game::roles::settlers::CSlaveRole *self);
int CC_THISCALL S4R_CSlaveRole_Kind(game::roles::settlers::CSlaveRole *self);
void CC_THISCALL S4R_CSlaveRole_CleanWalk(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler);
game::movement::CWalking *CC_THISCALL S4R_CSlaveRole_CreateWalk(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CSlaveRole_Reset(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler);
uint8_t CC_THISCALL S4R_CSlaveRole_Slot15(game::roles::settlers::CSlaveRole *self, int unused);
int CC_THISCALL S4R_CSlaveRole_IsFree(game::roles::settlers::CSlaveRole *self);
uint8_t CC_THISCALL S4R_CSlaveRole_Release(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler, int value);
void *CC_THISCALL S4R_CSlaveRole_Load(game::roles::settlers::CSlaveRole *self, void *stream);
void CC_THISCALL S4R_CSlaveRole_Dump(game::roles::settlers::CSlaveRole *self, void *stream);
void CC_THISCALL S4R_CSlaveRole_StateSwitch(game::roles::settlers::CSlaveRole *self, void *target);
void CC_THISCALL S4R_CSlaveRole_CounterStep(game::roles::settlers::CSlaveRole *self, void *settler);
void CC_THISCALL S4R_CSlaveRole_ReleaseStep(game::roles::settlers::CSlaveRole *self, void *settler);
void CC_THISCALL S4R_CSlaveRole_LogicStep(game::roles::settlers::CSlaveRole *self, void *settler);
void CC_THISCALL S4R_CSlaveRole_EventSwitch(game::roles::settlers::CSlaveRole *self, void *settler, void *event);
void CC_THISCALL S4R_CSlaveRole_ReleaseCellFlag(game::roles::settlers::CSlaveRole *self);
bool CC_THISCALL S4R_CSlaveRole_SpiralStep(game::roles::settlers::CSlaveRole *self, void *center);
void CC_THISCALL S4R_CSlaveRole_ReserveCell(game::roles::settlers::CSlaveRole *self, int x, int y);
void CC_CDECL S4R_CSlaveRole_ClearReleaseList(void); /* 0x45A210 (no arguments; ret 0): ReleaseList().Clear() */

#endif
