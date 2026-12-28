/* game/ecosector/EcoRangeDestroy.hpp - the range destroy of an eco vector's elements. The originals 0x49E760 (the array at
   +0x1A8 of CEcoSector), 0x49E770 (+0x1B8), 0x49E780 (+0x1C8) and 0x423B50 (the byte vectors of CEcoSector_Ctor.cpp) are all
   `ret 8` (thiscall, two stack arguments: first and last), so they do nothing. The rebuilt code calls this template; the
   addresses are hooked with S4R_EcoRangeDestroy. */
#ifndef S4R_GAME_ECOSECTOR_ECORANGEDESTROY_HPP
#define S4R_GAME_ECOSECTOR_ECORANGEDESTROY_HPP

#include "msvc6.h"

namespace game::ecosector {

/* 0x49E760, 0x49E770, 0x49E780, 0x423B50 (thiscall, two stack arguments; ret 8): no code, no effect. The elements are not
   destroyed: the element types of these arrays have no destructor work in the original. */
template <typename Vec>
inline void EcoRangeDestroy(Vec *self, uint32_t first, uint32_t last)
{
    (void)self;
    (void)first;
    (void)last;
}

inline void CC_THISCALL S4R_EcoRangeDestroy(void *self, uint32_t first, uint32_t last)
{
    EcoRangeDestroy(self, first, last);
}

} /* namespace game::ecosector */

#endif
