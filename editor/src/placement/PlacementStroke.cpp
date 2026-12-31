/* PlacementStroke.cpp - 0x4182F0 for the tool keys listed in PlacementStroke.hpp. Listing: 0x4182F0 to 0x4186CD (setup and
 * the compare chain), the paths 0x41AB45 (keys 1 and 2), 0x41AC40 (keys 0x3EA, 0x3EB, 0x3EC, 0x3EE) and 0x41ACE4 (keys 0x3E9,
 * 0x3EF). Each path returns -1 at every exit. */

#include "placement/PlacementStroke.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "placement/PlacementShared.hpp"
#include "editing/EditingRandomSequence.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectRecordList.hpp"
#include "settings/EditorSettings.hpp"
#include "tools/ToolEntryList6.hpp"
#include "views/BrushSpiralPattern.hpp"
#include "views/ViewGlobals.hpp"
#include "views/ViewStepPath.hpp"
#include "world/WorldBrushSupport.hpp"
#include "world/WorldMapGlobals.hpp"
#include "world/WorldRecords.hpp"

namespace editor {
namespace placement {

namespace {

/* 0x48DB44: the footprint pairs of a control stroke (name is a guess from its use) */
inline uint8_t *FootprintBuffer() { return reinterpret_cast<uint8_t *>(OriginalAddress(uintptr_t(0x48DB44))); }


/* 0x4899F0 and 0x4858E0: the last point of the stroke (x and y) */
inline int32_t &LastPointX() { return OriginalGlobal<int32_t>(0x4899F0); }
inline int32_t &LastPointY() { return OriginalGlobal<int32_t>(0x4858E0); }

/* 0x48DB00: the list of placed objects (ObjectRecordList) */
inline objects::ObjectRecordList *ObjectRecords() { return OriginalGlobal<objects::ObjectRecordList *>(0x48DB00); }

/* 0x46CE54: the editor settings object (the cursor picture); may be null */
inline settings::EditorSettings *CursorSettings() { return OriginalGlobal<settings::EditorSettings *>(0x46CE54); }

/* the footprint of a control stroke, 0x418356 to 0x4183D0 (a helper of the setup, not an original function): writes count
 * (dx, dy) pairs of bytes to 0x48DB44, each offset drawn with RandomSequence::NextBelow over the span, then the (0, 0)
 * terminator. The count is stateByteA. Returns the start of the buffer. When the first draw (the bound) is nonzero or the
 * count is not positive, only the terminator is written. */
uint8_t *BuildFootprint(int32_t count, int32_t span) {
    uint8_t *buffer = FootprintBuffer();
    uint8_t *cursor = buffer;
    int32_t remaining = count;
    const int32_t bound = 6 - ((count + (count < 0 ? 3 : 0)) >> 2);

    if (editing::RandomSequence::NextBelow(static_cast<uint32_t>(bound)) == 0 && remaining > 0) {
        const int32_t half = span >> 1;
        do {
            /* the byte of the original is (half - draw) truncated to a byte; the subtraction is taken in int32_t and cut */
            const uint8_t firstByte =
                static_cast<uint8_t>(half - static_cast<int32_t>(editing::RandomSequence::NextBelow(static_cast<uint32_t>(span))));
            *cursor++ = firstByte;
            const uint8_t secondByte =
                static_cast<uint8_t>(half - static_cast<int32_t>(editing::RandomSequence::NextBelow(static_cast<uint32_t>(span))));
            *cursor++ = secondByte;
            /* the first byte is corrected by half of the second one, rounded toward zero for a negative second byte */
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

/* 0x41AB45 (keys 1 and 2; the caller passes the pairs it chose in the setup; returns -1). Key 1 without control places a
 * building; otherwise the records of the pairs are removed while the left button is down. */
int32_t PlaceBuildingOrRemoveRecords(int32_t mapX, int32_t mapY, int32_t toolKey, uint8_t *pairs, int32_t stateDword,
                                     int32_t controlFlag, int32_t leftButtonFlag) {
    views::BrushSpiralPattern::Fill(7, 0);
    const int32_t party = world::SelectedParty();
    const uint32_t slotValue = mapsupport::RandomMapSetup::Instance().SlotFirstValue(party);
    if (slotValue == 0xFF) {
        settings::EditorSettings *settings = CursorSettings();
        if (settings != nullptr) {
            settings->BeginFilledCopy();
        }
        return -1;
    }

    if (controlFlag == 0 && toolKey == 1) {
        const int32_t variant = world::S4R_RecordValueOfKind(toolKey, -1);
        ObjectRecords()->PlaceBuilding(mapX, mapY, variant, static_cast<int32_t>(slotValue), party, 0);
        ObjectRecords()->ClearCounter180C();
        return -1;
    }

    if (leftButtonFlag == 0) {
        ObjectRecords()->ClearCounter180C();
        return -1;
    }

    /* the loop of 0x41ABE0: one (dx, dy) pair per run; a zero pair ends it, and so does a stroke with stateDword set when the
     * pair is zero; a nonzero result of RemoveRecordAt ends it too */
    objects::ObjectRecordList *records = ObjectRecords();
    for (;;) {
        const uint8_t rawX = pairs[0];
        const uint8_t rawY = pairs[1];
        pairs += 2;
        const bool zeroPair = rawX == 0 && rawY == 0;
        if (stateDword != 0 && zeroPair) {
            break;
        }
        const int32_t deltaX = static_cast<int8_t>(rawX);
        const int32_t deltaY = static_cast<int8_t>(rawY);
        if (records->RemoveRecordAt(mapX + deltaX, mapY + deltaY, 0) != 0) {
            break;
        }
        if (zeroPair) {
            break;
        }
    }
    records->ClearCounter180C();
    return -1;
}

/* 0x41AC40 (keys 0x3EA, 0x3EB, 0x3EC and 0x3EE; returns -1). Without control, and not for key 0x3EE, one tool entry is added
 * at the point. Otherwise the entries of the pairs are removed (mode 1) with the same loop as 0x41AC8F. */
int32_t PathToolEntries(int32_t mapX, int32_t mapY, int32_t toolKey, uint8_t *pairs, int32_t stateDword, int32_t controlFlag) {
    views::BrushSpiralPattern::Fill(6, 0);
    if (toolKey != 0x3EE && controlFlag == 0) {
        const int32_t kind = world::S4R_RecordValueOfKind(toolKey, -1);
        world::SettlerList()->Add(mapX, mapY, kind, world::SelectedParty(), 0);
        return -1;
    }

    /* 0x41AC8F: the drag loop; a zero pair ends it (stateDword set: the zero pair ends it before the removal) */
    for (;;) {
        const uint8_t rawX = pairs[0];
        const uint8_t rawY = pairs[1];
        pairs += 2;
        const bool zeroPair = rawX == 0 && rawY == 0;
        if (stateDword != 0 && zeroPair) {
            break;
        }
        world::SettlerList()->RemoveEntry(mapX + static_cast<int8_t>(rawX), mapY + static_cast<int8_t>(rawY), 1);
        if (zeroPair) {
            break;
        }
    }
    return -1;
}

/* 0x41ACE4 (keys 0x3E9 and 0x3EF; returns -1). Without control, and not for key 0x3EF, a tool entry of the selected tool's
 * kind (the original always adds 0xCC, the war machine; the added cart tool shares the key) is added at
 * the point (the slot value is read first and not used). Otherwise the entries of the pairs are removed (mode 2) with the loop
 * of 0x41AD3D. */
int32_t PathWalkEntries(int32_t mapX, int32_t mapY, int32_t toolKey, uint8_t *pairs, int32_t stateDword, int32_t controlFlag) {
    views::BrushSpiralPattern::Fill(3, 0);
    if (toolKey != 0x3EF && controlFlag == 0) {
        const int32_t party = world::SelectedParty();
        (void)mapsupport::RandomMapSetup::Instance().SlotFirstValue(party);
        world::SettlerList()->Add(mapX, mapY, world::S4R_RecordValueOfKind(toolKey, -1), party, 0);
        return -1;
    }

    /* 0x41AD3D: the walk loop; the same early exit as the drag loop */
    for (;;) {
        const uint8_t rawX = pairs[0];
        const uint8_t rawY = pairs[1];
        pairs += 2;
        const bool zeroPair = rawX == 0 && rawY == 0;
        if (stateDword != 0 && zeroPair) {
            break;
        }
        world::SettlerList()->RemoveEntry(mapX + static_cast<int8_t>(rawX), mapY + static_cast<int8_t>(rawY), 2);
        if (zeroPair) {
            break;
        }
    }
    return -1;
}

} // namespace

/* 0x4182F0 (cdecl, nine stack arguments: mapX, mapY, toolKey (ebx), stateByteB, stateDword, stateByteA, controlFlag,
 * leftButtonFlag, shiftFlag; the caller pops 0x24; returns eax = -1 for the listed keys, 0 for other keys, which are not
 * ported). */
int32_t CC_CDECL PlaceStroke(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                             int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    (void)shiftFlag;

    /* setup (0x4182F0 to 0x418337): the tool did not fail yet */
    world::ToolFailed() = 0;

    /* the brush radius and the flag of the pattern: keys 0xD3 to 0xD6 use radius 1 and set the flag (never for the keys
     * of this file, which are all outside that range) */
    int32_t drawTrace = 0;
    int32_t radius = stateByteB;
    if (toolKey >= 0xD3 && toolKey <= 0xD6) {
        drawTrace = 1;
        radius = 1;
    }
    views::BrushSpiralPattern::Fill(radius, drawTrace);

    /* 0x41834F: the span of the draws of the footprint */
    const int32_t span = radius * 4 + 1;

    /* 0x418337 to 0x4183D0: the pairs are the step path buffer, or the footprint for a control stroke that is not key 1 */
    uint8_t *pairs = views::StepPathBuffer();
    /* stateDword is the spray switch: 0x418343 reads [esp+0x180] with the two arguments of 0x426560 still pushed, so it is
     * argument five, not the control flag */
    if (stateDword != 0 && toolKey != 1) {
        pairs = BuildFootprint(stateByteA, span);
    }

    /* 0x4183D5 to 0x418474: the left button cell, or the trace of a move, then the marks of the stroke */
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
    } else if (drawTrace != 0) {
        views::TraceStepPath(mapX, mapY, LastPointX(), LastPointY());
    }
    LastPointX() = mapX;
    LastPointY() = mapY;
    world::UndoLog()->MarkBufferedAtNextIndex();

    /* the compare chain of 0x4186CD: the three paths of this file */
    if (toolKey == 1 || toolKey == 2) {
        return PlaceBuildingOrRemoveRecords(mapX, mapY, toolKey, pairs, stateDword, controlFlag, leftButtonFlag);
    }
    if (toolKey == 0x3E9 || toolKey == 0x3EF) {
        return PathWalkEntries(mapX, mapY, toolKey, pairs, stateDword, controlFlag);
    }
    if (toolKey == 0x3EA || toolKey == 0x3EB || toolKey == 0x3EC || toolKey == 0x3EE) {
        return PathToolEntries(mapX, mapY, toolKey, pairs, stateDword, controlFlag);
    }
    return 0;
}

} // namespace placement
} // namespace editor
