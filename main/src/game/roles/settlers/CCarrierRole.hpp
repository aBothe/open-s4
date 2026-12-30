/* game/roles/settlers/CCarrierRole.hpp - the carrier settler role (RTTI CCarrierRole, vtable 0x5C6904, role id 1 = CARRIER), see s4.h.
   Carriers take the piles between places. Rebuilt: the queue step (virtual slot 9, 0x445DC0) and the logic step
   (virtual slot 10, 0x445880: the states 10 to 39, the walk, the object goals, the release and the pile search) and
   the state switch (virtual slot 7, 0x4455F0: states 6, 16 and 20 to 23).
   Also rebuilt: the goal handler (virtual slot 14, 0x445FE0: the events of types 1 to 27, see HandleEvent).
   Still the original code: the other slots (see carrier_notes.md). */
#ifndef S4R_CCARRIERROLE_HPP
#define S4R_CCARRIERROLE_HPP

#include "game/RingStepTable.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CCarrierRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CCarrierRole final : public ISettlerRole {
public:
    CCarrierRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CCarrierRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CCarrierRole::ReturnGlobal());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CCarrierRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CCarrierRole::ReregisterWalker(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CCarrierRole::MakeWalker(settler);
    } /* 5 */
    void VirtualStepTarget(game::simulation::ObjectBase *settler) override
    {
        this->CCarrierRole::RandomGoal(settler);
    } /* 6 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CCarrierRole::StateSwitch(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CCarrierRole::AdvanceFrame(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CCarrierRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CCarrierRole::LogicUpdate(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CCarrierRole::Assign(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CCarrierRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CCarrierRole::Release16(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CCarrierRole::ReturnOne());
    } /* 18 */
    void VirtualSetByKind(int kind, int value) override
    {
        this->CCarrierRole::SetWordByIndex(static_cast<uint32_t>(kind), static_cast<uint32_t>(value));
    } /* 20 */
    uint32_t VirtualGetByKind(int kind) override
    {
        return static_cast<uint32_t>(this->CCarrierRole::GetWordByIndex(static_cast<uint32_t>(kind)));
    } /* 21 */
    int VirtualReturnZero28() override
    {
        return this->CCarrierRole::ReturnByte2D();
    } /* 28 */
    uint8_t VirtualReturnFalse29(int value) override
    {
        return this->CCarrierRole::SetByte2D(static_cast<uint8_t>(value));
    } /* 29 */

    static int32_t &GlobalReturned() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::carrierRole); } /* the value ReturnGlobal returns (guess: a role id) */
    /* 0x66E5FA: the number of the search offsets minus one (read by the carrier search and by CSettlers) */
    static uint16_t &SearchCount() { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0x42u)); }
    /* 0x4450E0 (thiscall, no arguments; ret 0; returns this): the base constructor, the vtable 0x5C6904 at +0, the
       fields cleared, and the random word +0x36 (see CCarrierRole.cpp) */
    CCarrierRole *Construct();
    /* 0x445190 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The base load ISettlerRole::Load
       (0x458710) runs first; its unwind action is ISettlerRole::SetVtableOnly. Then the vtable 0x5C6904, the version (1, 2 or 3;
       another value throws the invalid-map exception) and the fields: the bytes +0x2C and +0x2D (each a 16-bit value, low byte kept),
       the words +0x14 and +0x2E; versions 2 and 3 add +0x30 and +0x32; version 3 adds +0x34 and +0x36. */
    CCarrierRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x445DC0 (thiscall, one argument: the settler; ret 4): takes the next entry of the settler's queue (+0x5C); while
       the queue has entries the logic step (slot 10) runs, else the release (slot 16 with -1). Virtual slot 9. */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x445E80 (thiscall, two arguments: the settler, the value; ret 8): the release (virtual slot 16): statistics, cell
       marks, the work place and the eco sector, then the base release. */
    uint8_t Release16(game::simulation::ObjectBase *settler, int releaseSector);

    /* 0x4455F0 (thiscall, one argument: the settler; ret 4; virtual slot 7): the state switch of the carrier. States 6, 16 and
       20 to 23 run (the step, the release step, the walk tails, the object carry); the others return. */
    void StateSwitch(game::simulation::ObjectBase *settler);

    /* 0x445880 (thiscall, one argument: the settler; ret 4): the logic step, the switch on the role's state byte +4
       (states 10 to 39; the others return). Virtual slot 10. */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x445FE0 (thiscall, two arguments: the settler, the event; ret 8; virtual slot 14): the goal handler. The event's type
       (1 to 27) selects the case through the original's jump tables; the others take the default (the logic step, unless the
       settler's flags have 0x20000000). Cases: 1 (0x4462A2), 7 and 9 (0x446020), 10 (0x44604C), 11 (0x446095), 20 to 27. */
    void HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

    /* 0x4454E0 (thiscall, one argument: the settler; ret 4; virtual slot 5): creates the settler's walker (0x5257F0 with
       type 1 and the settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with
       (-1, 0) and returns the walker. The this pointer is not read. */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x445140 (thiscall, no arguments; ret 0): virtual slot 18, returns 1 (the name is a guess from the value) */
    int32_t ReturnOne();
    /* 0x445150 (thiscall, no arguments; ret 0): virtual slot 0, returns the global at 0x6294BC (not named yet) */
    int32_t ReturnGlobal();

    /* 0x445160 (thiscall, one argument: the flags; ret 4; returns this; virtual slot 2): the scalar deleting destructor. It stores
       the ISettlerRole vtable 0x5C67A8 (the base body 0x445180), then deletes the object when bit 0 of the flags is set. */
    CCarrierRole *DeletingDestructor(uint32_t flags);

    /* 0x445450 (thiscall, one argument: the settler; ret 4; virtual slot 11): the task assignment. The settler's id goes to word +0x12,
       the bytes +0x2C and +0x2D and the words +0x2E, +0x30, +0x32, +0x20 and +0x14 are cleared, the settler is re-registered
       (0x526010), its flags lose the mask 0xFFFCDDFF (no bit is added), and the eco sector of its cell gets the settler (0x49A730
       with the settler's type and id) when that sector's player is the settler's player. The sector is not null-checked. */
    void Assign(game::simulation::ObjectBase *settler);

    /* 0x445510 (thiscall, one argument: the settler; ret 4; virtual slot 6): the random goal step. In state 17 the base step
       (0x458C10) runs first; then, with bit 3 of byte +5 set and the settler's gfxJob not 0x30 or 0x31, the counter word +0x34
       goes up, and at the word +0x36 limit it is cleared, word +0x36 gets 300 + a draw % 300, and the settler gets the goal
       GoalTable::Send(settler, static_cast<unsigned>(Race()), 0x9A + a draw % 3). In other states the settler-role virtual slot 7 runs with it. */
    void RandomGoal(game::simulation::ObjectBase *settler);

    /* 0x445800 (thiscall, one argument: the settler; ret 4; virtual slot 8): the walk advance of the settler's byte +0x24 in
       states 20 to 23 (the other states return). State 21: the byte drops by word +8 (floor 0). States 20, 22 and 23: the byte
       grows by word +8; at or above the role's byte +7 it becomes byte +7 minus 1 (0 when byte +7 is 0). */
    void AdvanceFrame(game::simulation::ObjectBase *settler);

    /* 0x4465E0 (thiscall, two arguments: the index, the value; ret 8; virtual slot 20): stores the low word of the value at word
       +0x20 (index 0), +0x2E (1), +0x14 (2), +0x30 (3) or +0x32 (4). Other indexes do nothing. */
    void SetWordByIndex(uint32_t index, uint32_t value);

    /* 0x446640 (thiscall, one argument: the index; ret 4; virtual slot 21): returns the same words as SetWordByIndex, zero-extended;
       0 for another index. */
    int32_t GetWordByIndex(uint32_t index);

    /* 0x4466B0 (thiscall, no arguments; ret 0; virtual slot 28): the byte at +0x2D (the role's flag, see CBuilderRole::AtSite), zero-extended */
    uint8_t ReturnByte2D();

    /* 0x4466A0 (thiscall, one argument: the value; ret 4; virtual slot 29): stores the low byte of the argument at +0x2D and returns true */
    uint8_t SetByte2D(uint8_t value);

    /* 0x446730 (thiscall, one argument: the value; ret 4; not virtual): the settler whose id is the carrier's word +0x12 gets
       the value as its target (ISettlerRole::SetTarget), when the id names an object of kind 1 (a settler). Nothing otherwise. */
    void SetSettlerTarget(int value);

    /* 0x4466C0 (thiscall, three arguments: the settler, sendGoal, addToSector; ret 0xC): the eco sector of the settler's cell gets
       0x49A8D0 with the settler's id, byte +0x2D is cleared, and 0x453C50 (ChangeType) runs on the settler with the old byte +0x2D
       as the new type, sendGoal and addToSector.
       The function does not test the byte itself. Callers pass (1, 0) and (1, 1). */
    void CarryOrRelease(game::simulation::ObjectBase *settler, int sendGoal, int addToSector);

    uint16_t firstTargetId;    /* +0x30: a target of the carrier (its id, tested against 0); SetWordByIndex index 3 */
    uint16_t secondTargetId;   /* +0x32: a second target of the carrier (tested against 0); SetWordByIndex index 4 */
    uint16_t randomGoalCounter;    /* +0x34: counts the random goal steps (RandomGoal); at the limit it is cleared */
    uint16_t randomGoalLimit;    /* +0x36: the random limit of 300 to 599 for randomGoalCounter; drawn by the constructor and at each reset */

    /* 0x445440 (thiscall, one argument: the walker object; ret 4; virtual slot 3): passes the argument to the cdecl
       registration of CWalking (0x526010, Reregister) and returns nothing. */
    void ReregisterWalker(void *walker);

    /* 0x445320 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base dump 0x458920 (ISettlerRole,
       not rebuilt, called by address) runs first; then ' ' 3 ' ', ' ' the byte +0x2C (int) ' ', ' ' the byte +0x2D (int) ' ' and
       ' ' the words +0x14, +0x2E, +0x30, +0x32, +0x34 and +0x36 (16 bits) ' ' each. */
    void Dump(io::stream::TextWriter &stream);
    /* 0x445DF0 (thiscall, one argument: the settler; ret 4): the walk back to the previous position (see CCarrierRole.cpp) */
    void ReturnToPrevPos(game::simulation::ObjectBase *settler);

private:
    void WalkStep(game::simulation::ObjectBase *settler);      /* states 10 and 37 */
    void WordTargetStep(game::simulation::ObjectBase *settler, int half);   /* 0x445735: the tail of states 20 and 22 */
    void PileSearch(game::simulation::ObjectBase *settler);    /* state 39 */
    void Release(game::simulation::ObjectBase *settler);       /* the release (slot 16 with -1) */

};

}
}
}

/* the hook entries (thiscall, one argument) */
/* QueueStep and LogicUpdate: */
void CC_THISCALL S4R_CCarrierRole_QueueStep(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CCarrierRole_LogicUpdate(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CCarrierRole_HandleEvent(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev); /* 0x445FE0, ret 8 */
void CC_THISCALL S4R_CCarrierRole_ReturnToPrevPos(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler); /* 0x445DF0, ret 4 */
void CC_THISCALL S4R_CCarrierRole_StateSwitch(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler); /* 0x4455F0, ret 4 */
void *CC_THISCALL S4R_CCarrierRole_MakeWalker(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler); /* 0x4454E0, ret 4 */
int32_t CC_THISCALL S4R_CCarrierRole_ReturnOne(game::roles::settlers::CCarrierRole *self);
int32_t CC_THISCALL S4R_CCarrierRole_ReturnGlobal(game::roles::settlers::CCarrierRole *self);
int32_t CC_THISCALL S4R_CCarrierRole_ReturnByte2D(game::roles::settlers::CCarrierRole *self);
int32_t CC_THISCALL S4R_CCarrierRole_SetByte2D(game::roles::settlers::CCarrierRole *self, int32_t value);
void CC_THISCALL S4R_CCarrierRole_SetSettlerTarget(game::roles::settlers::CCarrierRole *self, int value); /* 0x446730 */
void CC_THISCALL S4R_CCarrierRole_CarryOrRelease(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler, int sendGoal, int addToSector); /* 0x4466C0, ret 0xC */
void CC_THISCALL S4R_CCarrierRole_Release16(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler, int releaseSector);
game::roles::settlers::CCarrierRole *CC_THISCALL S4R_CCarrierRole_Construct(game::roles::settlers::CCarrierRole *self);
game::roles::settlers::CCarrierRole *CC_THISCALL S4R_CCarrierRole_ConstructForLoad(game::roles::settlers::CCarrierRole *self, void *stream); /* 0x445190, ret 4 */

static_assert(offsetof(game::roles::settlers::CCarrierRole, firstTargetId) == 0x30, "firstTargetId");
static_assert(offsetof(game::roles::settlers::CCarrierRole, secondTargetId) == 0x32, "secondTargetId");
static_assert(offsetof(game::roles::settlers::CCarrierRole, randomGoalCounter) == 0x34, "randomGoalCounter");
static_assert(offsetof(game::roles::settlers::CCarrierRole, randomGoalLimit) == 0x36, "randomGoalLimit");

void CC_THISCALL S4R_CCarrierRole_ReregisterWalker(game::roles::settlers::CCarrierRole *self, void *walker); /* 0x445440 */
game::roles::settlers::CCarrierRole *CC_THISCALL S4R_CCarrierRole_DeletingDestructor(game::roles::settlers::CCarrierRole *self, uint32_t flags); /* 0x445160 */
void CC_THISCALL S4R_CCarrierRole_Assign(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler); /* 0x445450, ret 4 */
void CC_THISCALL S4R_CCarrierRole_RandomGoal(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler); /* 0x445510, ret 4 */
void CC_THISCALL S4R_CCarrierRole_AdvanceFrame(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler); /* 0x445800, ret 4 */
void CC_THISCALL S4R_CCarrierRole_SetWordByIndex(game::roles::settlers::CCarrierRole *self, uint32_t index, uint32_t value); /* 0x4465E0, ret 8 */
int32_t CC_THISCALL S4R_CCarrierRole_GetWordByIndex(game::roles::settlers::CCarrierRole *self, uint32_t index); /* 0x446640, ret 4 */
void CC_THISCALL S4R_CCarrierRole_Dump(game::roles::settlers::CCarrierRole *self, void *stream); /* 0x445320, ret 4 */

#endif
