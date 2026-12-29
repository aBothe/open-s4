/* game/ai/taskforce/CAITaskForceEx.hpp - CAITaskForceEx (was vtable 0x5F6988): the task force with a position and three targets.
   Its vtable (the original's 12 slots) is the base's with: slot 0 and 1 the fields load and save (0x515B70, 0x515BD0), slot 8 the
   base's Assign (not overridden), slot 10 the sub-state step RunSubState (0x516260) and slot 11 SetCurrent (0x516130).
   The derived task forces (Derived, DarkGardeners, Manakopters, Shamans, WarMachines, WarShips, Squad) derive from it.
   Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEEX_HPP
#define S4R_CAITASKFORCEEX_HPP

#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

class CAITaskForceEx : public CAITaskForce {
public:
    int32_t position50;              /* +0x50: the current position, packed (x in the low word, y in the high word); SetCurrent stores it */
    int32_t target[3];               /* +0x54..+0x5C: the queued targets, packed; -1 when empty (ClearTargets, PopTarget) */

    CAITaskForceEx() {}

    /* slot 0 (0x515B70, stdcall in the original: the object, the stream; ret 8): the base load, then the fields (tags 0xA59E0200..0202) */
    void Load(io::stream::CMemStream &stream) override;
    /* slot 1 (0x515BD0, ret 8): the base save, then the fields */
    void Save(io::stream::CMemStream &stream) override;
    /* slot 10 (0x516260): the sub-state step; the subclasses that use it run RunSubState */
    void StepState() override;
    /* 0x515C60 (thiscall, plain ret; returns a bool): the path scan: slot 11 with -1, then the route (see the .cpp) */
    bool ScanPath();
    /* 0x516130 (slot 11, thiscall, one argument, ret 4; returns true): the current position is set, then the targets are cleared */
    virtual bool SetCurrent(int32_t value);
    /* 0x515C30 (thiscall, no arguments, plain ret): the three targets become -1 */
    void ClearTargets();
    /* 0x517720 (thiscall, one stack argument, ret 4): posts the first member at the target with the flag */
    void PostFlagAtTarget(uint32_t flag);
    /* 0x517750 (thiscall, one stack argument, ret 4): the route to a target object (id), or -1 */
    int32_t RouteToTarget(int32_t targetId);
    /* 0x5177A0 (thiscall, no arguments, plain ret): the table-B value of the first child's cell; 0 without a child */
    uint32_t HeadCell();
    /* 0x5177D0 (thiscall, no arguments, plain ret): a route to the target when the first child's cell differs from the position's */
    void SubStep();
    /* 0x515FD0 (thiscall, plain ret; returns a bool): the target resolve */
    bool ResolveTarget();
    /* 0x515C40 (thiscall, ret 0): pops the first target: the targets move up and the last one becomes -1 */
    void PopTarget();
    /* 0x516080 (thiscall, no arguments, ret 0; bool): the route of the child list to the goal (see the .cpp) */
    bool Route();
    /* 0x517A20 (thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): the kind assignment */
    bool AssignKind(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x517C10 (thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): the kind table assignment */
    bool AssignKindTable(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x516260 (thiscall, no arguments, ret 0): the sub-state switch of the squad-like task forces (the body is the squad's) */
    void RunSubState();
    /* 0x5179D0 (thiscall, no arguments, ret 0): the tick: when subState is not 2, RunSubState and return; else the route (0x516080),
       0x516150 with 1, SetState(6) and stateCountdown = 0xFA unless the state is already 6 (see the .cpp) */
    void Tick();
    /* 0x508960 (cdecl, one argument, ret 0; returns eax): the value of a member id, from its entity's kind */
    static uint32_t MemberValue(uint32_t memberId);
    /* 0x515F40 (thiscall, no arguments, ret 0; returns al): whether the first member stands in the target sector */
    bool InTargetSector();
    /* 0x515DA0 (thiscall, no arguments, ret 0; returns al): the partner test of the sub-state */
    bool PartnerTest();
    /* 0x516250 (thiscall, no arguments; ret 0): the flag of the state, from the list index (see the .cpp) */
    void CallNotSixFlag();
    /* 0x516150 (thiscall, one stack argument, ret 4): posts the members at their places with the flag */
    void PostMemberPlacements(uint32_t flag);
};

static_assert(sizeof(CAITaskForceEx) == 0x60, "CAITaskForceEx size");
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CAITaskForceEx, position50) == 0x50, "CAITaskForceEx::position50");
static_assert(offsetof(CAITaskForceEx, target) == 0x54, "CAITaskForceEx::target");
#pragma clang diagnostic pop

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceEx.cpp, CAITaskForceEx_*.cpp; thiscall unless noted) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceEx_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x50CB70 (slot 2, ret 4) */
void CC_THISCALL S4R_CAITaskForceEx_PopTarget(game::ai::taskforce::CAITaskForceEx *self); /* 0x515C40 (ret 0) */
bool CC_THISCALL S4R_CAITaskForceEx_Route_516080(game::ai::taskforce::CAITaskForceEx *self); /* 0x516080 (ret 0; bool) */
void CC_THISCALL S4R_CAITaskForceEx_SetVtableAndDtorBody(game::ai::taskforce::CAITaskForceEx *self); /* 0x50CB60 and 0x50CB90 (ret 0) */
void CC_STDCALL S4R_TaskForceFields_Load(game::ai::taskforce::CAITaskForceEx *self, io::stream::CMemStream &stream);   /* 0x515B70 (slot 0, ret 8) */
void CC_STDCALL S4R_TaskForceFields_Save(game::ai::taskforce::CAITaskForceEx *self, io::stream::CMemStream &stream);   /* 0x515BD0 (slot 1, ret 8) */
void CC_THISCALL S4R_CAITaskForceDerived_ClearTargets_515C30(game::ai::taskforce::CAITaskForceEx *self); /* 0x515C30 (ret 0) */
void CC_THISCALL S4R_CAITaskForceDerived_PostFlagAtTarget_517720(game::ai::taskforce::CAITaskForceEx *self, uint32_t flag); /* 0x517720 (ret 4) */
uint32_t CC_THISCALL S4R_CAITaskForceDerived_HeadCell_5177A0(game::ai::taskforce::CAITaskForceEx *self); /* 0x5177A0 (ret 0) */
void CC_THISCALL S4R_CAITaskForceDerived_SubStep_5177D0(game::ai::taskforce::CAITaskForceEx *self); /* 0x5177D0 (ret 0) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_Route_517750(game::ai::taskforce::CAITaskForceEx *self, int32_t targetId); /* 0x517750 (ret 4) */
bool CC_THISCALL S4R_CAITaskForceDerived_ResolveTarget_515FD0(game::ai::taskforce::CAITaskForceEx *self); /* 0x515FD0 (ret 0) */
bool CC_THISCALL S4R_CAITaskForceDerived_SetCurrent_516130(game::ai::taskforce::CAITaskForceEx *self, int32_t value); /* 0x516130 (slot 11, ret 4) */
bool CC_THISCALL S4R_CAITaskForceDerived_ScanPath_515C60(game::ai::taskforce::CAITaskForceEx *self); /* 0x515C60 (ret 0) */
uint8_t CC_THISCALL S4R_CAITaskForce_AssignKind_517A20(game::ai::taskforce::CAITaskForceEx *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x517A20 (ret 0xC) */
uint8_t CC_THISCALL S4R_CAITaskForce_AssignKindTable_517C10(game::ai::taskforce::CAITaskForceEx *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x517C10 (ret 0xC) */

#endif
