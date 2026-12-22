/* game/tasks/TaskOwnerFields.hpp - accessors of the task owner's fields and its value setter. The owner is the object at +0x64 of a
   kind-1 object (see the ObjectTaskArm functions); its class is not named yet, so these take void *. All are thiscall. */
#pragma once

#include "msvc6.h"

namespace game::tasks {

/* 0x449340 (thiscall, no arguments; ret 0): returns the dword at +0x40 */
uint32_t GetDwordAt40(void *self);

/* 0x449350 (thiscall, one argument: the byte; ret 4): stores the byte at +0x2E */
void SetByteAt2E(void *self, uint8_t value);

/* 0x449360 (thiscall, one argument: the byte; ret 4): stores the byte at +0x2F */
void SetByteAt2F(void *self, uint8_t value);

/* 0x448DC0 (thiscall, one argument: the dword; ret 4): stores the dword at +0x34 */
void SetPtrAt34(void *self, uint32_t value);

/* 0x4492D0 (thiscall, one argument: the value; ret 4). For value 0 the owner's +0x34 is cleared first when set (SetPtrAt34), and
   for value 0 or 3 or 4 the byte +0x46 of the kind-1 object of the owner's dword +0x30 is written (5 for 0, 10 for 3 and 4; the
   write goes to address 0x46 when that object is missing: the original's behaviour, unverified). Then +0x40 gets the value. */
void SetOwnerValue(void *self, uint32_t value);

}

CC_THISCALL uint32_t S4R_TaskOwnerFields_GetDwordAt40(void *self);
CC_THISCALL void S4R_TaskOwnerFields_SetByteAt2E(void *self, unsigned value);
CC_THISCALL void S4R_TaskOwnerFields_SetByteAt2F(void *self, unsigned value);
CC_THISCALL void S4R_TaskOwnerFields_SetPtrAt34(void *self, unsigned value);
CC_THISCALL void S4R_TaskOwnerFields_SetOwnerValue(void *self, unsigned value);
