/* game/ai/taskforce/CAITaskForceShamans.hpp - CAITaskForceShamans (vtable 0x5F766C): the shaman task force, derived from
   CAITaskForce. Its vtable slot 8 is the base's AssignKindTable (0x517C10), slot 10 (0x517AB0, StepState) is its own, and slot
   11 is the shared SetCurrent (0x516130). It does not derive from CAITaskForceDerived: its slot 10 is not 0x516DD0.
   The step (slot 10) switches on subState over the values 0x6B..0x70; 0x6D, 0x6E and every other value go to RunSubState
   (0x516260), which is not rebuilt yet and is called by address.
   Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCESHAMANS_HPP
#define S4R_CAITASKFORCESHAMANS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceShamans ((const void *)EXE_ADDRESS(0x005F766C))

class CAITaskForceShamans : public CAITaskForceEx {
public:
    /* 0x517AB0 (vtable slot 10, thiscall, no arguments, ret 0): stateCountdown = 8, then subState selects a step (see the .cpp). */
    void StepState();

    /* 0x5086A0 (cdecl, (id, data0), ret 0): sends the event 0x1C (data0) to the object of the id, when it is an animated entity */
    static void SendEvent1C(uint32_t id, int32_t data0);
    /* 0x508800 (cdecl, (id, data0), returns a bool): sends the event 3 (data0) when the object of the id is an animated entity
       whose kind word is 0x36; the result is true when it was sent */
    static bool SendEvent3IfKind36(uint32_t id, int32_t data0);
    /* 0x5087D0 (cdecl, (id), returns a bool): the object of the id is a settler of type 0x36 whose shaman role's goalState is at most 0 */
    static bool IsShamanGoalStateAtMostZero(uint32_t id);

    /* slot 2 (thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. It stores the CAITaskForceEx
       vtable, runs the base body (CAITaskForce::DtorBody) and frees the object when bit 0 of the flags is set. */
    CAITaskForce *ScalarDtor(uint32_t flags);
};

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceShamans.cpp) */
void CC_THISCALL S4R_CAITaskForceShamans_StepState_517AB0(game::ai::taskforce::CAITaskForceShamans *self); /* 0x517AB0 (thiscall, ret 0) */
void CC_CDECL S4R_CAITaskForceShamans_SendEvent1C_5086A0(uint32_t id, int32_t data0);                       /* 0x5086A0 (cdecl, ret 0) */
uint8_t CC_CDECL S4R_CAITaskForceShamans_SendEvent3IfKind36_508800(uint32_t id, int32_t data0);             /* 0x508800 (cdecl, ret 0) */
uint8_t CC_CDECL S4R_CAITaskForceShamans_IsShamanGoalStateAtMostZero_5087D0(uint32_t id);                  /* 0x5087D0 (cdecl, ret 0) */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceShamans_ScalarDtor_515390(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x515390 (slot 2, ret 4) */
#endif
