/* game/simulation/ObjectFlag13D.hpp - the byte flag at +0x13D of a CCart-layout object (the pending accessors 0x461B80 and 0x461BB0 of CCart
   use the same layout). Both functions are thiscall. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

/* 0x462C80 (thiscall, one argument: the byte; ret 4): stores the byte at +0x13D */
void SetFlag13D(void *self, uint8_t value);

/* 0x462C90 (thiscall, no arguments; ret 0): clears the byte at +0x13D */
void ClearFlag13D(void *self);

}

CC_THISCALL void S4R_ObjectFlag13D_Set(void *self, unsigned value);
CC_THISCALL void S4R_ObjectFlag13D_Clear(void *self);
