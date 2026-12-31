/* MapCheckVictory.cpp - see MapCheckVictory.hpp. The victory record is the global at 0x485258 (the confirmed conditions of the
 * map editor); the cell kinds are read from the cell info grid (0x48DB1C, four bytes per cell, kind in byte 1). */
#include "mapcheck/MapCheckVictory.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "editing/VictoryConditionRecord.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/MapSettings.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectGlobals.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the text ids of the problems of this part (the 0x1A5 caption is shared by all of them) */
constexpr uint32_t kCaptionId = 0x1A5;
constexpr uint32_t kPartyProblemId = 0x1AC;
constexpr uint32_t kBuildingProblemId = 0x1AD;
constexpr uint32_t kAreaSharedKindProblemId = 0x1AE;
constexpr uint32_t kTimeProblemId = 0x1AF;
constexpr uint32_t kAreaOutsideProblemId = 0x1C3;

/* the number of parties and minute entries (the parties 2 to 9 of the script; eight minutes) and the first party 1 based */
constexpr int32_t kPartyEntryCount = 8;
constexpr int32_t kFirstPartyNumber = 1;

/* the victory record (0x485258, one per map editor session) */
editing::VictoryConditionRecord &VictoryRecord() { return OriginalGlobal<editing::VictoryConditionRecord>(0x485258); }

/* "%s %s\r\n" with the caption (0x46B014) and the second text (0x46B840) that LoadTextBuffers filled */
void AppendTwoTexts(MapCheckState &state) {
    state.Report.AppendFormatted("%s %s\r\n", application::LoadedStringBuffer(), dialogs::SharedCaptionBuffer());
}

/* loads the caption and the problem text, appends the line and counts the problem */
void ReportProblem(MapCheckState &state, uint32_t problemTextId) {
    mainwindow::LoadTextBuffers(kCaptionId, problemTextId, 0);
    AppendTwoTexts(state);
    ++state.ProblemCount;
}

/* the cell of player "player" against the cell of player 1: both are the first bytes of the cells of the start setup */
bool SameFirstByteAsPlayerOne(int32_t player) {
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    return setup.CellFirstByte(player, 0) == setup.CellFirstByte(kFirstPartyNumber, 0);
}

/* 0x4212AB to 0x42130F: destroy parties. Party 1 must not be listed in destroyParties[0] (the listing tests that one
 * byte before every party), each listed party must have a start that differs from player 1's, and must be a player. */
void CheckDestroyParties(MapCheckState &state, const editing::VictoryConditionRecord &victory) {
    if (victory.destroyPartiesEnabled == 0)
        return;
    const int32_t slotCount = mapsupport::RandomMapSetup::Instance().SlotCount();
    for (int32_t player = 1; player < kPartyEntryCount + 1; ++player) {
        if (victory.destroyParties[0] != 0) {
            ReportProblem(state, kPartyProblemId);
            return;
        }
        if (victory.destroyParties[player - 1] == 0)
            continue;
        if (SameFirstByteAsPlayerOne(player)) {
            ReportProblem(state, kPartyProblemId);
            return;
        }
        if (player > slotCount) {
            ReportProblem(state, kPartyProblemId);
            return;
        }
    }
}

/* 0x4213AE to 0x4214A8: destroy buildings. Each building with a party (-1 is none) must not belong to player 1 and must
 * have a start that differs from player 1's, and the party must exist. */
void CheckDestroyBuildings(MapCheckState &state, const editing::VictoryConditionRecord &victory) {
    if (victory.destroyBuildingsEnabled == 0)
        return;
    const int32_t slotCount = mapsupport::RandomMapSetup::Instance().SlotCount();
    for (const editing::VictoryConditionRecord::Building &building : victory.buildings) {
        if (building.party == -1)
            continue;
        const int32_t player = building.party + 1;
        if (player == kFirstPartyNumber) {
            ReportProblem(state, kBuildingProblemId);
            return;
        }
        if (SameFirstByteAsPlayerOne(player)) {
            ReportProblem(state, kBuildingProblemId);
            return;
        }
        if (player > slotCount) {
            ReportProblem(state, kBuildingProblemId);
            return;
        }
    }
}

/* 0x4214AC to 0x4215A3: time. Each minute entry that is set needs a start that equals player 1's, and the player must exist. */
void CheckTimeConditions(MapCheckState &state, const editing::VictoryConditionRecord &victory) {
    if (victory.timeEnabled == 0)
        return;
    const int32_t slotCount = mapsupport::RandomMapSetup::Instance().SlotCount();
    for (int32_t player = 1; player <= kPartyEntryCount; ++player) {
        if (victory.minutes[player - 1] == 0)
            continue;
        if (!SameFirstByteAsPlayerOne(player)) {
            ReportProblem(state, kTimeProblemId);
            return;
        }
        if (player >= slotCount) {
            ReportProblem(state, kTimeProblemId);
            return;
        }
    }
}

/* 0x4215A3 to 0x421693: areas. An enabled area must lie inside the map (0x1C3). */
void CheckAreasInsideMap(MapCheckState &state, const editing::VictoryConditionRecord &victory) {
    if (victory.areasEnabled == 0)
        return;
    const int32_t mapWidth = mapsupport::MapWidth();
    for (const editing::VictoryConditionRecord::Area &area : victory.areas) {
        if (area.enabled == 0)
            continue;
        if (area.x >= mapWidth || area.y >= mapWidth) {
            ReportProblem(state, kAreaOutsideProblemId);
            return;
        }
    }
}

/* 0x421693 to 0x4217AB: areas whose cell kind matches the first byte of player 1's start (0x1AE). The kind is the byte 1 of
 * the cell's four bytes in the cell info grid; a cell of kind 0 is skipped. */
void CheckAreasAgainstStarts(MapCheckState &state, const editing::VictoryConditionRecord &victory) {
    if (victory.areasEnabled == 0)
        return;
    const int32_t mapWidth = mapsupport::MapWidth();
    const uint8_t *cellInfo = objects::CellInfoGrid();
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    for (const editing::VictoryConditionRecord::Area &area : victory.areas) {
        if (area.enabled == 0)
            continue;
        const int32_t column = area.x;
        const int32_t row = area.y;
        if (column >= mapWidth || row >= mapWidth)
            continue;
        const uint8_t kind = cellInfo[(row * mapWidth + column) * 4 + 1];
        if (kind == 0)
            continue;
        if (setup.CellFirstByte(kind, 0) == setup.CellFirstByte(0, 0)) {
            ReportProblem(state, kAreaSharedKindProblemId);
            return;
        }
    }
}

} // namespace

void CheckVictoryConditionParts(MapCheckState &state) {
    /* 0x42129E: the whole section runs only with the mode bit ModeMapTypeB (bit 0 of the confirmed settings) */
    if ((mainwindow::ConfirmedMapSettings().modeFlags & mainwindow::MapSettings::ModeMapTypeB) == 0)
        return;

    const editing::VictoryConditionRecord &victory = VictoryRecord();
    CheckDestroyParties(state, victory);
    CheckDestroyBuildings(state, victory);
    CheckTimeConditions(state, victory);
    CheckAreasInsideMap(state, victory);
    CheckAreasAgainstStarts(state, victory);
}

} // namespace mapcheck
} // namespace editor
