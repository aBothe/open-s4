/* game/statistics/StatisticSnapshot.hpp - a copy of CStatistic passed by value (the stack argument of CEndStatistic::Store, 0x4A42A0) */
#ifndef S4R_STATISTICSNAPSHOT_HPP
#define S4R_STATISTICSNAPSHOT_HPP

#include <stdint.h>

namespace game::statistics {

/* CStatistic has virtual slots, so it is not trivially copyable and a by-value argument of that type would be passed by
   reference. The caller pushes the 0x9A70 bytes itself; this plain block has the same stack layout, and Store reads it as a
   CStatistic. */
struct StatisticSnapshot {
    uint8_t bytes[0x9A70];
};

static_assert(sizeof(StatisticSnapshot) == 0x9A70, "StatisticSnapshot is the size of CStatistic");

} /* namespace game::statistics */

#endif
