/* game/tasks/ObjectTaskArm.hpp - the task arming and handler functions of the object dispatcher (see DispatchTaskKindA/B). The owner
   class is not named yet, so the owner is void *. The object table is CObjectList (ids to objects; kind byte +0xA). */
#pragma once

#include "msvc6.h"

namespace game::tasks {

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

/* 0x440200 (thiscall, the id; ret 4): the owner's byte +0x288 is set and its dword +0x284 is the id; the owner of the kind-1
   object of the id (its dword +0x64) gets the value 4 through SetOwnerValue (0x4492D0). */
void ArmOwnerValueA(void *self, unsigned id);

/* 0x440240 (thiscall, the id; ret 4): the same with the byte +0x289, the dword +0x28C and the value 3. */
void ArmOwnerValueB(void *self, unsigned id);

/* 0x440BC0 (thiscall, the id; ret 4): the owner's byte +0x294 is set and its dword +0x290 is the id; the pending value 4 is
   stored in the CCart-layout target (the kind 2 or 4 object of the id) by SetPending138 (0x461B80). */
void ArmPendingA(void *self, unsigned id);

/* 0x440C10 (thiscall, the id; ret 4): the same with the byte +0x295, the dword +0x298 and the value 3. */
void ArmPendingB(void *self, unsigned id);

/* 0x4401A0 (thiscall, one argument: an object; ret 4; the `this` is not used): the id of the object at the cell of the object's
   packed position (+0x4C: row in the high word, column in the low word; the cell index is row * width (0x6829A8) + column, the
   cell word table at 0x681E08). It is the id when that cell word is nonzero and the object is of kind 1 with the type word
   0x3C, else 0. */
uint32_t CellObjectIdOf(void *object);

/* 0x440850 (thiscall, the id; ret 4): the kind-2 handler of the owner (dispatcher 0x43C630 calls it for kind 2). The kind-1
   object of the id gives the task owner (+0x64); the pair (id, 2) is removed; when the owner's value (+0x40) is 2 and the
   cell object of the owner's own id (word +6, a kind-8 object) is the id, ArmOwnerValueA runs; when the value is 1,
   ArmOwnerValueB runs. */
void HandleKindTwo(void *self, unsigned id);

/* 0x4410C0 (thiscall, the id; ret 4): the kind-3 handler of the owner (dispatcher 0x43C630). The pair (id, 3) is removed; the
   kind 2 or 4 target's pending value (CCart::GetPending138) gives ArmPendingA (2) or ArmPendingB (1). */
void HandleKindThree(void *self, unsigned id);

/* 0x440B30 (thiscall, one argument: an object; ret 4): the owner's dword +0x290 when it is nonzero; otherwise the id of the
   object at the cell of the argument (the same cell lookup as CellObjectIdOf) when that object is of kind 4 and its type word
   is 5, else 0. */
uint32_t PendingOrCellIdFour(void *self, void *object);

/* 0x440B10 (thiscall, one argument: an object; ret 4): true when PendingOrCellIdFour (0x440B30) is nonzero. */
bool HasPendingOrCellIdFour(void *self, void *object);

}

CC_THISCALL void S4R_ObjectTaskArm_A(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskArm_B(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskHandler_KindOne(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskArm_OwnerA(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskArm_OwnerB(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskArm_PendingA(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskArm_PendingB(void *self, unsigned id);
CC_THISCALL uint32_t S4R_ObjectTaskArm_CellObjectIdOf(void *unused, void *object);
CC_THISCALL void S4R_ObjectTaskHandler_KindTwo(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskHandler_KindThree(void *self, unsigned id);
CC_THISCALL uint32_t S4R_ObjectTaskArm_PendingOrCellIdFour(void *self, void *object);
CC_THISCALL bool S4R_ObjectTaskArm_HasPendingOrCellIdFour(void *self, void *object);
