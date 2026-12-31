/* EditingRecordDefaults.cpp - 0x42B3C0 (cdecl, six stack arguments, ret; eax = 0). The original builds its record on the
 * stack with byte and word stores; this table holds the same 0x53 bytes (every byte not listed is 0). */
#include "editing/EditingRecordDefaults.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uint32_t kRecordBytes = 0x53;
constexpr uint32_t kSlotWordOffset = 0x0A; /* ten words from here: low byte 0xFF, high byte 1 */
constexpr uint32_t kSlotWordCount = 10;
constexpr uint8_t kSlotLowByte = 0xFF;
constexpr uint8_t kOneByte = 1;
constexpr uint32_t kOneByteOffsets[] = {0x4C, 0x4F, 0x52};

/* the record as the original builds it: zeros, the slot words, then the three one bytes */
void BuildDefaultRecord(uint8_t (&record)[kRecordBytes]) {
    for (uint32_t index = 0; index < kRecordBytes; ++index)
        record[index] = 0;
    for (uint32_t slot = 0; slot < kSlotWordCount; ++slot) {
        record[kSlotWordOffset + 2 * slot] = kSlotLowByte;
        record[kSlotWordOffset + 2 * slot + 1] = kOneByte;
    }
    for (uint32_t offset : kOneByteOffsets)
        record[offset] = kOneByte;
}

} // namespace

uint32_t CC_CDECL S4R_InitRecordDefaults(uint8_t *record, uint8_t *clearedByte2, uint8_t *clearedByte3,
                                         uint8_t *clearedByte4, uint8_t *clearedByte5, uint8_t *clearedByte6) {
    uint8_t defaults[kRecordBytes];
    BuildDefaultRecord(defaults);
    for (uint32_t index = 0; index < kRecordBytes; ++index)
        record[index] = defaults[index];
    *clearedByte2 = 0;
    *clearedByte3 = 0;
    *clearedByte4 = 0;
    *clearedByte5 = 0;
    *clearedByte6 = 0;
    return 0; /* the original leaves 0 in eax */
}

} // namespace editing
} // namespace editor
