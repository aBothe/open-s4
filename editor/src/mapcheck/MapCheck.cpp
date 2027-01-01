/* MapCheck.cpp - the map check of the editor (0x420480), see MapCheck.hpp. The entry part (0x420480 to 0x4206CE) builds the two
 * region grids and writes the report header; the parts that follow run in the order of the listing's address ranges:
 *   0x4206CF to 0x420B5D  MapCheckRecordCounts.cpp   CountToolRecordsForPlayers
 *   0x420B63 to 0x420EA6  MapCheckStartChecks.cpp    CheckFirstGridAndStartPositions
 *   0x420EA7 to 0x420FE7  MapCheckSlotCells.cpp      CheckStartCellWalk
 *   0x420FE8 to 0x42129D  MapCheckSlotCells.cpp      CheckSlotCellsAndRecords
 *   0x42129E to 0x4217AE  MapCheckVictory.cpp        CheckVictoryConditionParts
 *   0x4217AF to 0x421DDB  MapCheckStartDistance.cpp  CheckPlayerStartDistances
 *   0x421DDC to 0x422003  MapCheckLateChecks.cpp     CheckBuildingRegionLabels
 *   0x422004 to 0x422882  MapCheckLateChecks.cpp     CheckLateSections
 *   0x422883 to 0x423DBC  MapCheckSummary.cpp        ReportPlayerSummaries (grids released, closing lines)
 * The original's grids are not freed on the -1 exit at 0x423DA2 (the early jumps at 0x42050D and 0x4205A5), as before. */
#include "mapcheck/MapCheck.hpp"

#include <stdint.h>
#include <stdio.h>

#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mapcheck/MapCheckLateChecks.hpp"
#include "mapcheck/MapCheckRecordCounts.hpp"
#include "mapcheck/MapCheckReport.hpp"
#include "mapcheck/MapCheckStartChecks.hpp"
#include "mapcheck/MapCheckStartDistance.hpp"
#include "mapcheck/MapCheckState.hpp"
#include "mapcheck/MapCheckSlotCells.hpp"
#include "mapcheck/MapCheckSummary.hpp"
#include "mapcheck/MapCheckVictory.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the caption and the two texts of the report header (0x420633: LoadText(0x1C7, 0x1C8, 0x1C9)) */
constexpr uint32_t kHeaderCaptionTextId = 0x1C7;
constexpr uint32_t kHeaderFirstTextId = 0x1C8;
constexpr uint32_t kHeaderSecondTextId = 0x1C9;

/* the string at 0x46C040 that the header prints as its third %s (an editor global, empty when the check starts) */
constexpr uintptr_t kHeaderEmptyStringAddress = 0x46C040;

/* 0x420633 to 0x420666 (the sprintf of the header): "%s\r\n\r\n%s %d\r\n%s %d\r\n\r\n" with the caption buffer, the shared caption
 * buffer, the region count of the first grid, the string at 0x46C040 and the region count of the second grid. The header is
 * appended only in mode 0 (0x420665: the mode test), so the formatting is skipped otherwise: it has no other effect. */
void WriteReportHeader(MapCheckState &state) {
    mainwindow::LoadTextBuffers(kHeaderCaptionTextId, kHeaderFirstTextId, kHeaderSecondTextId);
    char header[MapCheckReport::kLineBytes];
    util::FormatText(header, "%s\r\n\r\n%s %d\r\n%s %d\r\n\r\n", application::LoadedStringBuffer(), dialogs::SharedCaptionBuffer(),
            state.Grids.First->Count, application::StringGlobal(kHeaderEmptyStringAddress), state.Grids.Second->Count);
    state.Report.AppendUnlessCountOnly(header);
}

} // namespace

/* 0x420480 (cdecl, two stack arguments: the report (the text is appended to it) and the mode; ret; returns eax: the problem count
 * (MapCheckState::ProblemCount), or -1 when a region grid cannot be allocated or initialised) */
int32_t CC_CDECL S4R_CheckMap(msvc6::MsvcString *report, int32_t mode) {
    MapCheckState state(report, mode);

    /* 0x4204D2 to 0x420619: the two grids. The original keeps them on this exit (no release), and so does this one. */
    if (!state.Grids.Build())
        return -1;

    /* 0x42055D: the first grid's region count, read by the start checks at 0x420B63 */
    state.FirstGridRegionCount = state.Grids.First->Count;

    /* 0x42061C to 0x4206CB: the header (mode 0 only) */
    WriteReportHeader(state);

    CountToolRecordsForPlayers(state);
    CheckFirstGridAndStartPositions(state);
    CheckStartCellWalk(state);
    CheckSlotCellsAndRecords(state);
    CheckVictoryConditionParts(state);
    CheckPlayerStartDistances(state);
    CheckBuildingRegionLabels(state);
    CheckLateSections(state, state.SectionProblemCount);
    ReportPlayerSummaries(state);

    return state.ProblemCount;
}

} // namespace mapcheck
} // namespace editor
