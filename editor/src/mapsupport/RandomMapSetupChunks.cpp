/* RandomMapSetupChunks.cpp - 0x424D40 and 0x424E10, see RandomMapSetupChunks.hpp.
 *
 * Stack notes: the original passes its own locals to ReadFile as the bytes-read output (a stack slot that is not read
 * again); here that output is a local DWORD, which has no other use. Both read the buffer pointer from the argument slot
 * before ReadFile, so the values used afterwards are the arguments. */
#include "mapsupport/RandomMapSetupChunks.hpp"

#include "tools/ChunkCodec.hpp"

namespace editor {
namespace mapsupport {

namespace {

/* the size of one slot (45 bytes: three dwords and a 33-byte name) and of a row name (33 bytes) */
constexpr uint32_t kSlotByteCount = 45;
constexpr uint32_t kRowNameByteCount = 33;

} // namespace

/* 0x424D40: the object's ActiveSlotCount takes the header's count before the read (the original writes +0x354 first) */
int32_t CC_THISCALL S4R_RandomMapSetup_ReadSlots(RandomMapSetup *self, uint8_t *buffer, HANDLE file, tools::ChunkHeader header) {
    self->ActiveSlotCount = static_cast<int32_t>(header.count);

    DWORD bytesRead = 0;
    BOOL result = ReadFile(file, buffer, header.storedSize, &bytesRead, nullptr);
    tools::ChunkCodec::Decode(buffer, static_cast<int32_t>(header.storedSize), static_cast<int32_t>(header.decodedSize));

    uint32_t slotBytes = static_cast<uint32_t>(self->ActiveSlotCount) * kSlotByteCount;
    __builtin_memcpy(self->Slots, buffer, slotBytes);
    return result;
}

/* 0x424E10: the row is header.secondary (the original masks the high word of the first dword with 0xFFFF) */
int32_t CC_THISCALL S4R_RandomMapSetup_ReadRow(RandomMapSetup *self, uint8_t *buffer, HANDLE file, tools::ChunkHeader header) {
    uint32_t rowIndex = header.secondary;
    if (rowIndex > 9) {
        return 0;
    }

    DWORD bytesRead = 0;
    BOOL result = ReadFile(file, buffer, header.storedSize, &bytesRead, nullptr);
    tools::ChunkCodec::Decode(buffer, static_cast<int32_t>(header.storedSize), static_cast<int32_t>(header.decodedSize));

    /* the name: 33 bytes at the row's place in RowNames */
    __builtin_memcpy(self->RowNames[rowIndex], buffer, kRowNameByteCount);

    int32_t rowCountNeeded = static_cast<int32_t>(rowIndex) + 1;
    if (self->ActiveRowCount < rowCountNeeded) {
        self->ActiveRowCount = rowCountNeeded;
    }

    /* the cells: two bytes per slot of the row, starting after the name in the chunk */
    uint32_t cellBytes = static_cast<uint32_t>(self->SlotCount()) * 2u;
    __builtin_memcpy(&self->Cells[rowIndex][0], buffer + kRowNameByteCount, cellBytes);
    return result;
}

} // namespace mapsupport
} // namespace editor
