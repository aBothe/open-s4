/* PlacementGroundFlagKeys.cpp - the key paths of 0x4182F0 for the ground flag keys 0xF4 and 0xF5 (see
 * PlacementGroundFlagKeys.hpp). The ground record is four bytes per cell (0x48DB18: byte 1 the ground type, byte 2 the flags:
 * 0x40 dark land, 0x20 the key 0xF5's bit); the cell record is four bytes per cell (0x48DB1C: byte 0 the owner, byte 2 with
 * bit 8 the blocked bit). */

#include "placement/PlacementGroundFlagKeys.hpp"

#include <stdint.h>

#include "objects/ObjectGlobals.hpp"
#include "placement/PlacementToolLists.hpp"
#include "tools/NeighbourCells.hpp"
#include "world/WorldBrushSupport.hpp"

namespace editor {
namespace placement {

namespace {

/* the undo tags of the changes of these paths: 0xD for the dark land, 0xE for the flag byte of 0xF5 */
constexpr uint32_t kDarkLandUndoTag = 0xD;
constexpr uint32_t kFlagByteUndoTag = 0xE;

/* the bits of the ground record's byte 2 */
constexpr uint8_t kDarkLandBit = 0x40;
constexpr uint8_t kFlagBit = 0x20;

/* bit 8 of the cell record's byte 2: the blocked bit (the gate of 0x418F41) */
constexpr uint8_t kBlockedBit = 8;

/* 0x419196 to 0x4191A9 and 0x41918E: the ground type of the cell allows the dark land when its table value has no bit 0x10
 * (0x485130) and the type is not 0x20 to 0x23 */
bool GroundAllowsDarkLand(uint8_t groundType) {
    if ((tools::GroundTypeFlagByte(groundType) & 0x10) != 0) {
        return false;
    }
    return groundType < 0x20 || groundType > 0x23;
}

} // namespace

/* 0x41915E to 0x419211 (see the header) */
void PlaceDarkLandKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    uint8_t *cellRecord = objects::CellInfoGrid() + 4 * cell;
    uint8_t *groundRecord = objects::GroundGrid() + 4 * cell;

    /* 0x41915E to 0x419168: a blocked cell is left alone */
    if ((cellRecord[2] & kBlockedBit) != 0) {
        return;
    }

    /* 0x41916E to 0x4191AB: the dark land of the point; a shift or control key takes it off, else the ground type decides */
    uint8_t darkLand = 0;
    if (frame.shiftFlag == 0 && frame.controlFlag == 0) {
        darkLand = GroundAllowsDarkLand(groundRecord[1]) ? 1 : 0;
    }

    /* 0x4191B7 to 0x4191D8: the change is recorded (tag 0xD, the new value) when the dark bit differs from it. The original
     * stores the value as a byte and reads the dword back (0x4191B7); only the low byte is defined, see the report */
    const uint8_t darkBitSet = (groundRecord[2] & kDarkLandBit) != 0 ? 1 : 0;
    if (darkBitSet != darkLand) {
        objects::RecordChange(static_cast<uint32_t>(cell), kDarkLandUndoTag, darkLand);
    }

    /* 0x4191DD to 0x4191E9: the engine sets the dark land of the point (IGfxEngine::SetDarkLand, stdcall, engine first) */
    world::SetDarkLand()(world::Engine(), pointX, pointY, darkLand);

    /* 0x4191ED to 0x419211: a cell with an owner loses the object of the point (MapObjectCells::RemoveObject, flag = dark) */
    if (cellRecord[0] == 0) {
        return;
    }
    ObjectCells()->RemoveObject(pointX, pointY, darkLand);
}

/* 0x419216 to 0x419260 (see the header) */
void PlaceFlagBitKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    (void)pointX;
    (void)pointY;
    uint8_t *groundRecord = objects::GroundGrid() + 4 * cell;

    /* 0x419216 to 0x419231: the flag byte is recorded (tag 0xE) before it changes */
    objects::RecordChange(static_cast<uint32_t>(cell), kFlagByteUndoTag, groundRecord[2]);

    /* 0x419231 to 0x41924C: without shift and control the bit is set, else cleared (0xDF) */
    if (frame.shiftFlag == 0 && frame.controlFlag == 0) {
        groundRecord[2] = static_cast<uint8_t>(groundRecord[2] | kFlagBit);
    } else {
        groundRecord[2] = static_cast<uint8_t>(groundRecord[2] & ~kFlagBit);
    }
}

} // namespace placement
} // namespace editor
