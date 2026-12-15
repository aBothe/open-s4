/* game/ai/CAIDarkTribe.hpp - CAIDarkTribe (vtable 0x5F5790, the Dark Tribe's AI owner). Rebuilt hook entries; the object's
   layout is not modelled yet (the fields are read by their offsets in CAIDarkTribe.cpp): the list head at +0x206C (nodes:
   next +0, prev +4, id +8), the count at +0x2070 and a flag byte at +0x24. */
#ifndef S4R_CAIDARKTRIBE_HPP
#define S4R_CAIDARKTRIBE_HPP

#include "msvc6.h"

#define VTBL_CAIDarkTribe ((const void *)0x005F5790)

/* hook entry points (CAIDarkTribe.cpp) */
bool CC_STDCALL S4R_CAIDarkTribe_Slot4(void *self, uint32_t kind); /* 0x4FF3B0 (slot 4, stdcall, ret 8) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot3(void *self); /* 0x4FF320 (slot 3, stdcall, ret 4: removes the entries of the first id) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_ListIdAt(void *self, int32_t index); /* 0x5005D0 (stdcall, ret 8: the id at an index, 0 when out of range) */

#endif
