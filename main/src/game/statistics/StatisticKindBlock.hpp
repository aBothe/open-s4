/* game/statistics/StatisticKindBlock.hpp - StatisticKindBlock: a view of one player's 0x1128-byte block of CStatistic as 0x4B92C0 adds to it;
   the block of player p is at the object's address + 0x1128 * p. The names are guesses. */
#ifndef S4R_STATISTICKINDBLOCK_HPP
#define S4R_STATISTICKINDBLOCK_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::statistics {

struct StatisticKindBlock {
    uint8_t pad000[0x22C];
    int32_t byKind[(0x610 - 0x22C) / 4]; /* +0x22C: a dword per kind */
    int32_t total610;                    /* +0x610 */
    uint8_t pad614[0x1128 - 0x614];
};
static_assert(offsetof(StatisticKindBlock, byKind) == 0x22C, "byKind");
static_assert(offsetof(StatisticKindBlock, total610) == 0x610, "total610");
static_assert(sizeof(StatisticKindBlock) == 0x1128, "StatisticKindBlock is 0x1128 bytes");

} /* namespace game::statistics */

#endif
