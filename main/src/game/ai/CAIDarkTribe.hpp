/* game/ai/CAIDarkTribe.hpp - CAIDarkTribe (vtable 0x5F5790, the Dark Tribe's AI owner). Rebuilt hook entries; the object's
   layout is not modelled yet (the fields are read by their offsets in CAIDarkTribe.cpp). */
#ifndef S4R_CAIDARKTRIBE_HPP
#define S4R_CAIDARKTRIBE_HPP

#include "msvc6.h"

#define VTBL_CAIDarkTribe ((const void *)0x005F5790)

/* hook entry points (CAIDarkTribe.cpp) */
bool CC_STDCALL S4R_CAIDarkTribe_Slot4(void *self, uint32_t kind); /* 0x4FF3B0 (slot 4, stdcall, ret 8) */

#endif
