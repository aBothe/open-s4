/* MapCheckSlotCells.cpp - see MapCheckSlotCells.hpp. The walk uses the spiral of the editor (NextCellOffset, 0x4286C0), the
 * ground cells of 0x48DB18 (4 bytes per cell, bit 0x40 of byte 2) and the map width (0x4571A0). */
#include "mapcheck/MapCheckSlotCells.hpp"

#include <stdint.h>

#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/MapSettings.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectRecord.hpp"
#include "objects/ObjectRecordList.hpp"
#include "placement/PlacementToolLists.hpp"
#include "tools/NeighbourCells.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the number of cells of the spiral walk (0x420F2C: cmp ebx, 0x4E2) */
constexpr int32_t kStartWalkSteps = 0x4E2;

/* bit 0x40 of byte 2 of a ground cell: the cell is blocked for the walk (0x420F24) */
constexpr uint8_t kBlockedGroundFlag = 0x40;

/* the text of "%s %s\r\n" with the two shared buffers, as in the other problem blocks */
void AppendTwoTexts(MapCheckState &state) {
    state.Report.AppendFormatted("%s %s\r\n", application::LoadedStringBuffer(), dialogs::SharedCaptionBuffer());
}

/* the walk of 0x420EDC to 0x420F34 and 0x420F3A: true when a cell of the spiral (1250 steps from the start cell) is inside
 * the map and has no blocked ground flag. The listing's spiral is restarted by NextCellOffset(restart = 1), then one step
 * is taken per loop with restart = 0. */
bool FindsOpenCellAround(int32_t startColumn, int32_t startRow) {
    int32_t offsetColumn = 0;
    int32_t offsetRow = 0;
    tools::NextCellOffset(&offsetColumn, &offsetRow, 1);

    const int32_t mapWidth = mapsupport::MapWidth();
    const uint8_t *ground = objects::GroundGrid();
    for (int32_t step = 0; step < kStartWalkSteps; ++step) {
        tools::NextCellOffset(&offsetColumn, &offsetRow, 0);
        const int32_t column = startColumn + offsetColumn;
        const int32_t row = startRow + offsetRow;
        if (column < 0 || column >= mapWidth || row < 0 || row >= mapWidth)
            continue;
        const int32_t index = row * mapWidth + column;
        if ((ground[index * 4 + 2] & kBlockedGroundFlag) == 0)
            return true;
    }
    return false;
}

} // namespace

void CheckStartCellWalk(MapCheckState &state) {
    /* the start record: records[LastStartRecordIndex] of the building list (x at +0, y at +2) */
    const objects::ObjectRecord &start = world::BuildingList()->records[state.LastStartRecordIndex];
    const bool openCellFound = FindsOpenCellAround(start.x, start.y);

    /* 0x420F3C to 0x420FE4: one player with value 3 and an open start cell: problem 0x334 */
    if (state.PlayersWithValueThree == 1 && openCellFound) {
        mainwindow::LoadTextBuffers(0x1A5, 0x334, 0);
        AppendTwoTexts(state);
        ++state.ProblemCount;
    }
}

void CheckSlotCellsAndRecords(MapCheckState &state) {
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();

    /* 0x420FE8 to 0x42109A: the second byte of cell (column 1, row 0) (0x424CC0). Problem 0x1A9 when it is not 1 and the
     * mode bit ModeMapTypeB is set, or when it is 2 and the bit is clear. */
    const bool modeMapTypeB =
        (mainwindow::ConfirmedMapSettings().modeFlags & mainwindow::MapSettings::ModeMapTypeB) != 0;
    const uint32_t secondByte = setup.CellSecondByte(1, 0);
    if ((secondByte != 1 && modeMapTypeB) || (secondByte == 2 && !modeMapTypeB)) {
        mainwindow::LoadTextBuffers(0x1A5, 0x1A9, 0);
        AppendTwoTexts(state);
        ++state.ProblemCount;
    }

    /* 0x4210C2 to 0x4210F6: the first byte of the cells of column 1, row by row. The first nonzero one is reported (0x1DD)
     * and the loop ends there. */
    const int32_t rowCount = setup.RowCount();
    for (int32_t row = 0; row < rowCount; ++row) {
        if (setup.CellFirstByte(1, row) != 0) {
            mainwindow::LoadTextBuffers(0x1A5, 0x1DD, 0);
            AppendTwoTexts(state);
            ++state.ProblemCount;
            break;
        }
    }

    /* 0x421195 to 0x42129A: the record of kind 1 and the tool value 1 must agree (and agree with each other); each slot must
     * match them. The first slot that does not match is reported (0x1AB) and the check ends there. */
    objects::ObjectRecordList *records = world::BuildingList();
    tools::ToolEntryList6 *toolList = placement::ToolList6();
    const bool recordOfKindOne = records->HasRecordOfKind(1);
    const int32_t toolValueOne = toolList->HasValue(1);
    const int32_t slotCount = setup.SlotCount();
    for (int32_t slot = 1; slot <= slotCount; ++slot) {
        const bool recordOfKind = records->HasRecordOfKind(slot);
        const int32_t toolValue = toolList->HasValue(slot);
        if (recordOfKind != recordOfKindOne || toolValue != toolValueOne || toolValueOne != static_cast<int32_t>(recordOfKindOne)) {
            mainwindow::LoadTextBuffers(0x1A5, 0x1AB, 0);
            AppendTwoTexts(state);
            ++state.ProblemCount;
            break;
        }
    }
}

} // namespace mapcheck
} // namespace editor
