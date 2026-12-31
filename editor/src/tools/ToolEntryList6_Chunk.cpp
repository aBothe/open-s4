/* ToolEntryList6_Chunk.cpp - loading and saving of the 6-byte entry list as a map chunk (0x412700, 0x4127E0). */
#include "tools/ToolEntryList6.hpp"

#include <string.h>
#include <windows.h>

#include "tools/ChunkCodec.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

constexpr uint32_t kChunkTypeEntries6 = 7;

} // namespace

int32_t ToolEntryList6::LoadChunk(void *buffer, void *file, const ChunkHeader &header) {
    DWORD bytesRead = 0;
    BOOL readResult = ReadFile(file, buffer, header.storedSize, &bytesRead, nullptr);
    ChunkCodec::Decode(static_cast<uint8_t *>(buffer), static_cast<int32_t>(header.storedSize),
                       static_cast<int32_t>(header.decodedSize));
    count = static_cast<int32_t>(header.count);
    if (static_cast<int32_t>(header.count) > capacity) {
        count = capacity;
    }
    memcpy(entries, buffer, static_cast<uint32_t>(count) * sizeof(ToolEntry6));
    /* drop the entries outside the map. bug of the original kept: the last entry, moved into the gap, is not checked */
    for (int32_t index = 0; index < count; ++index) {
        const ToolEntry6 &entry = entries[index];
        int32_t width = MapWidthGlobal();
        if (entry.x >= width || entry.y >= width) {
            count = count - 1;
            entries[index] = entries[count];
        }
    }
    return readResult;
}

int32_t ToolEntryList6::SaveChunk(void *buffer, void *file) {
    memcpy(buffer, entries, static_cast<uint32_t>(count) * sizeof(ToolEntry6));
    uint32_t writeSize = ChunkCodec::Encode(kChunkTypeEntries6, 0, static_cast<uint32_t>(count) * sizeof(ToolEntry6),
                                            static_cast<uint8_t *>(buffer), static_cast<uint32_t>(count));
    DWORD written = 0;
    if (!WriteFile(file, buffer, writeSize, &written, nullptr)) {
        CloseHandle(file);
        return 0;
    }
    return 1;
}

int32_t CC_THISCALL S4R_ToolEntryList6_LoadChunk(ToolEntryList6 *self, void *buffer, void *file, ChunkHeader header) {
    return self->LoadChunk(buffer, file, header);
}

int32_t CC_THISCALL S4R_ToolEntryList6_SaveChunk(ToolEntryList6 *self, void *buffer, void *file) {
    return self->SaveChunk(buffer, file);
}

} // namespace tools
} // namespace editor
