/* EditingRecordCopy.cpp - 0x42D120 (8 becomes 0xFF) and 0x42D150 (0xFF becomes 8), both cdecl. */
#include "editing/EditingRecordCopy.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uint32_t kRecordDwordBytes = 0x50; /* 20 dwords */
constexpr uint32_t kRecordWordOffset = 0x50;
constexpr uint32_t kRecordByteOffset = 0x52; /* the record is 0x53 bytes */
constexpr uint32_t kMappedWordOffset = 0x0A;
constexpr uint32_t kMappedWordCount = 10;
constexpr uint8_t kEightMarker = 0x08;
constexpr uint8_t kFfMarker = 0xFF;

/* the copy in the order of the original: dwords, then the word, then the byte (forward) */
void CopyRecord(uint8_t *destination, const uint8_t *source) {
    for (uint32_t offset = 0; offset < kRecordDwordBytes; offset += 4)
        __builtin_memcpy(destination + offset, source + offset, 4);
    __builtin_memcpy(destination + kRecordWordOffset, source + kRecordWordOffset, 2);
    destination[kRecordByteOffset] = source[kRecordByteOffset];
}

/* the low byte of each mapped word; the high byte is not looked at (the original compares bytes) */
uint8_t *MapWords(uint8_t *destination, uint8_t from, uint8_t to) {
    uint8_t *entry = destination + kMappedWordOffset;
    for (uint32_t index = 0; index < kMappedWordCount; ++index, entry += 2) {
        if (*entry == from)
            *entry = to;
    }
    return entry; /* destination + 0x1E: the original leaves the end of the mapped words in eax */
}

} // namespace

uint8_t *CC_CDECL S4R_CopyRecordMapEightToFf(const uint8_t *source, uint8_t *destination) {
    CopyRecord(destination, source);
    return MapWords(destination, kEightMarker, kFfMarker);
}

uint8_t *CC_CDECL S4R_CopyRecordMapFfToEight(uint8_t *destination, const uint8_t *source) {
    CopyRecord(destination, source);
    return MapWords(destination, kFfMarker, kEightMarker);
}

} // namespace editing
} // namespace editor
