/* game/ai/AIRandomTable.hpp - the AI's two-table lookup (cdecl, three arguments, plain ret). Its original is 0x4B7280.
 * Namespace game::ai. The tables are at 0x7D1B6C (36 dwords per first argument) and 0x7D1B78 (indexed by the second
 * argument plus 36 times the first). The names are guesses from what the lookup returns; the original name is not known. */
#ifndef S4R_AIRANDOMTABLE_HPP
#define S4R_AIRANDOMTABLE_HPP

#include "msvc6.h"

namespace game::ai {

int32_t CC_CDECL S4R_AIRandomTable_Lookup_4B7280(int32_t a1, int32_t a2, int32_t a3); /* 0x4B7280 (cdecl, three arguments) */

} /* namespace game::ai */

#endif
