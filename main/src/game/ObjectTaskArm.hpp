/* game/ObjectTaskArm.hpp - thiscall functions (one argument, the object id; ret 4) that arm a task on the object of the id
   from the global object table at 0x738A4C, and the kind-1 handler of the owner. Their owner class is not named yet, so
   they take the owner as void *. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

/* 0x43F7C0 (thiscall, the id; ret 4): the owner's byte +0x27C is set, its dword +0x278 is the id; the object of the id gets
   +0xB8 = 4 when its kind (byte +0xA) is 2 or 4, else the write goes to a null object (the original's behaviour, kept:
   unverified in the game, see the README row) */
void ArmObjectTaskA(void *self, unsigned id);

/* 0x43F810 (thiscall, the id; ret 4): the same with the byte +0x27D, the dword +0x280 and the value 3 */
void ArmObjectTaskB(void *self, unsigned id);

/* 0x43FEE0 (thiscall, the id; ret 4): the kind-1 handler of the owner (the dispatcher 0x43C630 calls it). The pair (id, 1) is
   removed from the owner's table (KeyPairRemove, 0x43D230); the target object (kind 2 or 4) gives its +0xB8: 2 decrements the
   owner's dword +0x2B0 when the target's byte +0xBD is set and its dword +0x120 is 2, then ArmObjectTaskA; 1 gives
   ArmObjectTaskB. Other values do nothing. A null target is read at address 0xB8 (the original's behaviour, unverified). */
void HandleKindOne(void *self, unsigned id);

}

CC_THISCALL void S4R_ObjectTaskArm_A(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskArm_B(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskHandler_KindOne(void *self, unsigned id);
