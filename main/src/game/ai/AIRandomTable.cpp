/* game/ai/AIRandomTable.cpp - the AI's two-table lookup, 0x4B7280 (cdecl, three arguments, plain ret), a literal translation.
 *
 * Arguments: a1 selects a 36-dword row of table A at 0x7D1B6C (a 144-byte stride); a3 bit 0 chooses the result:
 *   bit 0 set:   the result is A[a1] xor 0x27356334;
 *   bit 0 clear: the result is A[a1] xor 0x27356334, minus (B[a2 + 36*a1] xor (~a2 * 0x6CB89CBB)) >> s, where B is at
 *                0x7D1B78 (a dword index, one word per entry) and s = (a3 >> 1) & 1, an arithmetic shift.
 * a2 is read only on the bit-0-clear path, as the original does. Namespace game::ai. */
#include "s4.h"
#include "game/ai/AIRandomTable.hpp"

namespace game::ai {

int32_t CC_CDECL S4R_AIRandomTable_Lookup_4B7280(int32_t a1, int32_t a2, int32_t a3)
{
    const uint32_t row = static_cast<uint32_t>(a1);
    const uint32_t tableA = *reinterpret_cast<const uint32_t *>(0x007D1B6Cu + row * 144u) ^ 0x27356334u;
    if ((a3 & 1) != 0)
        return static_cast<int32_t>(tableA);

    const uint32_t slot = static_cast<uint32_t>(a2) + row * 36u;
    const uint32_t key = (~static_cast<uint32_t>(a2)) * 0x6CB89CBBu;
    const int32_t tableB = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(0x007D1B78u + slot * 4u) ^ key);
    const int32_t shift = static_cast<int32_t>((static_cast<uint32_t>(a3) >> 1) & 1u);
    return static_cast<int32_t>(tableA) - (tableB >> shift);
}

} /* namespace game::ai */
