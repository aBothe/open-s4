/* PlacementGroundFlagKeys.hpp - the key paths of 0x4182F0 (the placement of the selected tool) for the two ground flag keys
 * 0xF4 (dark land, listing 0x41915E to 0x419211) and 0xF5 (the bit 0x20 of the ground's byte 2, listing 0x419216 to 0x419260).
 * Each runs once per stroke point by the pair loop (PlacementPairLoop.hpp). Both exits go to the shared tail; neither sets
 * the release flag, and the key 0xF5 has no cell gate (switch A sends it straight to 0x419216). */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* 0xF4 for one stroke point (cell = y * width + x, pointX = ebp, pointY = edi of the listing) */
void PlaceDarkLandKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY);

/* 0xF5 for one stroke point (the point arguments are not read) */
void PlaceFlagBitKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY);

} // namespace placement
} // namespace editor
