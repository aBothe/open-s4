/* PlacementSetup.cpp - the setup of 0x4182F0 (see PlacementSetup.hpp). Listing 0x4182F0 to 0x418474, checked instruction by
 * instruction. The footprint is the same code as the one of PlacementStroke.cpp (kept separate: that file is built and
 * verified and is not edited). */

#include "placement/PlacementSetup.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "editing/EditingRandomSequence.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectGlobals.hpp"
#include "views/BrushSpiralPattern.hpp"
#include "views/ViewGlobals.hpp"
#include "views/ViewStepPath.hpp"
#include "world/WorldBrushSupport.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace placement {

namespace {

/* 0x48DB44: the footprint pairs of a control stroke (the name is a guess from its use) */
inline uint8_t *FootprintBuffer() { return reinterpret_cast<uint8_t *>(uintptr_t(0x48DB44)); }

/* 0x4571AC: the ground value of the last left button cell; 1 when the cell is off the map or its ground is 0 */
inline int32_t &LastCellGround() { return OriginalGlobal<int32_t>(0x4571AC); }

/* 0x4899F0 (x) and 0x4858E0 (y): the last point of the stroke */
inline int32_t &LastPointX() { return OriginalGlobal<int32_t>(0x4899F0); }
inline int32_t &LastPointY() { return OriginalGlobal<int32_t>(0x4858E0); }

/* the footprint, 0x418356 to 0x4183D0: writes count (dx, dy) byte pairs to 0x48DB44 and the (0, 0) terminator. The first
 * draw is the bound (6 - count / 4, truncated toward zero); when it is nonzero, or count is not positive, only the
 * terminator is written. The half span is the arithmetic shift of span (listing 0x41838C). */
uint8_t *BuildFootprint(int32_t count, int32_t span) {
    uint8_t *buffer = FootprintBuffer();
    uint8_t *cursor = buffer;
    int32_t remaining = count;
    const int32_t bound = 6 - ((count + (count < 0 ? 3 : 0)) >> 2);

    if (editing::RandomSequence::NextBelow(static_cast<uint32_t>(bound)) == 0 && remaining > 0) {
        const int32_t half = span >> 1;
        do {
            /* the byte is (half - draw) cut to a byte; the subtraction is taken in int32_t first */
            const uint8_t firstByte =
                static_cast<uint8_t>(half - static_cast<int32_t>(editing::RandomSequence::NextBelow(static_cast<uint32_t>(span))));
            *cursor++ = firstByte;
            const uint8_t secondByte =
                static_cast<uint8_t>(half - static_cast<int32_t>(editing::RandomSequence::NextBelow(static_cast<uint32_t>(span))));
            *cursor++ = secondByte;
            /* the first byte gets half of the second one, rounded toward zero for a negative second byte (sub edx, sar 1) */
            const int32_t signedSecond = static_cast<int8_t>(secondByte);
            const int32_t adjustment = (signedSecond + (signedSecond < 0 ? 1 : 0)) >> 1;
            cursor[-2] = static_cast<uint8_t>(firstByte + adjustment);
            --remaining;
        } while (remaining != 0);
    }

    cursor[0] = 0;
    cursor[1] = 0;
    return buffer;
}

} // namespace

/* 0x4182F0 (setup part, see PlacementSetup.hpp). controlFlag (argument seven) is not read by the setup. */
PlacementFrame BeginPlacement(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                              int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    PlacementFrame frame;
    frame.mapX = mapX;
    frame.mapY = mapY;
    frame.toolKey = toolKey;
    frame.stateDword = stateDword;
    frame.controlFlag = controlFlag;
    frame.shiftFlag = shiftFlag;

    /* 0x4182F0 to 0x418337: the tool did not fail yet; keys 0xD3 to 0xD6 use radius 1 and set the trace flag (0x418311,
     * 0x418320). The original passes the flag as a dword read from the byte slot 0x54 (doubt in the report). */
    world::ToolFailed() = 0;
    frame.drawTrace = 0;
    int32_t radius = stateByteB;
    if (toolKey >= 0xD3 && toolKey <= 0xD6) {
        frame.drawTrace = 1;
        radius = 1;
    }
    views::BrushSpiralPattern::Fill(radius, frame.drawTrace);

    /* 0x41834F: the span of the footprint draws */
    const int32_t span = radius * 4 + 1;

    /* 0x418337 to 0x4183D0: the pairs are the step path buffer (0x48DB78), or the footprint of a control stroke whose key
     * is not 1 (0x48DB44). stateDword is argument five: 0x418343 reads it with two arguments pushed (listing 0x180 - 8). */
    frame.pairPointer = views::StepPathBuffer();
    if (stateDword != 0 && toolKey != 1) {
        frame.pairPointer = BuildFootprint(stateByteA, span);
    }

    /* 0x4183D5 to 0x418474: the left button cell, or the trace of a move; then the last point and the undo mark */
    frame.releaseFlag = 0;
    frame.noRoomCount = 0;
    frame.cellChangedMarker = 0;
    frame.markBufferClearPending = 0;
    if (leftButtonFlag != 0) {
        int32_t groundValue = 1;
        if (world::InMap(mapX, mapY)) {
            const int32_t cell = mapY * mapsupport::MapWidth() + mapX;
            const int32_t ground = objects::GroundGrid()[cell * 4];
            if (ground != 0) {
                groundValue = ground;
            }
        }
        LastCellGround() = groundValue;
        world::UndoLog()->Reset();
    } else if (frame.drawTrace != 0) {
        views::TraceStepPath(mapX, mapY, LastPointX(), LastPointY());
    }
    LastPointX() = mapX;
    LastPointY() = mapY;
    world::UndoLog()->MarkBufferedAtNextIndex();

    return frame;
}

} // namespace placement
} // namespace editor
