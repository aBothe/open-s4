/* PlacePickRecord.cpp - 0x4182F0 for the key 0x1A0 (see PlacePickRecord.hpp). Checked against the listing 0x418727 to
 * 0x418795 and 0x41873E to 0x41878F. The eax of each exit is the value of the last FindRecordIndexAt call (-1 before any),
 * as the listing leaves it; the caller reads it as a record index. */

#include "placement/PlacePickRecord.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "objects/ObjectRecordList.hpp"
#include "placement/PlacementFrame.hpp"
#include "placement/PlacementSetup.hpp"
#include "views/BrushSpiralPattern.hpp"

namespace editor {
namespace placement {

namespace {

constexpr int32_t kPickRecordKey = 0x1A0;

/* the radius of the brush pattern that this key fills after the setup (0x418733: push 7) */
constexpr int32_t kPickRecordRadius = 7;

/* 0x48DB00: the list of placed objects (ObjectRecordList) */
inline objects::ObjectRecordList *ObjectList() { return OriginalGlobal<objects::ObjectRecordList *>(0x48DB00); }

} // namespace

/* 0x4182F0 for the key 0x1A0 (see PlacePickRecord.hpp) */
int32_t CC_CDECL PlacePickRecord(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                 int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (toolKey != kPickRecordKey) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    views::BrushSpiralPattern::Fill(kPickRecordRadius, 0);

    int32_t index = -1; /* eax: the last FindRecordIndexAt result, -1 before the first */
    for (;;) {
        /* 0x41873E to 0x418750: the pair (dx, dy) is read as signed bytes and the pair pointer advances */
        const int32_t deltaX = static_cast<int8_t>(frame.pairPointer[0]);
        const int32_t deltaY = static_cast<int8_t>(frame.pairPointer[1]);
        frame.pairPointer += 2;

        /* 0x418750 to 0x41875A: with a spray flag, a (0, 0) pair ends the walk with the index so far */
        if (frame.stateDword != 0 && deltaX == 0 && deltaY == 0) {
            return index;
        }

        /* 0x418760 to 0x418772: the record at the point (the x argument is pushed last, so it is the first one) */
        index = ObjectList()->FindRecordIndexAt(static_cast<uint32_t>(mapX + deltaX), static_cast<uint32_t>(mapY + deltaY));

        /* 0x418777 to 0x418781: a (0, 0) pair ends the walk with the index found there */
        if (deltaX == 0 && deltaY == 0) {
            return index;
        }

        /* 0x418787 to 0x41878F: a found record ends the walk; otherwise the next pair is read */
        if (index >= 0) {
            return index;
        }
    }
}

} // namespace placement
} // namespace editor
