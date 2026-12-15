/* game/ai/CAIShaman.hpp - CAIShaman (vtable 0x5F74DC, namespace game::ai): the shaman's searches.
   Rebuilt: slot 1 (0x514360, thiscall with four stack arguments, ret 0x10: the search by the mask of a kind, see CAIShaman.cpp).
   Not rebuilt: slot 0 (0x514100, search), slot 2 (0x5143C0, nearest object: calls 0x49A9A0, 0x51BCA0), slot 3 (0x5144C0,
   jump table). The class layout is not modelled yet (only the search functions are). */
#ifndef S4R_CAISHAMAN_HPP
#define S4R_CAISHAMAN_HPP

#include "msvc6.h"

namespace game::ai {

#define VTBL_CAIShaman  ((const void *)0x005F74DC)

} /* namespace game::ai */

/* hook entry points (CAIShaman.cpp) */
bool CC_THISCALL S4R_CAIShaman_SearchByMask(void *self, uint32_t kind, uint32_t radius, int32_t *x, int32_t *y); /* 0x514360 (slot 1, ret 0x10) */

#endif
