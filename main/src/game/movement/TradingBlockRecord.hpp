/* game/movement/TradingBlockRecord.hpp - the 20-byte record of one 16x16 block in the walk cell lists (0x9A4690), as the trading building reads it */
#ifndef S4R_TRADINGBLOCKRECORD_HPP
#define S4R_TRADINGBLOCKRECORD_HPP

#include "msvc6.h"

namespace game::movement {

struct TradingBlockRecord {
    uint32_t unknown00;
    uint16_t headId;        /* +0x04: the head object id */
    int16_t  count;         /* +0x06 */
    uint8_t  unknown08[12];
};
static_assert(sizeof(TradingBlockRecord) == 0x14, "TradingBlockRecord");
static_assert(offsetof(TradingBlockRecord, headId) == 4 && offsetof(TradingBlockRecord, count) == 6, "TradingBlockRecord");

}

#endif
