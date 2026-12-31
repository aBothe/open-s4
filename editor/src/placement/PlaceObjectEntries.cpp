/* PlaceObjectEntries.cpp - 0x4182F0 for the keys 0x1F5, 0x1F6, 0x2710, 0x3E8 and 0x3ED (see PlaceObjectEntries.hpp).
 * Checked against the listing 0x41A8C7 to 0x41AA2C. The cell of a point is the one the pair loop passes in: the listing's
 * cell at 0x41A99F is pointY * width + [esp+0x34] + mapX, where [esp+0x34] is the pair dx, so it equals pointY * width + pointX. */

#include "placement/PlaceObjectEntries.hpp"

#include <stdint.h>

#include "editing/EditingRandomSequence.hpp"
#include "objects/ObjectGlobals.hpp"
#include "placement/PlacementFrame.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"
#include "placement/PlacementToolLists.hpp"
#include "world/WorldRecords.hpp"

namespace editor {
namespace placement {

namespace {

constexpr int32_t kLowKindKey = 0x1F5;
constexpr int32_t kLowKindKeyTwo = 0x1F6;
constexpr int32_t kRemoveAllKey = 0x2710;
constexpr int32_t kTableKey = 0x3E8;
constexpr int32_t kRemoveRecordKey = 0x3ED;

/* the mode of ToolEntryList6::RemoveEntry for the plain removal of 0x3E8 and 0x3ED (0x41A9E0: push 0) */
constexpr int32_t kPlainRemoveMode = 0;

/* the table class of the kind value (0x41B43C, 35 bytes, 1 for the offsets 0x1B to 0x1E): the other classes take the cell path */
constexpr uint32_t kValueOffsetBase = 0x1D;
constexpr uint32_t kValueOffsetLast = 0x22;
constexpr uint32_t kCellPathFirstOffset = 0x1B;
constexpr uint32_t kCellPathLastOffset = 0x1E;

/* 0x41A959 to 0x41A9DA (the key 0x3E8 or 0x3ED) and the shift path of 0x41A9DA */
void TableKindKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    const bool removes = frame.controlFlag != 0 || frame.toolKey == kRemoveRecordKey || frame.shiftFlag != 0;
    if (removes) {
        ToolList6()->RemoveEntry(pointX, pointY, kPlainRemoveMode);
        if (frame.shiftFlag != 0) {
            RemoveObjectAndToolEntriesAt(pointX, pointY);
        }
        return;
    }

    /* 0x41A97F to 0x41A9D8: the kind's value decides the class */
    const int32_t kindValue = world::S4R_RecordValueOfKind(frame.toolKey, -1);
    const int32_t player = ChosenPlayer();
    const uint32_t valueOffset = static_cast<uint32_t>(kindValue) - kValueOffsetBase;
    const bool cellPathClass = valueOffset > kValueOffsetLast || (valueOffset >= kCellPathFirstOffset && valueOffset <= kCellPathLastOffset);

    /* 0x41A99F: the cell's byte 1 must equal the chosen player, otherwise nothing is added */
    if (cellPathClass) {
        const uint8_t cellByteOne = objects::CellInfoGrid()[4 * cell + 1];
        if (static_cast<int32_t>(cellByteOne) != player) {
            return;
        }
    }
    /* 0x41A9C7: ToolEntryList6::Add (x, y, kind, value = the chosen player, testOnly 0) */
    ToolList6()->Add(pointX, pointY, kindValue, player, 0);
}

/* 0x41A938 to 0x41A954 and the add of 0x41A8FA to 0x41A933: the key 0x1F5 or 0x1F6 */
void LowKindKey(PlacementFrame &frame, int32_t pointX, int32_t pointY) {
    const bool removes = frame.controlFlag != 0 || frame.toolKey == kLowKindKeyTwo || frame.shiftFlag != 0;
    if (removes) {
        ObjectCells()->RemoveObjectAt(pointX, pointY);
        if (frame.shiftFlag != 0) {
            RemoveToolEntriesAt(pointX, pointY);
        }
        return;
    }
    const int32_t kindValue = world::S4R_RecordValueOfKind(frame.toolKey, -1);
    ObjectCells()->AddObject(pointX, pointY, kindValue, 0);
}

/* the key path of the pair loop: the key picks the arm */
void ObjectEntryKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    switch (frame.toolKey) {
    case kLowKindKey:
    case kLowKindKeyTwo:
        LowKindKey(frame, pointX, pointY);
        break;
    case kRemoveAllKey:
        /* 0x41A9FE: the object, the list 6 entry (mode 0xFF) and the list 8 entry (force 0) */
        RemoveObjectAndToolEntriesAt(pointX, pointY);
        break;
    case kTableKey:
    case kRemoveRecordKey:
        TableKindKey(frame, cell, pointX, pointY);
        break;
    default:
        break;
    }
}

} // namespace

/* 0x4182F0 for the keys listed in the header */
int32_t CC_CDECL PlaceObjectEntries(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                    int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (toolKey != kLowKindKey && toolKey != kLowKindKeyTwo && toolKey != kRemoveAllKey && toolKey != kTableKey &&
        toolKey != kRemoveRecordKey) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, ObjectEntryKey);
    return -1;
}

} // namespace placement
} // namespace editor
