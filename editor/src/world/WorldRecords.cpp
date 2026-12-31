/* WorldRecords.cpp - 0x4182B0, 0x420420 and 0x41F1A0 (see WorldRecords.hpp). */
#include "world/WorldRecords.hpp"

#include "world/WorldGlobals.hpp"

namespace editor {
namespace world {

namespace {

/* the record table: the first key word is at 0x44F0C6, the value word of record 0 at 0x44F0C8 (guess: records of
 * 56 bytes), the table ends at 0x45671E */
constexpr uintptr_t kRecordKeyStart = 0x44F0C6;
constexpr uintptr_t kRecordValueStart = 0x44F0C8;
constexpr uintptr_t kRecordTableEnd = 0x45671E;
constexpr uint32_t kRecordStride = 56;
constexpr uint16_t kOrdinalKey = 0x1F5;

/* the word lists: 32 bytes each from 0x4576FC, ended by the word 0xFFFF */
constexpr uintptr_t kWordListStart = 0x4576FC;
constexpr uint32_t kWordListStride = 32;
constexpr uint16_t kWordListEnd = 0xFFFF;

uint16_t ReadWord(uintptr_t address) { return *reinterpret_cast<const uint16_t *>(address); }

/* the value word of record `index`: 0x44F0C8 + index * 56 (32-bit wrap, as the original's lea/sub/lea) */
uint16_t RecordValueWord(uint32_t index) { return ReadWord(kRecordValueStart + index * kRecordStride); }

/* kinds the lookup accepts: 0x1F5, 1, 0x190 and 0x3E8..0x3EC */
bool IsAcceptedRecordKind(int32_t kind) {
    if (kind > 0x1F5)
        return kind >= 0x3E8 && kind <= 0x3EC;
    return kind == 0x1F5 || kind == 1 || kind == 0x190;
}

} // namespace

/* 0x4182B0 (cdecl, one argument: the ordinal; ret; returns eax). */
int32_t CC_CDECL S4R_RecordValueOfOrdinal(int32_t ordinal) {
    uint32_t remaining = static_cast<uint32_t>(ordinal);
    uint32_t index = 0;
    for (uintptr_t keyAddress = kRecordKeyStart; keyAddress < kRecordTableEnd; keyAddress += kRecordStride, ++index) {
        if (ReadWord(keyAddress) != kOrdinalKey)
            continue;
        if (remaining == 0)
            return RecordValueWord(index);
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
    return RecordValueWord(static_cast<uint32_t>(index));
}

/* 0x41F1A0 (cdecl, two arguments: list index, wanted word; ret; returns eax). */
int32_t CC_CDECL S4R_ListContainsWord(int32_t listIndex, int32_t wanted) {
    if (listIndex == wanted || wanted == -1)
        return 1;
    uintptr_t cursor = kWordListStart + static_cast<uint32_t>(listIndex) * kWordListStride;
    WordListCursor() = cursor;
    uint16_t word = ReadWord(cursor);
    cursor += 2;
    WordListLastWord() = word;
    WordListCursor() = cursor;
    if (word == kWordListEnd)
        return 0;
    for (;;) {
        if (static_cast<int32_t>(static_cast<int16_t>(word)) == wanted)
            return 1;
        word = ReadWord(cursor);
        cursor += 2;
        WordListLastWord() = word;
        WordListCursor() = cursor;
        if (word == kWordListEnd)
            return 0;
    }
}

} // namespace world
} // namespace editor
