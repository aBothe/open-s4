/* MapCheckLateChecks.cpp - see MapCheckLateChecks.hpp. Addresses are S4Editor.exe's. The message ids follow the listing: a
 * LoadTextBuffers(caption, text, 0) call (0x408660) and then either "%s %s\r\n" of the two buffers, or (the player block only)
 * the caption followed by the text formatted with the player number. */
#include "mapcheck/MapCheckLateChecks.hpp"

#include <stdint.h>
#include <stdio.h>

#include "Original.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "editing/VictoryConditionRecord.hpp"
#include "editing/VictoryConditionScript.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/MapSettings.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectRecord.hpp"
#include "objects/ObjectRecordList.hpp"
#include "tools/ToolCellFunctions.hpp"
#include "views/ViewRegionGrid.hpp"
#include "world/WorldMapGlobals.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the caption of the player block (0x421ECC) and its text: the text is formatted with the player number */
constexpr uint32_t kPlayerCaptionId = 0x1A5;
constexpr uint32_t kPlayerRecordLabelTextId = 0x1B4;

/* the caption of every later block (0x422026 and on) */
constexpr uint32_t kCellCaptionId = 0x1A6;
constexpr uint32_t kEmptyStringOneTextId = 0x1B1;
constexpr uint32_t kEmptyStringTwoTextId = 0x1B2;
constexpr uint32_t kToolValueOneToTenMissingTextId = 0x1CB;
constexpr uint32_t kToolValueSevenCTo88MissingTextId = 0x1CC;
constexpr uint32_t kCellInfoByteThreeMissingTextId = 0x1CD;
constexpr uint32_t kGroundKindMissingTextId = 0x1DC;
constexpr uint32_t kStartValueTwoMissingTextId = 0x1CE;
constexpr uint32_t kVictoryCategoriesMissingTextId = 0x1CF;

/* the two strings that the flagged block tests for being empty (0x4879E8 and 0x4899F4) */
constexpr uintptr_t kEmptyStringOneAddress = 0x4879E8;
constexpr uintptr_t kEmptyStringTwoAddress = 0x4899F4;

/* the victory record (0x485258, the confirmed conditions) */
constexpr uintptr_t kVictoryRecordAddress = 0x485258;

/* the tool values that the cell checks look for (0x422171: 1 to 10; 0x4222DC: 0x7C to 0x88) */
constexpr int32_t kFirstToolValueOneToTen = 1;
constexpr int32_t kLastToolValueOneToTen = 10;
constexpr int32_t kFirstToolValueSevenC = 0x7C;
constexpr int32_t kLastToolValueSevenC = 0x88;

/* the ground kinds of 0x422585 that count as present (0x60 to 0x63, inclusive) */
constexpr uint8_t kFirstGroundKindPresent = 0x60;
constexpr uint8_t kLastGroundKindPresent = 0x63;

/* the victory categories that 0x42271F checks (1 to 5) and the start value that 0x422636 looks for */
constexpr int32_t kFirstVictoryCategory = 1;
constexpr int32_t kLastVictoryCategory = 5;
constexpr int32_t kStartValueTwo = 2;

/* 0x421ECC to 0x421FB6: the caption (0x46B014) followed by the text (0x46B840) formatted with the player, then the line break */
void ReportPlayerLabelMismatch(MapCheckState &state, int32_t player) {
    mainwindow::LoadTextBuffers(kPlayerCaptionId, kPlayerRecordLabelTextId, 0);
    char text[MapCheckReport::kLineBytes];
    util::FormatText(text, dialogs::SharedCaptionBuffer(), player);
    state.Report.AppendFormatted("%s%s\r\n", application::LoadedStringBuffer(), text);
    ++state.ProblemCount;
}

/* the message of every later block: the caption and the text as "%s %s\r\n" (0x422026 and on). The caller counts it. */
void LoadAndAppendTwoTexts(MapCheckState &state, uint32_t captionId, uint32_t textId) {
    mainwindow::LoadTextBuffers(captionId, textId, 0);
    state.Report.AppendFormatted("%s %s\r\n", application::LoadedStringBuffer(), dialogs::SharedCaptionBuffer());
}

/* the first character of a global string is the NUL (the repne scasb test of the listing) */
bool IsEmptyGlobalString(uintptr_t address) {
    return *application::StringGlobal(address) == '\0';
}

/* the label of the second grid at a record's cell (y * MapWidth + x). Outside the grid the label is 0 (the listing's
 * js and jge exits, which set the value to zero). */
int32_t SecondGridLabelAtRecord(const views::ViewRegionGrid &grid, const objects::ObjectRecord &record) {
    const int32_t index = static_cast<int32_t>(record.y) * mapsupport::MapWidth() + static_cast<int32_t>(record.x);
    if (index < 0 || index >= grid.Width * grid.Width)
        return 0;
    return grid.CellWords[index];
}

/* the tool test of 0x413410 for every value of the range: true when one cell's info byte 0 equals one of them */
bool AnyToolCellInfoEqualsInRange(int32_t firstValue, int32_t lastValue) {
    for (int32_t value = firstValue; value <= lastValue; ++value) {
        if (tools::S4R_ToolAnyCellInfoEquals(value) != 0)
            return true;
    }
    return false;
}

/* 0x4224A1 to 0x4224C8: true when a cell info byte 3 (0x48DB1C + 3 + 4 * cell) is above zero */
bool AnyCellInfoByteThreeAboveZero() {
    const int32_t cellCount = mapsupport::MapWidth() * mapsupport::MapWidth();
    const uint8_t *cellInfo = objects::CellInfoGrid();
    for (int32_t cell = 0; cell < cellCount; ++cell) {
        if (cellInfo[cell * 4 + 3] != 0)
            return true;
    }
    return false;
}

/* 0x422571 to 0x422636: true when a ground cell's byte 1 (0x48DB18 + 1 + 4 * cell) is in the range of the listing */
bool AnyGroundKindInRange(uint8_t firstKind, uint8_t lastKind) {
    const int32_t cellCount = mapsupport::MapWidth() * mapsupport::MapWidth();
    const uint8_t *ground = objects::GroundGrid();
    for (int32_t cell = 0; cell < cellCount; ++cell) {
        const uint8_t kind = ground[cell * 4 + 1];
        if (kind >= firstKind && kind <= lastKind)
            return true;
    }
    return false;
}

/* 0x422636 to 0x42267D: true when one player (1 to SlotCount) has CellSecondByte(player, 0) equal to 2 */
bool AnyPlayerHasStartValueTwo() {
    const mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    const int32_t slotCount = setup.SlotCount();
    for (int32_t player = 1; player <= slotCount; ++player) {
        if (setup.CellSecondByte(player, 0) == kStartValueTwo)
            return true;
    }
    return false;
}

/* 0x42271F to 0x422882: true when one victory category 1 to 5 holds for the confirmed record */
bool AnyVictoryCategoryHolds() {
    const editing::VictoryConditionRecord victory = OriginalGlobal<editing::VictoryConditionRecord>(kVictoryRecordAddress);
    for (int32_t category = kFirstVictoryCategory; category <= kLastVictoryCategory; ++category) {
        if (editing::S4R_HasVictoryCondition(victory, category) != 0)
            return true;
    }
    return false;
}

/* 0x422004 to 0x422170: the two empty strings, only with the flag. The first sets the counter to 1 (0x4220BB), as the listing
 * does, and the second adds one. */
void CheckFlaggedEmptyStrings(MapCheckState &state, int32_t &secondProblemCount) {
    if (IsEmptyGlobalString(kEmptyStringOneAddress)) {
        LoadAndAppendTwoTexts(state, kCellCaptionId, kEmptyStringOneTextId);
        secondProblemCount = 1;
    }
    if (IsEmptyGlobalString(kEmptyStringTwoAddress)) {
        LoadAndAppendTwoTexts(state, kCellCaptionId, kEmptyStringTwoTextId);
        ++secondProblemCount;
    }
}

/* 0x422171 to 0x42262F: the tool values, the cell info byte 3, and the ground kinds. These run without the flag. */
void CheckCellsAndToolValues(MapCheckState &state, int32_t &secondProblemCount) {
    if (!AnyToolCellInfoEqualsInRange(kFirstToolValueOneToTen, kLastToolValueOneToTen)) {
        LoadAndAppendTwoTexts(state, kCellCaptionId, kToolValueOneToTenMissingTextId);
        ++secondProblemCount;
    }
    if (!AnyToolCellInfoEqualsInRange(kFirstToolValueSevenC, kLastToolValueSevenC)) {
        LoadAndAppendTwoTexts(state, kCellCaptionId, kToolValueSevenCTo88MissingTextId);
        ++secondProblemCount;
    }
    if (!AnyCellInfoByteThreeAboveZero()) {
        LoadAndAppendTwoTexts(state, kCellCaptionId, kCellInfoByteThreeMissingTextId);
        ++secondProblemCount;
    }
    if (!AnyGroundKindInRange(kFirstGroundKindPresent, kLastGroundKindPresent)) {
        LoadAndAppendTwoTexts(state, kCellCaptionId, kGroundKindMissingTextId);
        ++secondProblemCount;
    }
}

/* 0x422636 to 0x42271E: a start with the second value 2, only with the flag */
void CheckStartValueTwo(MapCheckState &state, int32_t &secondProblemCount) {
    if (!AnyPlayerHasStartValueTwo()) {
        LoadAndAppendTwoTexts(state, kCellCaptionId, kStartValueTwoMissingTextId);
        ++secondProblemCount;
    }
}

/* 0x42271F to 0x422882: the victory categories, only with the flag. No category holding is a problem. */
void CheckVictoryCategories(MapCheckState &state, int32_t &secondProblemCount) {
    if (!AnyVictoryCategoryHolds()) {
        LoadAndAppendTwoTexts(state, kCellCaptionId, kVictoryCategoriesMissingTextId);
        ++secondProblemCount;
    }
}

} // namespace

void CheckBuildingRegionLabels(MapCheckState &state) {
    /* 0x421DDC to 0x421FEC: the loop over the players, and within it the records of the building list */
    const mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    const views::ViewRegionGrid &secondGrid = *state.Grids.Second;
    const objects::ObjectRecordList *recordList = world::BuildingList();
    const int32_t slotCount = setup.SlotCount();

    for (int32_t player = 1; player <= slotCount; ++player) {
        if (setup.CellSecondByte(player, 0) == 1)
            continue;

        /* -1 until the first record of this player sets it (the listing's edx at [esp + 0x24]) */
        int32_t firstLabel = -1;
        for (int32_t recordIndex = 0; recordIndex < recordList->count; ++recordIndex) {
            const objects::ObjectRecord &record = recordList->records[recordIndex];
            if (record.kind != player)
                continue;
            const int32_t label = SecondGridLabelAtRecord(secondGrid, record);
            if (firstLabel == -1) {
                firstLabel = label;
                continue;
            }
            if (label != firstLabel)
                ReportPlayerLabelMismatch(state, player);
        }
    }
}

void CheckLateSections(MapCheckState &state, int32_t &secondProblemCount) {
    /* 0x457188 bit 0 (ModeMapTypeB) gates the string block at 0x422004, the start check at 0x422636 and the victory check at
     * 0x42271F. The cell checks in between always run. */
    const bool modeMapTypeB = (mainwindow::ConfirmedMapSettings().modeFlags & mainwindow::MapSettings::ModeMapTypeB) != 0;

    if (modeMapTypeB)
        CheckFlaggedEmptyStrings(state, secondProblemCount);
    CheckCellsAndToolValues(state, secondProblemCount);
    if (modeMapTypeB) {
        CheckStartValueTwo(state, secondProblemCount);
        CheckVictoryCategories(state, secondProblemCount);
    }
}

} // namespace mapcheck
} // namespace editor
