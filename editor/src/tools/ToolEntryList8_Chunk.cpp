/* ToolEntryList8_Chunk.cpp - loading and saving of the 8-byte entry list as a map chunk (0x412410, 0x412480) and the cell
 * marks of its entries (0x4124F0). */
#include "views/HexSpiral.hpp"
#include "tools/ToolEntryList8.hpp"

#include <string.h>
#include <windows.h>

#include "Original.hpp"
#include "tools/ChunkCodec.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

constexpr uint32_t kChunkTypeEntries8 = 9;

/* 0x4286C0 (cdecl, three arguments: the two offsets to fill, the radius; a radius of 0 steps to the next cell). Guess: a
 * walk over the hexagonal neighbourhood. */
inline void NextNeighbourOffset(int32_t *offsetX, int32_t *offsetY, int32_t radius) {
    views::S4R_NextSpiralOffset(offsetX, offsetY, radius);
}

} // namespace

int32_t ToolEntryList8::LoadChunk(void *buffer, void *file, const ChunkHeader &header) {
    DWORD bytesRead = 0;
    BOOL readResult = ReadFile(file, buffer, header.storedSize, &bytesRead, nullptr);
    ChunkCodec::Decode(static_cast<uint8_t *>(buffer), static_cast<int32_t>(header.storedSize),
                       static_cast<int32_t>(header.decodedSize));
    count = static_cast<int32_t>(header.count);
    if (static_cast<int32_t>(header.count) > capacity) {
        count = capacity;
    }
    memcpy(entries, buffer, static_cast<uint32_t>(count) * sizeof(ToolEntry8));
    return readResult;
}

int32_t ToolEntryList8::SaveChunk(void *buffer, void *file) {
    memcpy(buffer, entries, static_cast<uint32_t>(count) * sizeof(ToolEntry8));
    uint32_t writeSize = ChunkCodec::Encode(kChunkTypeEntries8, 0, static_cast<uint32_t>(count) * sizeof(ToolEntry8),
                                            static_cast<uint8_t *>(buffer), static_cast<uint32_t>(count));
    DWORD written = 0;
    if (!WriteFile(file, buffer, writeSize, &written, nullptr)) {
        CloseHandle(file);
        return 0;
    }
    return 1;
}

int32_t ToolEntryList8::MarkEntryCells() {
    for (int32_t index = 0; index < count; ++index) {
        int32_t offsetX;
        int32_t offsetY;
        NextNeighbourOffset(&offsetX, &offsetY, 1);
        for (int32_t step = 7; step != 0; --step) {
            const ToolEntry8 &entry = entries[index];
            int32_t cellX = entry.x + offsetX;
            int32_t cellY = entry.y + offsetY;
            int32_t width = MapWidthGlobal();
            if (cellX >= 0 && cellX < width && cellY >= 0 && cellY < width) {
                CellFlagsGlobal()[cellY * width + cellX] |= 8;
                /* the word is written at the entry's own cell, not at the neighbour */
                CellWordsGlobal()[entry.y * MapWidthGlobal() + entry.x] =
                    static_cast<uint16_t>(((entry.value + 0xF) << 8) + entry.kind);
            }
            NextNeighbourOffset(&offsetX, &offsetY, 0);
        }
    }
    return count;
}

int32_t CC_THISCALL S4R_ToolEntryList8_LoadChunk(ToolEntryList8 *self, void *buffer, void *file, ChunkHeader header) {
    return self->LoadChunk(buffer, file, header);
}

int32_t CC_THISCALL S4R_ToolEntryList8_SaveChunk(ToolEntryList8 *self, void *buffer, void *file) {
    return self->SaveChunk(buffer, file);
}

int32_t CC_THISCALL S4R_ToolEntryList8_MarkEntryCells(ToolEntryList8 *self) { return self->MarkEntryCells(); }

} // namespace tools
} // namespace editor

namespace editor {
namespace tools {

/* 0x411B80: the destructor body of ToolStackList. The vtable stores of the original (0x445BF4, then the base's 0x445BFC)
 * are not needed: nothing reads the vptr of an object after this. */
void ToolEntryList8::ReleaseDerived() { FreeEntryBytes(entries); }

void CC_THISCALL S4R_ToolEntryList8_ReleaseDerived(ToolEntryList8 *self) { self->ReleaseDerived(); }

} // namespace tools
} // namespace editor
