/* HexOffsetTable.cpp - 0x4252F0; see HexOffsetTable.hpp. */
#include "views/HexOffsetTable.hpp"

#include "info/PointPairCursor.hpp"

namespace editor {
namespace views {

namespace {

constexpr int32_t kCandidateCount = 2000;

struct Candidate {
    int32_t distance;
    int32_t ring;
    int32_t step;
};

/* on the stack in the original (0x5DC0 bytes); static here, as the DLL has no stack probe to rely on */
Candidate s_candidates[kCandidateCount];

} // namespace

HexOffsetTable *HexOffsetTable::Fill() {
    reinterpret_cast<info::PointPairCursor *>(this)->Rewind();
    searchOrRing = 1;
    pairs[0][0] = 0;
    pairs[0][1] = 0;
    pairCount = 0;
    stepOrNearest = 0;

    do {
        int32_t step = stepOrNearest;
        int32_t ring = searchOrRing;
        int32_t across = ring * 2 - step;
        /* (87 * step)^2 + (50 * across)^2: the squared length, with 0.87 for the row height */
        s_candidates[pairCount].distance = 7569 * step * step + 2500 * across * across;
        s_candidates[pairCount].ring = ring;
        s_candidates[pairCount].step = step;
        ++pairCount;
        ++stepOrNearest;
        if (stepOrNearest == searchOrRing) {
            stepOrNearest = 0;
            ++searchOrRing;
        }
    } while (pairCount != kCandidateCount);

    pairCount = 1;
    do {
        nearestDistance = 0x7FFFFFFF;
        searchOrRing = 0;
        do {
            int32_t index = searchOrRing;
            if (s_candidates[index].distance < nearestDistance) {
                nearestDistance = s_candidates[index].distance;
                stepOrNearest = index;
            }
            searchOrRing = index + 1;
        } while (searchOrRing < kCandidateCount);

        Candidate &nearest = s_candidates[stepOrNearest];
        nearest.distance = 0x7FFFFFFF;
        nearestFirst = nearest.ring;
        nearestSecond = nearest.step;

        const int16_t a = static_cast<int16_t>(nearestFirst);
        const int16_t b = static_cast<int16_t>(nearestSecond);
        /* the six rotations of (a, b) */
        const int16_t rotations[6][2] = {
            {a, b},
            {static_cast<int16_t>(a - b), a},
            {static_cast<int16_t>(-b), static_cast<int16_t>(a - b)},
            {static_cast<int16_t>(-a), static_cast<int16_t>(-b)},
            {static_cast<int16_t>(b - a), static_cast<int16_t>(-a)},
            {b, static_cast<int16_t>(b - a)},
        };
        for (int32_t i = 0; i < 6; ++i) {
            pairs[pairCount + i][0] = rotations[i][0];
            pairs[pairCount + i][1] = rotations[i][1];
        }
        pairCount += 6;
    } while (pairCount < 0x1F3B);
    return this;
}

HexOffsetTable *CC_THISCALL S4R_HexOffsetTable_Fill(HexOffsetTable *self) { return self->Fill(); }

} // namespace views
} // namespace editor
