/* MapCheckSummary.cpp - see MapCheckSummary.hpp. The object counts are the list 6 counts of MapCheckRecordCounts.cpp, the cell
 * counts the list 8 counts. E0-relative frame offsets are in the comments (E0 = the stack pointer at the body of 0x420480). The
 * listing's word arithmetic is kept: every count is a zero-extended 16-bit word, the sums are 32-bit. */
#include "mapcheck/MapCheckSummary.hpp"

#include <stdint.h>
#include <string.h>

#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectRecordList.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the text of player 1 (player p has 0x173 + p - 1 for p = 1 .. 8) */
constexpr uint32_t kFirstPlayerNameId = 0x173;
constexpr int32_t kPlayerNameCount = 8;

/* the name of the current player: the listing copies the text into E0 + 0x458, which is followed by the object counts at E0 + 0x558.
 * Names longer than this are cut here; the original would run into the counts (not reached by the game's texts, as far as known). */
constexpr size_t kPlayerNameBytes = 0x100;

/* the first value of a slot: 0xFF is no start, 3 is a start (the player is skipped) */
constexpr uint32_t kSlotFirstValueNone = 0xFF;
constexpr uint32_t kSlotFirstValueStart = 3;

/* the frame offsets and strides of the two counter tables (MapCheckRecordCounts.cpp): object counts at 0x558 + 2 * (67 * p + id),
 * cell counts at 0xA10 + 2 * (43 * p + id) */
constexpr int32_t kObjectCountFrameOffset = 0x558;
constexpr int32_t kObjectCountStride = 67;
constexpr int32_t kCellCountFrameOffset = 0xA10;
constexpr int32_t kCellCountStride = 43;

/* the text of the prefix of every problem line (0x1A6, the "%s " before the line) */
constexpr uint32_t kPrefixTextId = 0x1A6;

/* the texts of the closing lines */
constexpr uint32_t kProblemHeaderTextId = 0x1BF;
constexpr uint32_t kNoProblemTextId = 0x1C2;
constexpr uint32_t kProblemsFoundTextId = 0x1BE;

/* the format text of the problem lines that take the first text as their format (0x1DB) */
constexpr uint32_t kLoadedFormatTextId = 0x1DB;

/* the object count of record id of player p (the listing's word at E0 + 0x558 + 2 * (67 * p + id)) */
int32_t ObjectCount(MapCheckState &state, int32_t player, int32_t recordId) {
    return state.Words.At(kObjectCountFrameOffset + 2 * (kObjectCountStride * player + recordId));
}

/* the cell count of item id of player p (the listing's word at E0 + 0xA10 + 2 * (43 * p + id)) */
int32_t CellCount(MapCheckState &state, int32_t player, int32_t itemId) {
    return state.Words.At(kCellCountFrameOffset + 2 * (kCellCountStride * player + itemId));
}

/* the sum of the object counts of the ids first to last (the listing adds them as 32-bit values) */
int32_t SumObjectCounts(MapCheckState &state, int32_t player, int32_t firstRecordId, int32_t lastRecordId) {
    int32_t sum = 0;
    for (int32_t recordId = firstRecordId; recordId <= lastRecordId; ++recordId)
        sum += ObjectCount(state, player, recordId);
    return sum;
}

/* the name of the player: the text of its LoadText (0x173 + p - 1, for p up to 8; for the others the text already in the buffer
 * is copied, as the listing does) */
void CopyPlayerName(int32_t player, char (&name)[kPlayerNameBytes]) {
    if (player >= 1 && player <= kPlayerNameCount)
        mainwindow::LoadTextBuffers(kFirstPlayerNameId + static_cast<uint32_t>(player - 1), 0, 0);
    const char *loaded = application::LoadedStringBuffer();
    strncpy(name, loaded, kPlayerNameBytes - 1);
    name[kPlayerNameBytes - 1] = '\0';
}

/* the prefix of a problem line: LoadText(0x1A6, secondTextId, thirdTextId), then "%s " of the prefix text. The second and third
 * texts stay in their buffers for the line that follows. */
void AppendProblemPrefix(MapCheckState &state, uint32_t secondTextId, uint32_t thirdTextId) {
    mainwindow::LoadTextBuffers(kPrefixTextId, secondTextId, thirdTextId);
    state.Report.AppendFormatted("%s ", application::LoadedStringBuffer());
}

/* a problem line whose format is the second text: sprintf(second text, name, count, value), then "\r\n" */
void AppendFormatProblemLine(MapCheckState &state, const char *name, int32_t count, int32_t value) {
    state.Report.AppendFormatted(dialogs::SharedCaptionBuffer(), name, count, value);
    state.Report.Append("\r\n");
    ++state.SectionProblemCount;
}

/* a problem line whose format is the second text and whose argument is the third text: sprintf(second text, name, count, third
 * text, value), then "\r\n" */
void AppendThirdTextProblemLine(MapCheckState &state, const char *name, int32_t count, int32_t value) {
    state.Report.AppendFormatted(dialogs::SharedCaptionBuffer(), name, count, mainwindow::ThirdTextBuffer(), value);
    state.Report.Append("\r\n");
    ++state.SectionProblemCount;
}

/* a problem line whose format is the text 0x1DB, loaded here with the second and third texts as its arguments: sprintf(0x1DB,
 * name, count, second text, third text, value), then "\r\n" */
void AppendLoadedFormatProblemLine(MapCheckState &state, uint32_t secondTextId, uint32_t thirdTextId, const char *name,
                                   int32_t count, int32_t value) {
    mainwindow::LoadTextBuffers(kLoadedFormatTextId, secondTextId, thirdTextId);
    state.Report.AppendFormatted(application::LoadedStringBuffer(), name, count, dialogs::SharedCaptionBuffer(),
                                 mainwindow::ThirdTextBuffer(), value);
    state.Report.Append("\r\n");
    ++state.SectionProblemCount;
}

/* the checks of one player on its object counts and cell counts (0x422964 to 0x423CD2) */
void CheckPlayerSummary(MapCheckState &state, int32_t player, const char *name) {
    /* 0x422964 to 0x422AFA: the object counts of the ids 1 to 28 */
    const int32_t objectCountTotal = SumObjectCounts(state, player, 1, 28);
    if (objectCountTotal < 35) {
        AppendProblemPrefix(state, 0x1DA, 0);
        AppendFormatProblemLine(state, name, 35, objectCountTotal);
    }

    /* 0x422C6F to 0x422DE0: the object count of id 1 */
    const int32_t firstObjectCount = ObjectCount(state, player, 1);
    if (firstObjectCount < 20) {
        AppendProblemPrefix(state, 0x1B7, 0xDD);
        AppendThirdTextProblemLine(state, name, 20, firstObjectCount);
    }

    /* 0x422DE3 to 0x422E0C: the object counts of the ids 29 to 31 */
    const int32_t lateObjectCountTotal = SumObjectCounts(state, player, 29, 31);
    if (lateObjectCountTotal < 5) {
        AppendProblemPrefix(state, 0x1BA, 0x1B8);
        /* this line alone takes the player's number, not the name ("Player %d ...", [esp + 0x18] at 0x422EAC) */
        state.Report.AppendFormatted(dialogs::SharedCaptionBuffer(), player, 5, lateObjectCountTotal);
        state.Report.Append("\r\n");
        ++state.SectionProblemCount;
    }

    /* 0x422F66 to 0x422F7D onward: the cell counts. The ids are read with the same index arithmetic as the listing. */
    const int32_t cellCountSeven = CellCount(state, player, 7);
    if (cellCountSeven < 25) {
        AppendProblemPrefix(state, 0x1B6, 0x141);
        AppendThirdTextProblemLine(state, name, 25, cellCountSeven);
    }

    /* 0x4230EE to 0x423101 */
    const int32_t cellCountThirtyTwo = CellCount(state, player, 32);
    if (cellCountThirtyTwo < 25) {
        AppendProblemPrefix(state, 0x1B6, 0x142);
        AppendThirdTextProblemLine(state, name, 25, cellCountThirtyTwo);
    }

    /* 0x423261 to 0x423270 */
    const int32_t cellCountTwentyNine = CellCount(state, player, 29);
    if (cellCountTwentyNine < 1) {
        AppendProblemPrefix(state, 0x1B6, 0x13F);
        AppendThirdTextProblemLine(state, name, 1, cellCountTwentyNine);
    }

    /* 0x4233D4 to 0x4233E7: the cell count 31 plus the object count 2 */
    const int32_t cellCountThirtyOnePlusObjectTwo = CellCount(state, player, 31) + ObjectCount(state, player, 2);
    if (cellCountThirtyOnePlusObjectTwo < 5) {
        AppendProblemPrefix(state, 0, 0);
        AppendLoadedFormatProblemLine(state, 0x136, 0xDE, name, 5, cellCountThirtyOnePlusObjectTwo);
    }

    /* 0x4235A4 to 0x4235B7: the cell count 18 plus the object count 3 */
    const int32_t cellCountEighteenPlusObjectThree = CellCount(state, player, 18) + ObjectCount(state, player, 3);
    if (cellCountEighteenPlusObjectThree < 6) {
        AppendProblemPrefix(state, 0, 0);
        AppendLoadedFormatProblemLine(state, 0x137, 0xDF, name, 6, cellCountEighteenPlusObjectThree);
    }

    /* 0x4237C1 to 0x4237D4: the cell count 25 plus the object count 5 */
    const int32_t cellCountTwentyFivePlusObjectFive = CellCount(state, player, 25) + ObjectCount(state, player, 5);
    if (cellCountTwentyFivePlusObjectFive < 3) {
        AppendProblemPrefix(state, 0, 0);
        AppendLoadedFormatProblemLine(state, 0x139, 0xBE, name, 3, cellCountTwentyFivePlusObjectFive);
    }

    /* 0x4239DE to 0x4239F1: the cell count 4 plus the object count 4 */
    const int32_t cellCountFourPlusObjectFour = CellCount(state, player, 4) + ObjectCount(state, player, 4);
    if (cellCountFourPlusObjectFour < 4) {
        AppendProblemPrefix(state, 0, 0);
        AppendLoadedFormatProblemLine(state, 0x138, 0xBD, name, 4, cellCountFourPlusObjectFour);
    }

    /* 0x423AA9 to 0x423ABD: the cell count 28 plus the object count 12 */
    const int32_t cellCountTwentyEightPlusObjectTwelve = CellCount(state, player, 28) + ObjectCount(state, player, 12);
    if (cellCountTwentyEightPlusObjectTwelve < 2) {
        AppendProblemPrefix(state, 0, 0);
        AppendLoadedFormatProblemLine(state, 0x13A, 0xBF, name, 2, cellCountTwentyEightPlusObjectTwelve);
    }

    /* 0x423B78 to 0x423B8D: the object count 14 */
    const int32_t objectCountFourteen = ObjectCount(state, player, 14);
    if (objectCountFourteen < 3) {
        AppendProblemPrefix(state, 0x1B7, 0xC2);
        AppendThirdTextProblemLine(state, name, 3, objectCountFourteen);
    }

    /* 0x423C23 to 0x423C3D: the object count 15 */
    const int32_t objectCountFifteen = ObjectCount(state, player, 15);
    if (objectCountFifteen < 2) {
        AppendProblemPrefix(state, 0x1B7, 0xC3);
        AppendThirdTextProblemLine(state, name, 2, objectCountFifteen);
    }
}

/* the closing lines (0x423CEA to 0x423DBC): the grids are released first, then the header of the problems when the section count
 * is above 0, and the closing line by the problem count */
void AppendClosingLines(MapCheckState &state) {
    state.Grids.Release();

    if (state.SectionProblemCount > 0) {
        mainwindow::LoadTextBuffers(kProblemHeaderTextId, 0, 0);
        state.Report.AppendFormatted("\r\n%s\r\n", application::LoadedStringBuffer());
    }

    const uint32_t closingTextId = state.ProblemCount == 0 ? kNoProblemTextId : kProblemsFoundTextId;
    mainwindow::LoadTextBuffers(closingTextId, 0, 0);
    state.Report.AppendFormatted("\r\n%s\r\n", application::LoadedStringBuffer());
}

} // namespace

void ReportPlayerSummaries(MapCheckState &state) {
    const mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    const int32_t slotCount = setup.SlotCount();
    for (int32_t player = 1; player <= slotCount; ++player) {
        if (!world::BuildingList()->HasRecordOfKind(player))
            continue;

        char name[kPlayerNameBytes];
        CopyPlayerName(player, name);

        const uint32_t firstValue = setup.SlotFirstValue(player);
        if (firstValue != kSlotFirstValueNone && firstValue == kSlotFirstValueStart)
            continue;

        CheckPlayerSummary(state, player, name);
    }

    AppendClosingLines(state);
}

} // namespace mapcheck
} // namespace editor
