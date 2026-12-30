/*
 * EcoSectorStorage_AveragePointForCode.cpp - 0x1980F3B0 of EconomyAI.dll (see EcoSectorStorage.hpp). The exception frame and the
 * empty vector of the listing (only freed, with a null block) are not reproduced, except for the operator delete of null.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the pair buffer of the frame: 0xA0 bytes, 20 pairs. 0x1980DAD0 does not check the bound. */
constexpr int32_t kPairBufferDwords = 40;
/* the number of pairs that are averaged at most */
constexpr int32_t kAveragedPairs = 2;

/* the switch of 0x1980F3B0 (byte table 0x1980F52C): the key54 of the kind 2 records for a code, 0 when the code has none */
int32_t Key54ForCode(int32_t code)
{
    switch (code) {
    case 7:
        return 3;
    case 9:
        return 0x11;
    case 11:
        return 0x10;
    case 22:
        return 1;
    case 24:
        return 0xF;
    default:
        return 0;
    }
}

} /* namespace */

/* 0x1980F3B0 (thiscall, one argument: code; ret 4; returns eax): the mean (y << 16) + x of the points of the first two pairs that
 * CollectKind2PairsByKey54 gives for the code's key54. 0 when the code has no key or no pair. */
int32_t EcoSectorStorage::AveragePointForCode(int32_t code)
{
    int32_t result = 0;
    const int32_t key = Key54ForCode(code);
    if (key != 0) {
        int32_t pairs[kPairBufferDwords];
        if (CollectKind2PairsByKey54(key, pairs) != 0 && pairs[0] != 0) {
            /* bug of the original kept: a pair that slot 76 rejects is still counted and adds the previous pair's point; before
             * the first accepted pair the two values are uninitialised stack in the original (0 here) */
            int32_t x = 0;
            int32_t y = 0;
            uint32_t sumX = 0;
            uint32_t sumY = 0;
            int32_t count = 0;
            do {
                if (count >= kAveragedPairs)
                    break;
                const int32_t first = pairs[2 * count];
                if (parent->evaluatorObject->Slot76(static_cast<uint32_t>(first)) != 0) {
                    if (pairs[2 * count + 1] == 1)
                        FindKind9PointByKey30(first, &x, &y);
                    else
                        parent->evaluatorObject->Slot13(static_cast<uint32_t>(first), reinterpret_cast<uint32_t *>(&x), &y);
                }
                sumY += static_cast<uint32_t>(y);
                sumX += static_cast<uint32_t>(x);
                ++count;
            } while (pairs[2 * count] != 0);

            if (count > 0) {
                const int32_t averageY = static_cast<int32_t>(sumY) / count;
                const int32_t averageX = static_cast<int32_t>(sumX) / count;
                result = static_cast<int32_t>((static_cast<uint32_t>(averageY) << 16) + static_cast<uint32_t>(averageX));
            }
        }
    }
    EconomyDelete(nullptr);
    return result;
}

/* ---- thunk: original calling convention and ret N ---- */

int32_t CC_THISCALL S4R_EcoSectorStorage_AveragePointForCode(EcoSectorStorage *self, int32_t code)
{
    const int32_t result = self->AveragePointForCode(code);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
