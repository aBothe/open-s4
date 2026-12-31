/* PlacementWeightedKeys.hpp - the key path of 0x4182F0 (the placement of the selected tool) for the weighted keys 0xF7 to
 * 0xFE (switch A, indices 0x2E to 0x35; the listing's float block at 0x418B3C to 0x418BF9). Each key owns a row of 16
 * dwords at 0x46C928 + 64 * (key - 0xF7): the first eight are the object kinds, the last eight their weights (the weight
 * of kind j is at +0x20 + 4 * j; the sum of the weights is taken from the row's last eight dwords at 0x46C948).
 * One draw of NextBelow(1000) per point picks a kind: the first kind whose running sum of weight * (1000 / total) reaches the
 * draw. The sums are exact integers, as the original's x87 sums were (PlacementWeightedKeys.cpp). Run once per stroke point
 * by the pair loop (PlacementPairLoop.hpp). Listing: the key path ends in the shared object step (PlacementObjectKindTail.hpp). */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* the key path for one stroke point (cell = y * width + x, pointX = ebp, pointY = edi of the listing) */
void PlaceWeightedKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY);

} // namespace placement
} // namespace editor
