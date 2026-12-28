/*
 * MapAccessModel_BuildCodeTable.cpp - MapAccessModel::BuildCodeTable (0x19C048B0, thiscall, one argument: the 16 code lengths
 * written out; ret 4) of MapAccess.dll. The encoder's code table is the same object as the model (see
 * MapAccessPackedCodeTable.hpp): the writer calls it through the model.
 *
 * The listing, in the order of the port:
 *   1. Rescale into the local array sorted[274] (the symbol in the low word, the count in the high word, sorted by count).
 *   2. Levels: for each of the 14 levels (levelsLeft 16 down to 3), a length is chosen. Its group is the next symbols of
 *      sorted, widths 1, 2, 4, ... up to 2^8, while the group sum stays at or below the target (remaining / levelsLeft);
 *      the length before the last step is kept when it is at least as close to the target. The chosen length is inserted
 *      into lengths[] in ascending order; the group sum is added to used, the width to symbolBase.
 *   3. The rest after the levels: the best split (a count j of 2^j symbols against a group of bits) that minimises the cost
 *      (rest - group) * bits + j * group. The best j and bits are inserted into lengths[] too, so lengths[] has 16 entries.
 *   4. The 16 lengths in order: level k takes the next width = 2^length symbols (fewer at the end) and writes its entry
 *      symbols[symbol] = (length + 4) in the low word and ((k << length) | j) in the high word.
 * The names are guesses from this use (levels, groups, the split). The values and the order of the steps are the listing's.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapAccessModel.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* the sorted symbol of a dword: the symbol index in the low word (signed), the count in the high word (signed) */
int32_t SymbolOf(uint32_t entry)
{
    return static_cast<int16_t>(entry & 0xFFFF);
}

int32_t CountOf(uint32_t entry)
{
    return static_cast<int16_t>(entry >> 16);
}

/* the absolute value as the listing computes it (sign mask, xor, subtract) */
int32_t Magnitude(int32_t value)
{
    return value < 0 ? static_cast<int32_t>(0u - static_cast<uint32_t>(value)) : value;
}

/* the insertion of the listing (0x19C048B0): the value goes into the ascending lengths[0 .. existingCount - 1] and the
 * elements above it move one slot up. The listing starts at the last element with the position at existingCount. */
void InsertLength(int32_t *lengths, int32_t existingCount, int32_t value)
{
    int32_t position = existingCount;
    int32_t *cursor = lengths + existingCount - 1;
    for (;;) {
        const int32_t previous = *cursor;
        if (value >= previous)
            break;
        cursor[1] = previous;
        position--;
        cursor--;
        if (position <= 0)
            break;
    }
    lengths[position] = value;
}

} /* namespace */

/* 0x19C048B0 (thiscall, one argument: lengths, the 16 code lengths written out; ret 4). See the file comment. */
void MapAccessModel::BuildCodeTable(int32_t *lengths)
{
    /* the listing's frame: the sorted symbols (274 dwords) */
    uint32_t sorted[kSymbolCount];
    const int32_t total = Rescale(sorted);
    limit = kInitialLimit;

    /* step 2: the levels. used = the sum of the groups, levelIndex = the index in lengths, symbolBase = the symbols
       already in groups, levelsLeft = 16 at the start */
    int32_t used = 0;
    int32_t levelIndex = 0;
    int32_t levelsLeft = 16;
    int32_t symbolBase = 0;
    do {
        int32_t length = 0;
        const int32_t levelTarget = (total - used) / levelsLeft;
        int32_t groupSum = 0;
        int32_t bestSum = 0;
        int32_t covered = 0;
        for (;;) {
            const int32_t width = 1 << length;
            bool capped = false;
            int32_t count = width;
            if (covered + width + symbolBase > static_cast<int32_t>(kSymbolCount)) {
                count = static_cast<int32_t>(kSymbolCount) - symbolBase;
                capped = true;
            }
            if (covered < count) {
                for (int32_t index = covered; index < count; index++)
                    groupSum += CountOf(sorted[symbolBase + index]);
                covered = count;
            }
            if (capped || length >= 8 || groupSum > levelTarget)
                break;
            bestSum = groupSum;
            length++;
        }
        /* the previous length is kept when its sum is at least as close to the target */
        if (length != 0) {
            const int32_t bestDifference = Magnitude(bestSum - levelTarget);
            const int32_t currentDifference = Magnitude(groupSum - levelTarget);
            if (bestDifference <= currentDifference) {
                groupSum = bestSum;
                length--;
            }
        }

        /* the length goes into lengths in ascending order (the first level writes it at once) */
        if (levelsLeft < 16)
            InsertLength(lengths, levelIndex, length);
        else
            lengths[levelIndex] = length;
        used += groupSum;
        symbolBase += 1 << length;
        levelIndex++;
        levelsLeft--;
    } while (levelsLeft > 2);

    /* step 3: the rest, and the best split of it (a count j of 2^j symbols, bits for the rest) */
    int32_t restSum = 0;
    for (int32_t index = symbolBase; index < static_cast<int32_t>(kSymbolCount); index++)
        restSum += CountOf(sorted[index]);

    int32_t bestCost = 0x7FFFFFFF;
    int32_t bestJ = 0;
    int32_t bestBits = 0;
    if (symbolBase + 1 <= static_cast<int32_t>(kSymbolCount)) {
        int32_t groupSum = 0;
        int32_t summed = 0;
        int32_t j = 0;
        for (;;) {
            const int32_t target = 1 << j;
            if (summed < target) {
                for (int32_t index = summed; index < target; index++)
                    groupSum += CountOf(sorted[symbolBase + index]);
                summed = target;
            }
            const int32_t remaining = static_cast<int32_t>(kSymbolCount) - summed - symbolBase;
            int32_t bits = 0;
            if (remaining > 1) {
                do {
                    bits++;
                } while ((1 << bits) < remaining);
            }
            if (j <= 8 && bits <= 8) {
                const int32_t cost = (restSum - groupSum) * bits + j * groupSum;
                if (cost >= bestCost)
                    break;
                bestCost = cost;
                bestJ = j;
                bestBits = bits;
            }
            j++;
            const int32_t nextTarget = 1 << j;
            if (summed + nextTarget + symbolBase > static_cast<int32_t>(kSymbolCount))
                break;
        }
    }
    InsertLength(lengths, 14, bestJ);
    InsertLength(lengths, 15, bestBits);

    /* step 4: the 16 groups in order; each symbol gets its length + 4 and its code */
    uint32_t *symbols = this->symbols;
    int32_t runIndex = 0;
    for (int32_t level = 0; level < 16; level++) {
        const int32_t length = lengths[level];
        const int32_t width = 1 << length;
        int32_t count = width;
        if (width >= static_cast<int32_t>(kSymbolCount) - runIndex)
            count = static_cast<int32_t>(kSymbolCount) - runIndex;
        if (count > 0) {
            const uint32_t codePrefix = static_cast<uint32_t>(level) << length;
            for (int32_t index = 0; index < count; index++) {
                const int32_t symbol = SymbolOf(sorted[runIndex + index]);
                const uint32_t lowWord = static_cast<uint16_t>(length + 4);
                const uint32_t highWord = static_cast<uint16_t>(codePrefix | static_cast<uint32_t>(index));
                symbols[symbol] = lowWord | (highWord << 16);
            }
        }
        runIndex += width;
    }
}

/* 0x19C048B0: MapAccessModel::BuildCodeTable (thiscall, one argument; ret 4) */
void CC_THISCALL S4R_MapAccessModel_BuildCodeTable(MapAccessModel *self, int32_t *lengths)
{
    self->BuildCodeTable(lengths);
    S4R_NO_TAIL_JUMP();
}

} /* namespace mapaccess */
} /* namespace engine */
