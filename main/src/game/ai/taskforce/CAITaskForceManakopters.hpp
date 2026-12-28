/* game/ai/taskforce/CAITaskForceManakopters.hpp - CAITaskForceManakopters (vtable 0x5F7638): the manakopter task force, derived
   from CAITaskForce. Its vtable slot 8 (0x517E20, AssignKindManakopters) overrides the base's slot 8 (0x50CB00); slot 10
   (0x517D60, StepState) is its own; slot 11 is the shared SetCurrent (0x516130). It does not derive from CAITaskForceDerived:
   its slot 10 is not 0x516DD0. The members of the child list are flying entities by id (see FlyingEntityOfId, 0x46F3D0).
   Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEMANAKOPTERS_HPP
#define S4R_CAITASKFORCEMANAKOPTERS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceManakopters ((const void *)EXE_ADDRESS(0x005F7638))

class CAITaskForceManakopters : public CAITaskForceEx {
public:
    /* 0x517E20 (vtable slot 8, thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): the same prologue as
       AssignKind (0x517A20): SetObjectFlags, slot 11 with -1, subState and resumeSubState cleared, SetState(1), stateCountdown cleared. Then the kind
       (0..12, else false) selects: 0 returns true; 1 SetFlag2000, slot 11 with id, subState 0x6D, resumeSubState 0, SetState(8), true;
       11 subState 0x6E, resumeSubState 0, SetState(1), true; 12 subState 0x6E, resumeSubState 0, SetState(0xA), true. */
    uint8_t AssignKindManakopters(uint32_t kind, uint32_t id, uint32_t bits);

    /* 0x517D60 (vtable slot 10, thiscall, no arguments, ret 0): stateCountdown = 8, then subState selects a step. 0x67: the first member's
       flying entity is checked (0x508780); when it is not ready, subState and resumeSubState are 0 and SetState(1). 0x6D: when objectId is
       positive, every member is sent to the position position50 (0x508750), and subState becomes 0x67. 0x6E: every member's
       flying entity unloads its passengers (0x508730), and subState becomes 0. Any other subState does nothing. */
    void StepState();

    /* 0x508730 (cdecl, one argument: the id; ret 0): the flying entity of the id (FlyingEntityOfId) unloads its passengers. */
    static void UnloadPassengersOf(uint32_t id);
    /* 0x508750 (cdecl, three arguments (id, x, y); ret 0): the flying entity of the id is sent to the position (SetTarget, 0x46EC00). */
    static void SetTargetOf(uint32_t id, int32_t x, int32_t y);
    /* 0x508780 (cdecl, one argument: the id; ret 0; returns a bool): the flying entity of the id exists and its flags have bit 0x0001. */
    static bool IsReadyOf(uint32_t id);

    /* slot 2 (thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. It stores the CAITaskForceEx
       vtable, runs the base body (CAITaskForce::DtorBody) and frees the object when bit 0 of the flags is set. */
    CAITaskForce *ScalarDtor(uint32_t flags);
};

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceManakopters.cpp) */
uint8_t CC_THISCALL S4R_CAITaskForceManakopters_AssignKind_517E20(game::ai::taskforce::CAITaskForceManakopters *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x517E20 (thiscall, ret 0xC) */
void CC_THISCALL S4R_CAITaskForceManakopters_StepState_517D60(game::ai::taskforce::CAITaskForceManakopters *self);                                          /* 0x517D60 (thiscall, ret 0) */
void CC_CDECL S4R_CAITaskForceManakopters_UnloadPassengersOf_508730(uint32_t id);                                                                            /* 0x508730 (cdecl, ret 0) */
void CC_CDECL S4R_CAITaskForceManakopters_SetTargetOf_508750(uint32_t id, int32_t x, int32_t y);                                                             /* 0x508750 (cdecl, ret 0) */
uint8_t CC_CDECL S4R_CAITaskForceManakopters_IsReadyOf_508780(uint32_t id);                                                                                  /* 0x508780 (cdecl, ret 0) */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceManakopters_ScalarDtor_5153C0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x5153C0 (slot 2, ret 4) */
#endif
