/* ObjectRecordList_Chunk.cpp - loading of the object records from their map chunk (0x414430; saving is WriteRecords). */
#include "objects/ObjectRecordList.hpp"

#include <string.h>
#include <windows.h>

#include "objects/ObjectKinds.hpp"
#include "tools/ChunkCodec.hpp"

namespace editor {
namespace objects {

int32_t ObjectRecordList::LoadRecords(void *buffer, void *file, const tools::ChunkHeader &header) {
    DWORD bytesRead = 0;
    BOOL readResult = ReadFile(file, buffer, header.storedSize, &bytesRead, nullptr);
    tools::ChunkCodec::Decode(static_cast<uint8_t *>(buffer), static_cast<int32_t>(header.storedSize),
                              static_cast<int32_t>(header.decodedSize));
    count = static_cast<int32_t>(header.count);
    if (static_cast<int32_t>(header.count) > capacity) {
        count = capacity;
    }
    memcpy(records, buffer, static_cast<uint32_t>(count) * sizeof(ObjectRecord));

    for (int32_t index = 0; index < count; ++index) {
        if (!ObjectKinds::IsKindFrom46To48(records[index].variant)) {
            continue;
        }
        const uint8_t *bytes = records[index].footprint;
        /* not ObjectFootprint::LoadBytes: the middle row of the record is left out and its third row takes that place */
        ObjectFootprint footprint;
        footprint.values[0] = bytes[0];
        footprint.values[1] = bytes[6];
        footprint.values[2] = 0;
        footprint.values[3] = bytes[1];
        footprint.values[4] = bytes[7];
        footprint.values[5] = 0;
        footprint.values[6] = bytes[2];
        footprint.values[7] = bytes[8];
        footprint.values[8] = 0;
        if (ObjectFootprint::FitsKind(&footprint, records[index].variant) && records[index].placed != 0) {
            continue;
        }
        MessageBoxA(GetActiveWindow(),
                    "Illegal garrison setting detected. Reset to default garrison!\r\n"
                    "(That is 1 swordsman) Check all tower and castles!",
                    "LoadBuildings:", MB_ICONWARNING);
        records[index].footprint[0] = 1;
        for (int32_t cell = 1; cell < 9; ++cell) {
            records[index].footprint[cell] = 0;
        }
        records[index].placed = 1;
    }
    return readResult;
}

int32_t CC_THISCALL S4R_ObjectRecordList_LoadRecords(ObjectRecordList *self, void *buffer, void *file,
                                                     tools::ChunkHeader header) {
    return self->LoadRecords(buffer, file, header);
}

} // namespace objects
} // namespace editor
