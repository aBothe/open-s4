/* game/ai/AIRandomTable.cpp - the AI's two-table lookup, 0x4B7280 (cdecl, three arguments, plain ret), a literal translation.
 *
 * Arguments: tableRow selects a 36-dword row of table A at 0x7D1B6C (a 144-byte stride); flags bit 0 chooses the result:
 *   bit 0 set:   the result is the mana in A[tableRow] (an EncodedMana);
 *   bit 0 clear: the result is the mana, minus (B[entryIndex + 36*tableRow] xor (~entryIndex * 0x6CB89CBB)) >> s, where B is at
 *                0x7D1B78 (a dword index, one word per entry) and s = (flags >> 1) & 1, an arithmetic shift.
 * entryIndex is read only on the bit-0-clear path, as the original does. Namespace game::ai. */
#include "msvc6.h"
#include "game/ai/AIRandomTable.hpp"
#include "game/statistics/PlayerCounterRecord.hpp"

namespace game::ai {

int32_t CC_CDECL S4R_AIRandomTable_Lookup_4B7280(int32_t tableRow, int32_t entryIndex, int32_t flags)
{
    const uint32_t row = static_cast<uint32_t>(tableRow);
    const uint32_t tableA = game::statistics::PlayerCounterRecord::Of(row).mana04.Get();
    if ((flags & 1) != 0)
        return static_cast<int32_t>(tableA);

    const uint32_t key = (~static_cast<uint32_t>(entryIndex)) * 0x6CB89CBBu;
    const int32_t tableB = static_cast<int32_t>(game::statistics::PlayerCounterRecord::Slot(row, static_cast<uint32_t>(entryIndex)) ^ key);
    const int32_t shift = static_cast<int32_t>((static_cast<uint32_t>(flags) >> 1) & 1u);
    return static_cast<int32_t>(tableA) - (tableB >> shift);
}

} /* namespace game::ai */
