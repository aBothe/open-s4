/* PlacementRiverKeys.hpp - the key path of 0x4182F0 (the placement of the selected tool) for the river keys 0xD3 to 0xD6,
 * run once per stroke point by the pair loop (PlacementPairLoop.hpp). Listing: the switch A arm 0x418F41 (byte table
 * 0x41ADE8, entries 0xA to 0xD), the gate 0x418F41 to 0x418F69, switch L 0x418F75 (ground value 0x60 + key - 0xD3), the
 * check 0x41F010 (CanExtendRiver), the cell changes 0x4190A5 to 0x419157, and the stroke's clear 0x4190D8 to 0x41911E.
 * The gate exits (0x419578) set the release flag of the frame. */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* the key path for one stroke point (cell = y * width + x, pointX = ebp, pointY = edi of the listing) */
void PlaceRiverKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY);

} // namespace placement
} // namespace editor
