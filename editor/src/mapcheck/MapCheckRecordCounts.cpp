/* MapCheckRecordCounts.cpp - see MapCheckRecordCounts.hpp. Frame offsets in the comments are the listing's E0-relative bytes
 * of the accesses (E0 = the stack pointer at the body of 0x420480). The two counter tables are MapCheckWords:
 *   object counts (list 6):  frame 0x558 + 2 * (67 * player + id)  (written at esp = E0 - 8: 0x560 - 8)
 *   cell counts (list 8):    frame 0xA10 + 2 * (43 * player + id)  (written at esp = E0 - 8: 0xA18 - 8)
 * The record table is 0x44F0C0 with 56-byte records; the loops read the records at +2 (name), +6 (category) and +8 (id). */
#include "mapcheck/MapCheckRecordCounts.hpp"

#include <stdint.h>
#include <string.h>

#include "Original.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/ObjectRecordTableEntry.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "placement/PlacementToolLists.hpp"
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the record table at 0x44F0C0 and the number of records the loops visit: both loops of the listing run from the first
 * record up to 0x45671A (R1) and 0x456720 (R2), which is 541 records of 56 bytes (records 0 to 540). The category 400
 * goods (the last 42 entries listed by mode 0) are among records 468 to 540. */
constexpr uint32_t kRecordTableAddress = 0x44F0C0;
constexpr int32_t kRecordCount = 541;

/* the category of the list 6 records and of the list 8 records */
constexpr uint16_t kListSixCategory = 1000;
constexpr uint16_t kListEightCategory = 400;

/* an id at or above this is not counted (the original's 0xFFF0 test) */
constexpr uint16_t kFirstIgnoredId = 0xFFF0;

/* the name id 0x19B is shown as 0x1D0 (the original's special case) */
constexpr uint16_t kSpecialNameId = 0x19B;
constexpr uint32_t kSpecialNameReplacement = 0x1D0;

/* the text of the player header ids 0x173 .. 0x17A (player 1 .. 8) */
constexpr uint32_t kFirstPlayerNameId = 0x173;
constexpr int32_t kPlayerNameCount = 8;

/* the object counts of player p start at 67 * p, the cell counts at 43 * p (the frame's base is the 0x558 of MapCheckWords) */
constexpr int32_t kObjectCountStride = 67;
constexpr int32_t kCellCountStride = 43;

/* the E0-relative frame offsets of the first word of the two tables, as written by the add instructions (esp = E0 - 8) */
constexpr int32_t kObjectCountFrameOffset = 0x558;
constexpr int32_t kCellCountFrameOffset = 0xA10;

const mainwindow::ObjectRecordTableEntry *RecordAt(int32_t index) {
    return &OriginalGlobal<mainwindow::ObjectRecordTableEntry>(kRecordTableAddress) + index;
}

uint16_t RecordId(const mainwindow::ObjectRecordTableEntry &record) {
    uint16_t id = 0;
    memcpy(&id, record.unknown0x08, sizeof(id));
    return id;
}

/* the header of a player: LoadText(0x173 + player - 1) for players 1 to 8, then "%s:\r\n\r\n" (listed in mode 0 only) */
void AppendPlayerHeader(MapCheckState &state, int32_t player) {
    if (player <= kPlayerNameCount)
        mainwindow::LoadTextBuffers(kFirstPlayerNameId + static_cast<uint32_t>(player - 1), 0, 0);
    state.Report.AppendFormattedUnlessCountOnly("%s:\r\n\r\n", application::LoadedStringBuffer());
}

/* the list 6 part: records of category 1000 with the count of the list's records that have the same kind (= id) and value
 * (= player). The count is added to the object counts of the player and listed. */
void CountListSixRecords(MapCheckState &state, int32_t player) {
    const int32_t objectBase = kObjectCountStride * player;
    tools::ToolEntryList6 *list = placement::ToolList6();
    for (int32_t index = 0; index < kRecordCount; ++index) {
        const mainwindow::ObjectRecordTableEntry &record = *RecordAt(index);
        if (record.category != kListSixCategory)
            continue;
        const uint16_t id = RecordId(record);
        if (id >= kFirstIgnoredId)
            continue;

        int32_t count = 0;
        for (int32_t entryIndex = 0; entryIndex < list->count; ++entryIndex) {
            const tools::ToolEntry6 &entry = list->entries[entryIndex];
            if (entry.kind == id && entry.value == player)
                ++count;
        }

        const uint32_t nameId = record.nameStringId == kSpecialNameId ? kSpecialNameReplacement : record.nameStringId;
        mainwindow::LoadTextBuffers(nameId, 0, 0);
        state.Words.At(kObjectCountFrameOffset + 2 * (objectBase + id)) += static_cast<uint16_t>(count);
        state.Report.AppendFormattedUnlessCountOnly("%d\t%s\r\n", count, application::LoadedStringBuffer());
    }
    state.Report.AppendUnlessCountOnly("\r\n");
}

/* the list 8 part: records of category 400 with the list 8 sum for (player, id). The sum goes to the cell counts. */
void CountListEightRecords(MapCheckState &state, int32_t player) {
    const int32_t cellBase = kCellCountStride * player;
    tools::ToolEntryList8 *list = placement::ToolList8();
    for (int32_t index = 0; index < kRecordCount; ++index) {
        const mainwindow::ObjectRecordTableEntry &record = *RecordAt(index);
        if (record.category != kListEightCategory)
            continue;
        const uint16_t id = RecordId(record);
        if (id >= kFirstIgnoredId)
            continue;

        const int32_t count = list->SumValuesMatching(player, id);
        state.Words.At(kCellCountFrameOffset + 2 * (cellBase + id)) += static_cast<uint16_t>(count);
        mainwindow::LoadTextBuffers(record.nameStringId, 0, 0);
        state.Report.AppendFormattedUnlessCountOnly("%d\t%s\r\n", count, application::LoadedStringBuffer());
    }
    state.Report.AppendUnlessCountOnly("\r\n");
}

} // namespace

void CountToolRecordsForPlayers(MapCheckState &state) {
    const int32_t slotCount = mapsupport::RandomMapSetup::Instance().SlotCount();
    for (int32_t player = 1; player <= slotCount; ++player) {
        AppendPlayerHeader(state, player);
        CountListSixRecords(state, player);
        CountListEightRecords(state, player);
    }
}

} // namespace mapcheck
} // namespace editor
