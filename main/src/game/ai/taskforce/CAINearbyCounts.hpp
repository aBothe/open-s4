/* game/ai/taskforce/CAINearbyCounts.hpp - CAINearbyCounts (no RTTI, the name is a guess): the six counts of the objects around a
   position that 0x51D380 fills (it writes all six dwords, +0x00..+0x14). TimedRetarget (0x516DD0) fills one per member and passes
   it to the priests' slot 12, whose four rolls (0x516F40, 0x5171B0, 0x517380, 0x517580) read +0x0C, +0x10 and +0x14. What each
   count stands for is not known. Namespace game::ai::taskforce. */
#ifndef S4R_CAINEARBYCOUNTS_HPP
#define S4R_CAINEARBYCOUNTS_HPP

#include "msvc6.h"

namespace game::ai::taskforce {

struct CAINearbyCounts {
    int32_t value[6];
};

static_assert(sizeof(CAINearbyCounts) == 0x18, "CAINearbyCounts size");

} /* namespace game::ai::taskforce */

#endif
