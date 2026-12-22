/* game/tasks/KeyPairCount.hpp - counts the records of an owner's 12-byte table (begin at +0x2A0, end at +0x2A4; see KeyPairList.hpp).
   The owner class is not named yet, so the owner is void *. */
#pragma once

#include "msvc6.h"

namespace game::tasks {

/* 0x43D330 (thiscall, two arguments: the value and the flag; ret 8): the number of records whose dword +4 equals the value and
   whose byte +8 equals the flag (the low byte of the argument). Zero when the table is empty. */
int32_t KeyPairCount(void *self, uint32_t value, uint32_t flag);

}

CC_THISCALL int32_t S4R_KeyPairCount(void *self, unsigned value, unsigned flag);
