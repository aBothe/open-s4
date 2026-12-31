/* PlacementMapToolKeys.hpp - the key paths of 0x4182F0 (the placement of the selected tool) for the tool keys 0x12D to 0x135
 * and 0x190 to 0x195, run once per stroke point (the pair loop of PlaceMapTool.cpp). Listing: the dispatch at 0x41A491
 * (byte table 0x41B39C, dword table 0x41B36C) and the arms it reaches:
 *   0x12D to 0x131 (0x41A666): on ground 0x20, the cell byte (byte 3 of the cell record) is set from a kind table, the old
 *                              value is recorded; then the control flag block
 *   0x132 (0x41A4B3):          the low nibble of a nonzero cell byte rises by one (to 15); then the flag block
 *   0x133 (0x41A546):          the low nibble of a nonzero cell byte falls by one (not below 1); then the flag block
 *   0x134 (0x41A5DB):          the low nibble of a nonzero cell byte becomes a random 1 to 15; then the flag block
 *   0x135 (0x41A633):          the cell byte is recorded and cleared, always (no flag block)
 *   0x190 (0x41A843):          with a control or shift flag, a tool entry is removed at the point (and with shift the object
 *                              cell and the tool list 6 entry too); without them, an entry of the kind of 0x190 is added
 *   0x191 to 0x195 (0x41A731..0x41A781): ToolEntryList8::SetValueAt at the point with the value key - 0x191
 * The flag block (0x41A4F9, 0x41A58D, 0x41A619, 0x41A6E4) clears the cell byte when the control or the shift flag is set.
 * Keys 0x136 to 0x18F and every other key have no body here. */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* the key path of 0x4182F0 for one stroke point: cell is the map cell index (esi: y * width + x), pointX and pointY are
 * the point (ebp and edi). The key is frame.toolKey. Returns nothing; the shared tail runs after it. */
void PlaceMapToolKey(const PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY);

} // namespace placement
} // namespace editor
