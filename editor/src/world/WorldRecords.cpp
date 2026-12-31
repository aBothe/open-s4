/* WorldRecords.cpp - 0x4182B0, 0x420420 and 0x41F1A0 (see WorldRecords.hpp). The record table is mainwindow's
 * ObjectRecordTable; the word lists are copied here from 0x4576FC (data\WordListsInitial.inc). */
#include "world/WorldRecords.hpp"

#include "mainwindow/ObjectRecordTable.hpp"
#include "world/WorldGlobals.hpp"

namespace editor {
namespace world {

namespace {

constexpr uint32_t kRecordCount = mainwindow::ObjectRecordTable::kEntryCount;
constexpr uint16_t kOrdinalKey = 0x1F5;

/* the word lists: 16 words (32 bytes) each, ended by the word 0xFFFF; a list that starts with 0xFFFF is unused */
constexpr uint32_t kWordListWords = 16;
constexpr uint16_t kWordListEnd = 0xFFFF;
constexpr uint16_t kWordLists[256][kWordListWords] = {
#include "data/WordListsInitial.inc"
};

/* kinds the lookup accepts: 0x1F5, 1, 0x190 and 0x3E8..0x3EC */
bool IsAcceptedRecordKind(int32_t kind) {
    if (kind > 0x1F5)
        return kind >= 0x3E8 && kind <= 0x3EC;
    return kind == 0x1F5 || kind == 1 || kind == 0x190;
}

} // namespace

uint16_t WordListFirstWord(uint32_t listIndex) { return kWordLists[listIndex][0]; }

/* 0x4182B0 (cdecl, one argument: the ordinal; ret; returns eax). */
int32_t CC_CDECL S4R_RecordValueOfOrdinal(int32_t ordinal) {
    uint32_t remaining = static_cast<uint32_t>(ordinal);
    for (uint32_t index = 0; index < kRecordCount; ++index) {
        if (mainwindow::ObjectRecordTable::At(index).category != kOrdinalKey)
            continue;
        if (remaining == 0)
            return mainwindow::ObjectRecordTable::At(index).variant;
        --remaining;
    }
    return 0;
}

/* 0x420420 (cdecl, two arguments: kind, index; ret; returns eax). */
int32_t CC_CDECL S4R_RecordValueOfKind(int32_t kind, int32_t index) {
    if (!IsAcceptedRecordKind(kind))
        return 0;
    if (index < 0)
        index = CurrentRecordIndexWord();
    return mainwindow::ObjectRecordTable::At(static_cast<uint32_t>(index)).variant;
}

/* 0x41F1A0 (cdecl, two arguments: list index, wanted word; ret; returns eax). */
int32_t CC_CDECL S4R_ListContainsWord(int32_t listIndex, int32_t wanted) {
    if (listIndex == wanted || wanted == -1)
        return 1;
    const uint16_t *cursor = &kWordLists[0][0] + static_cast<uint32_t>(listIndex) * kWordListWords;
    WordListCursor() = reinterpret_cast<uintptr_t>(cursor);
    uint16_t word = *cursor++;
    WordListLastWord() = word;
    WordListCursor() = reinterpret_cast<uintptr_t>(cursor);
    if (word == kWordListEnd)
        return 0;
    for (;;) {
        if (static_cast<int32_t>(static_cast<int16_t>(word)) == wanted)
            return 1;
        word = *cursor++;
        WordListLastWord() = word;
        WordListCursor() = reinterpret_cast<uintptr_t>(cursor);
        if (word == kWordListEnd)
            return 0;
    }
}

} // namespace world
} // namespace editor
