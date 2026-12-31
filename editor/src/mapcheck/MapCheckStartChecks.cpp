/* MapCheckStartChecks.cpp - see MapCheckStartChecks.hpp. The record list is 0x48DB00 (ObjectRecordList: records at +0, count
 * at +4, 20-byte records). The listing reads the byte at record + 4 (variant) for the 0x32 and 0x33 test. */
#include "mapcheck/MapCheckStartChecks.hpp"

#include <stdint.h>

#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectRecord.hpp"
#include "objects/ObjectRecordList.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the region count above which the first grid is reported (0x420C13) */
constexpr int32_t kMaximumRegionCount = 0x400;

/* the first value that a start player has (the value 3 of the listing) */
constexpr uint32_t kStartPlayerValue = 3;

/* the variant bytes of the start records (0x32 and 0x33) */
constexpr uint8_t kStartVariantA = 0x32;
constexpr uint8_t kStartVariantB = 0x33;

/* the text of "%s %s\r\n" with the two shared buffers (0x46B014 and 0x46B840, as the original's sprintf arguments) */
void AppendTwoTexts(MapCheckState &state) {
    state.Report.AppendFormatted("%s %s\r\n", application::LoadedStringBuffer(), dialogs::SharedCaptionBuffer());
}

} // namespace

void CheckFirstGridAndStartPositions(MapCheckState &state) {
    /* 0x420B63 to 0x420CB6: the region count of the first grid. Zero: 0x1A7; above 0x400: 0x1A8. Both are problems. */
    const int32_t regionCount = state.FirstGridRegionCount;
    if (regionCount == 0) {
        mainwindow::LoadTextBuffers(0x1A5, 0x1A7, 0);
        AppendTwoTexts(state);
        state.ProblemCount = 1;
    } else if (regionCount > kMaximumRegionCount) {
        mainwindow::LoadTextBuffers(0x1A5, 0x1A8, 0);
        AppendTwoTexts(state);
        state.ProblemCount = 1;
    }

    /* 0x420CBE to 0x420D04: the players whose first value is 3 */
    const mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    int32_t playersWithValueThree = 0;
    const int32_t slotCount = setup.SlotCount();
    for (int32_t player = 1; player <= slotCount; ++player) {
        if (setup.SlotFirstValue(player) == kStartPlayerValue)
            ++playersWithValueThree;
    }
    state.PlayersWithValueThree = playersWithValueThree;

    /* 0x420D04 to 0x420DA0: more than one such player is a problem (0x32E) */
    if (playersWithValueThree > 1) {
        mainwindow::LoadTextBuffers(0x1A5, 0x32E, 0);
        AppendTwoTexts(state);
        ++state.ProblemCount;
    }

    /* 0x420DA4 to 0x420DE6: the records with variant 0x32 (count A) and 0x33 (count B); the last of them is kept */
    const objects::ObjectRecordList *recordList = world::BuildingList();
    int32_t startRecordCountA = 0;
    int32_t startRecordCountB = 0;
    int32_t lastStartRecordIndex = 0;
    for (int32_t index = 0; index < recordList->count; ++index) {
        const uint8_t variant = recordList->records[index].variant;
        if (variant == kStartVariantA) {
            ++startRecordCountA;
            lastStartRecordIndex = index;
        }
        if (variant == kStartVariantB) {
            ++startRecordCountB;
            lastStartRecordIndex = index;
        }
    }
    state.LastStartRecordIndex = lastStartRecordIndex;

    /* 0x420DEA to 0x420EA6: exactly one player with value 3: exactly one start record (A or B) must exist (0x330) */
    if (playersWithValueThree == 1 && startRecordCountA + startRecordCountB != 1) {
        mainwindow::LoadTextBuffers(0x1A5, 0x330, 0);
        AppendTwoTexts(state);
        ++state.ProblemCount;
    }
}

} // namespace mapcheck
} // namespace editor
