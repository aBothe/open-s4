/* MapCheckStartDistance.cpp - see MapCheckStartDistance.hpp. Frame slots of the block (E0 = the stack pointer at the body of
 * 0x420480, the esp depth is 0 at every loop head of the block):
 *   E0+0x18 player p, E0+0x1C hasRecordOrStart, E0+0x20 row offset, E0+0x24 problem flag (in the distance check: the start
 *   column C of the player), E0+0x28 column offset, E0+0x2C start kind, E0+0x30 nearest distance, E0+0x38 spiral cell limit,
 *   E0+0x3C start row R. The C++ keeps these in locals and parameters.
 * The spiral (NextCellOffset, 0x4286C0) advances only after an accepted cell; a cell outside the map is counted but does not
 * advance it, so the same offsets are tried again (kept: bug of the original). */
#include "mapcheck/MapCheckStartDistance.hpp"

#include <stdint.h>
#include <stdio.h>

#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mapcheck/MapCheckReport.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectRecordList.hpp"
#include "tools/NeighbourCells.hpp"
#include "world/WorldMapGlobals.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the caption text (0x1A5) and the problem text (0x1B3, a format with the player number) of the start problems */
constexpr uint32_t kCaptionTextId = 0x1A5;
constexpr uint32_t kStartProblemTextId = 0x1B3;

/* the first value of a player without a start kind (0xFF); the checks treat it as 0 */
constexpr uint32_t kNoStartKind = 0xFF;
/* the start kind 3: the owner test passes and the spiral has one cell (meaning of the value: a start kind, per the listing) */
constexpr uint32_t kStartKind = 3;
/* the start kind 2, which the second group of ground kinds needs (meaning not known) */
constexpr uint32_t kSecondStartKind = 2;
/* the ground kind that fits every start kind (0x10; meaning not known) */
constexpr uint8_t kOpenGroundKind = 0x10;

/* the spiral's cell limit: 70 cells for a player without record or start kind 3, one cell otherwise */
constexpr int32_t kSpiralCellsWithoutRecord = 0x46;
constexpr int32_t kSpiralCellsWithRecord = 1;

/* the nearest start of another player below this distance (in cells) is a problem (0x421C96: cmp edi, 0x32) */
constexpr int32_t kMinimumStartDistance = 0x32;

/* the text of a start problem: the caption, a space, then the problem text formatted with the player number, then CRLF. The
 * three blocks of 0x420480 that report a start problem (0x421973, 0x421A78, 0x421C9F) append the same text and count one problem. */
void ReportStartProblem(MapCheckState &state, int32_t player) {
    mainwindow::LoadTextBuffers(kCaptionTextId, kStartProblemTextId, 0);
    char problemText[MapCheckReport::kLineBytes];
    util::FormatText(problemText, dialogs::SharedCaptionBuffer(), player);
    state.Report.AppendFormatted("%s %s\r\n", application::LoadedStringBuffer(), problemText);
    ++state.ProblemCount;
}

/* 0x4218D8 to 0x4218F8: the ground kind of the cell against the start kind. The kinds 0x14, 0x40 and 0x41 fit only start kind 2. */
bool GroundKindFitsStartKind(uint8_t groundKind, uint32_t startKind) {
    if (groundKind == kOpenGroundKind || startKind == kStartKind)
        return true;
    const bool needsSecondStartKind = groundKind == 0x14 || groundKind == 0x41 || groundKind == 0x40;
    return needsSecondStartKind && startKind == kSecondStartKind;
}

/* 0x4218FA to 0x421935: the owner byte of the cell (CellInfo byte 1) against the player. With start kind 3 the owner is taken to be
 * the player, so it always fits. Otherwise an owner of the player fits when the player has a record or start kind (hasRecordOrStart);
 * an owner of nobody (0) fits when the player has neither; any other owner is a problem. */
bool OwnerFitsPlayerStart(uint8_t owner, int32_t player, uint32_t startKind, bool hasRecordOrStart) {
    if (startKind == kStartKind)
        return true;
    if (owner == player)
        return hasRecordOrStart;
    return owner == 0 && !hasRecordOrStart;
}

/* the whole part of the square root of a value of zero or more. The original takes fsqrt and truncates with ftol (0x44455C), which
 * gives the same whole part as this integer search. */
int32_t WholeSquareRoot(int32_t value) {
    int32_t root = 0;
    while ((root + 1) * (root + 1) <= value)
        ++root;
    return root;
}

/* 0x421BAB to 0x421C96: the distance from the start (startColumn, startRow) to the start of every other player q != player: the
 * squared differences of the rows and columns, rooted whole. The least distance starts at the map width (0x421BCB) and a least
 * distance below kMinimumStartDistance is a problem. */
void CheckNearestStartDistance(MapCheckState &state, int32_t player, int32_t startColumn, int32_t startRow) {
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    int32_t nearestDistance = mapsupport::MapWidth();
    const int32_t slotCount = setup.SlotCount();
    for (int32_t other = 1; other <= slotCount; ++other) {
        if (other == player)
            continue;
        const int32_t rowDifference = static_cast<int32_t>(setup.SlotThirdValue(other)) - startRow;
        const int32_t columnDifference = static_cast<int32_t>(setup.SlotSecondValue(other)) - startColumn;
        const int32_t distance = WholeSquareRoot(rowDifference * rowDifference + columnDifference * columnDifference);
        if (distance < nearestDistance)
            nearestDistance = distance;
    }
    if (nearestDistance < kMinimumStartDistance)
        ReportStartProblem(state, player);
}

/* 0x4217CB to 0x421DC4: the checks of one player (the body of the outer loop). */
void CheckPlayerStart(MapCheckState &state, int32_t player) {
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    const bool hasRecordOfKind = world::BuildingList()->HasRecordOfKind(player);
    const uint32_t firstValue = setup.SlotFirstValue(player);
    const uint32_t startKind = firstValue == kNoStartKind ? 0 : firstValue;
    const bool hasRecordOrStart = hasRecordOfKind || startKind == kStartKind;
    const int32_t spiralCellLimit = hasRecordOrStart ? kSpiralCellsWithRecord : kSpiralCellsWithoutRecord;

    /* 0x421825: the spiral restarts with both offsets at 0 (0x4286C0 with restart 1) */
    int32_t columnOffset = 0;
    int32_t rowOffset = 0;
    tools::NextCellOffset(&columnOffset, &rowOffset, 1);
    const int32_t startColumn = static_cast<int32_t>(setup.SlotSecondValue(player));
    const int32_t startRow = static_cast<int32_t>(setup.SlotThirdValue(player));

    /* 0x42186B to 0x421968: the spiral, one cell per step until the limit */
    const int32_t mapWidth = mapsupport::MapWidth();
    const uint8_t *cellInfo = objects::CellInfoGrid();
    const uint8_t *groundGrid = objects::GroundGrid();
    const uint8_t *cellFlags = world::CellFlags();
    bool problemReported = false;
    for (int32_t cellStep = 0; cellStep < spiralCellLimit; ++cellStep) {
        const int32_t column = startColumn + columnOffset;
        const int32_t row = startRow + rowOffset;
        if (column < 0 || column >= mapWidth || row < 0 || row >= mapWidth)
            continue; /* bug of the original kept: the spiral does not advance here */
        const int32_t index = row * mapWidth + column;
        const uint8_t groundKind = groundGrid[index * 4 + 1];
        const uint8_t owner = cellInfo[index * 4 + 1];
        const bool cellRefused = cellInfo[index * 4 + 2] != 0 || cellFlags[index] != 0 ||
                                 !GroundKindFitsStartKind(groundKind, startKind) ||
                                 !OwnerFitsPlayerStart(owner, player, startKind, hasRecordOrStart);
        if (cellRefused) {
            ReportStartProblem(state, player);
            problemReported = true;
            break;
        }
        tools::NextCellOffset(&columnOffset, &rowOffset, 0);
    }

    /* 0x421BAB: the distance check runs only without a record or start kind and when the spiral reported nothing */
    if (hasRecordOrStart || problemReported)
        return;
    CheckNearestStartDistance(state, player, startColumn, startRow);
}

} // namespace

void CheckPlayerStartDistances(MapCheckState &state) {
    /* 0x4217AF to 0x421DDB: the outer loop, player = 1 .. SlotCount */
    const int32_t slotCount = mapsupport::RandomMapSetup::Instance().SlotCount();
    for (int32_t player = 1; player <= slotCount; ++player)
        CheckPlayerStart(state, player);
}

} // namespace mapcheck
} // namespace editor
