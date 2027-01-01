/** @file AIDiffRandomTable.cpp
 * @brief the AI differential self-test of the two-table lookup (0x4B7280): random arguments over both paths (bit 0 of a3
 *   set and clear) and every shift, compared with the original code run through OriginalBytes
 */
#ifdef S4R_TESTS

#include "msvc6.h"
#include "util/Log.hpp"
#include "ai/AIDiffGroups.hpp"
#include "ai/AIDiffShared.hpp"
#include "ai/OriginalBytes.hpp"
#include "game/ai/AIRandomTable.hpp"

namespace game::ai {

int AIDiffRandomTable4B7280()
{
    const int kTrials = 400;
    static const uint8_t originalBytes[5] = {0x8B, 0x54, 0x24, 0x04, 0x8B};
    using Fn = int32_t(CC_CDECL *)(int32_t, int32_t, int32_t);
    int mismatches = 0;
    int bitSet = 0, bitClear = 0, shiftOne = 0;

    for (int t = 0; t < kTrials; ++t) {
        /* a1 stays in the first 16 rows and a2 in 0..63, so every read is inside the table block */
        const int32_t a1 = static_cast<int32_t>(NextRandom() % 16u);
        const int32_t a2 = static_cast<int32_t>(NextRandom() % 64u);
        const int32_t a3 = static_cast<int32_t>(NextRandom());

        const int32_t rebuilt = S4R_AIRandomTable_Lookup_4B7280(a1, a2, a3);
        int32_t original = 0;
        {
            OriginalBytes swap(0x004B7280u, originalBytes);
            original = reinterpret_cast<Fn>(0x004B7280u)(a1, a2, a3);
        }
        if ((a3 & 1) != 0)
            ++bitSet;
        else
            ++bitClear;
        if (((static_cast<uint32_t>(a3) >> 1) & 1u) != 0)
            ++shiftOne;
        if (rebuilt != original) {
            if (mismatches < 5)
                S4R_Log("aidiff: 0x4B7280 mismatch a1 %d a2 %d a3 0x%08X: rebuilt 0x%08X original 0x%08X", a1, a2, static_cast<uint32_t>(a3),
                        static_cast<uint32_t>(rebuilt), static_cast<uint32_t>(original));
            ++mismatches;
        }
    }
    S4R_Log("aidiff: 0x4B7280 %d trials (%d bit0 set, %d bit0 clear, %d with shift 1), %d mismatches", kTrials, bitSet, bitClear,
            shiftOne, mismatches);
    return mismatches;
}

} /* namespace game::ai */

#endif
