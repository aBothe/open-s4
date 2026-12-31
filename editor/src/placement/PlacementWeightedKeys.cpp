/* PlacementWeightedKeys.cpp - the key path of 0x4182F0 for the weighted keys 0xF7 to 0xFE (see PlacementWeightedKeys.hpp).
 * Listing 0x418B3C to 0x418BF9, the shared object step 0x418CF5 (0x418D19, 0x41A9FE) and the exit 0x41AA2C.
 *
 * Each step keeps the listing's order: the total of the row (0x418B42 to 0x418B5C); a zero total leaves at once (no draw);
 * the scale factor 1000.0 / total as a float (0x418B6A to 0x418B79); the draw NextBelow(1000) (0x418B7D); the walk over the
 * eight weights (0x418B97 to 0x418BCD); the kind of the found index from the row (0x418BD1 to 0x418BE2); the record of the
 * kind, S4R_RecordValueOfOrdinal (0x4182B0); and the object step of the kind (0x418BE7 to 0x418BF9). The scale factor is C++
 * (see WeightScaleFactor). The walk is integer arithmetic with the result of the x87 walk it replaces (see
 * FirstIndexReachingDraw: its sum never rounds, so no 80-bit register is needed). The eight weights are read once, into a
 * local copy: nothing writes them between the sum and the walk. */

#include "placement/PlacementWeightedKeys.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "editing/EditingRandomSequence.hpp"
#include "placement/PlacementObjectKindTail.hpp"
#include "world/WorldRecords.hpp"

namespace editor {
namespace placement {

namespace {

/* 0x46C928: the rows of the keys, 16 dwords (64 bytes) each: the kinds first, then the weights (0x46C948 = row + 0x20) */
constexpr uintptr_t kRowsAddress = 0x46C928;
constexpr int32_t kRowDwords = 16;
constexpr int32_t kEntriesPerRow = 8;
constexpr uint32_t kDrawBound = 1000;

/* the dword of a row: entries 0 to 7 are the kinds, 8 to 15 the weights (index -1 reads the dword before the row, as the
 * listing does when no weight reaches the draw) */
int32_t RowDword(int32_t row, int32_t entry) {
    return OriginalGlobal<int32_t>(static_cast<uintptr_t>(kRowsAddress + 4u * static_cast<uint32_t>(row * kRowDwords + entry)));
}

/* 0x418B6A to 0x418B79 (listing: fild dword [esp + 0x1C]; push 0x3E8; fdivr dword [0x445C04] (the float 1000.0);
 * fstp dword [esp + 0x68]; the push is the draw's argument, not a factor):
 * the scale factor 1000.0 / total, rounded to a float. The quotient of two exact operands is rounded once to double
 * (53 bits) and then to float (24 bits). That gives the x87 result, which the original rounds once from 64 bits and then to
 * float: double rounding is innocuous for a quotient when the intermediate has at least 2 * 24 + 2 = 50 bits, and both 53
 * and 64 do. The total is never zero here (the caller leaves first). */
float WeightScaleFactor(int32_t total) {
    constexpr double kThousand = 1000.0;
    return static_cast<float>(kThousand / static_cast<double>(total));
}

/* True when the running sum sum * 2^exponent is below the draw (0 to 999): the compare of 0x418B97 to 0x418BCD. Integer
 * arithmetic, exact: no rounding happens (see FirstIndexReachingDraw). */
bool RunningSumBelowDraw(int64_t sum, int32_t exponent, int32_t draw) {
    if (sum < 0) {
        return true;
    }
    if (sum == 0) {
        return draw > 0;
    }
    if (exponent >= 0) {
        /* sum * 2^exponent is at least 2^11 from exponent 11 on, above every draw */
        if (exponent >= 11) {
            return false;
        }
        /* sum * 2^exponent < draw holds exactly when sum < ceil(draw / 2^exponent), as sum is an integer */
        const int64_t bound = (static_cast<int64_t>(draw) + (int64_t{1} << exponent) - 1) >> exponent;
        return sum < bound;
    }
    /* sum / 2^shift < draw holds exactly when floor(sum / 2^shift) < draw, as draw is an integer */
    const int32_t shift = -exponent;
    const uint64_t quotient = shift >= 63 ? 0 : static_cast<uint64_t>(sum) >> shift;
    return static_cast<int64_t>(quotient) < draw;
}

/* 0x418B97 to 0x418BCD: the first of the eight weights whose running sum (weight * factor for each weight above zero, starting
 * at 0.0) is not below the draw; -1 when none is. A weight of zero or less adds nothing and is not compared (0x418BA3 jumps to
 * the loop step).
 *
 * The listing is an x87 walk (fldz, fildl, fmuls, faddp, fcompp), and integers reproduce it exactly. The factor is
 * factorMantissa * 2^factorExponent, with a mantissa below 2^24. A weight is below 2^31, so each product is an integer below
 * 2^55 in units of 2^factorExponent, which the 64-bit mantissa of the x87 register holds exactly. The sum of the eight
 * products is below 2^58 in the same units, and also exact. The x87 running sum never rounds, so the integer sum equals it. */
int32_t FirstIndexReachingDraw(const int32_t *weights, float factor, int32_t draw) {
    uint32_t factorBits;
    __builtin_memcpy(&factorBits, &factor, sizeof factorBits);
    const bool factorNegative = (factorBits >> 31) != 0;
    const uint32_t factorExponentField = (factorBits >> 23) & 0xFF;
    const uint32_t factorFraction = factorBits & 0x7FFFFF;
    /* a denormal has no implicit bit and the exponent of the smallest normal */
    const int64_t factorMantissa = factorExponentField == 0 ? factorFraction : (factorFraction | 0x800000u);
    const int32_t factorExponent = factorExponentField == 0 ? -149 : static_cast<int32_t>(factorExponentField) - 150;

    int64_t sum = 0;
    for (int32_t index = 0; index < kEntriesPerRow; ++index) {
        if (weights[index] <= 0) {
            continue;
        }
        const int64_t product = static_cast<int64_t>(weights[index]) * factorMantissa;
        sum += factorNegative ? -product : product;
        if (!RunningSumBelowDraw(sum, factorExponent, draw)) {
            return index;
        }
    }
    return -1;
}

} // namespace

/* 0x418B3C to 0x418BF9 and the object step of 0x418CF5 (see the header) */
void PlaceWeightedKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    (void)cell;
    const int32_t row = frame.toolKey - 0xF7;

    /* 0x418B42 to 0x418B64: the weights (the row's entries 8 to 15) and their total, 32-bit wrapping; a zero total leaves
     * the key path (0x41AA2C) with no draw */
    int32_t weights[kEntriesPerRow];
    uint32_t sum = 0;
    for (int32_t entry = 0; entry < kEntriesPerRow; ++entry) {
        weights[entry] = RowDword(row, kEntriesPerRow + entry);
        sum += static_cast<uint32_t>(weights[entry]);
    }
    const int32_t total = static_cast<int32_t>(sum);
    if (total == 0) {
        return;
    }

    /* 0x418B6A to 0x418B7D: the factor, then the draw (the draw comes after the factor, as in the listing) */
    const float factor = WeightScaleFactor(total);
    const int32_t draw = static_cast<int32_t>(editing::RandomSequence::NextBelow(kDrawBound));

    /* 0x418B97 to 0x418BD1: the index of the first weight that reaches the draw, or -1 */
    const int32_t index = FirstIndexReachingDraw(weights, factor, draw);

    /* 0x418BD1 to 0x418BE2: the row's dword at the index (16 * row + index, the kinds' part), given to 0x4182B0 whose
     * result is the kind (the listing's eax after the call) */
    const int32_t kind = world::S4R_RecordValueOfOrdinal(RowDword(row, index));

    /* 0x418BE7 to 0x418BF9: the object step of the kind */
    RemoveOrAddObjectOfKind(frame, kind, pointX, pointY);
}

} // namespace placement
} // namespace editor
