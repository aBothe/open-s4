/* game/simulation/ObjectFlag13D.cpp - SetFlag13D (0x462C80, thiscall, one byte argument; ret 4) and ClearFlag13D (0x462C90, thiscall; ret 0):
   store and clear the byte at +0x13D of a CCart-layout object (the same layout as the pending accessors of CCart). Checked:
   checkrets 0 mismatches; romans1 identical (6 of 6); random-map runs through. */
#include "msvc6.h"
#include "game/simulation/ObjectFlag13D.hpp"
#include "game/objects/CCart.hpp"

namespace game::simulation {

/* 0x462C80 (thiscall, one argument; ret 4) */
void SetFlag13D(void *self, uint8_t value)
{
    static_cast<CCart *>(self)->flag13D = value;
}

/* 0x462C90 (thiscall, no arguments; ret 0) */
void ClearFlag13D(void *self)
{
    static_cast<CCart *>(self)->flag13D = 0;
}

}

CC_THISCALL void S4R_ObjectFlag13D_Set(void *self, unsigned value)
{
    game::simulation::SetFlag13D(self, static_cast<uint8_t>(value));
}

CC_THISCALL void S4R_ObjectFlag13D_Clear(void *self)
{
    game::simulation::ClearFlag13D(self);
}
