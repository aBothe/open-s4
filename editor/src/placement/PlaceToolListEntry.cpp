/* PlaceToolListEntry.cpp - 0x4182F0 for the keys 0x196 and 0x1A1 (see PlaceToolListEntry.hpp). Checked against the listing
 * 0x41A795 to 0x41A7A4, 0x41A843 to 0x41A8C2. The key 0x190 shares the block 0x41A843 in PlaceMapTool (PlacementMapToolKeys.cpp). */

#include "placement/PlaceToolListEntry.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "placement/PlacementFrame.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"
#include "tools/MapObjectCells.hpp"
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"

namespace editor {
namespace placement {

namespace {

constexpr int32_t kSetFiveKey = 0x196;
constexpr int32_t kRemoveKey = 0x1A1;

/* the value that the key 0x196 stores in the list 8 entry (0x41A79B: push 5) */
constexpr int32_t kSetFiveValue = 5;

/* the force argument of ToolEntryList8::Remove (0x41A88B: push 0) and the mode of ToolEntryList6::RemoveEntry (0x41A8B6:
 * push 0xFF) */
constexpr int32_t kRemoveForce = 0;
constexpr int32_t kRemoveEntryMode = 0xFF;

/* 0x48DAFC: the tool entry list 8, 0x48DAF8: the tool entry list 6, 0x48DAF4: the map object cells */
inline tools::ToolEntryList8 *ToolList8() { return OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC); }
inline tools::ToolEntryList6 *ToolList6() { return OriginalGlobal<tools::ToolEntryList6 *>(0x48DAF8); }
inline tools::MapObjectCells *ObjectCells() { return OriginalGlobal<tools::MapObjectCells *>(0x48DAF4); }

/* 0x41A795 to 0x41A7A4 for one point */
void SetFiveKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    (void)frame;
    (void)cell;
    ToolList8()->SetValueAt(pointX, pointY, kSetFiveValue);
}

/* 0x41A885 to 0x41A8C2 for one point: the entries go, and the shift flag adds the object cell and list 6 */
void RemoveKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    (void)cell;
    ToolList8()->Remove(pointX, pointY, kRemoveForce);
    if (frame.shiftFlag == 0) {
        return;
    }
    ObjectCells()->RemoveObjectAt(pointX, pointY);
    ToolList6()->RemoveEntry(pointX, pointY, kRemoveEntryMode);
}

} // namespace

/* 0x4182F0 for the keys 0x196 and 0x1A1 (see PlaceToolListEntry.hpp) */
int32_t CC_CDECL PlaceToolListEntry(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                    int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (toolKey != kSetFiveKey && toolKey != kRemoveKey) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, toolKey == kSetFiveKey ? SetFiveKey : RemoveKey);
    return -1;
}

} // namespace placement
} // namespace editor
