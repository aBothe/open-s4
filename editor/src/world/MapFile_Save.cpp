/* MapFile_Save.cpp - 0x41C6B0 (see MapFile.hpp). Between the real chunks the editor writes chunks of random bytes with
 * random types; the order of the random draws is the original's. */
#include "editing/EditingFileChecksum.hpp"
#include "world/MapFile.hpp"

#include <string.h>
#include <windows.h>

#include "Original.hpp"
#include "editing/EditingRandomSequence.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "tools/ChunkCodec.hpp"
#include "tools/ToolGlobals.hpp"
#include "world/MapChunkType.hpp"
#include "world/MapFixup.hpp"
#include "world/MapGrids.hpp"
#include "world/MapTerrain.hpp"
#include "world/MapVersionBlock.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace world {

namespace {

uint32_t RandomBelow(uint32_t bound) { return editing::RandomSequence::NextBelow(bound); }

/* packs byteCount bytes of buffer into a chunk and writes it */
BOOL WriteChunk(HANDLE file, uint8_t *buffer, uint32_t type, uint32_t secondary, uint32_t byteCount, uint32_t count) {
    uint32_t size = tools::ChunkCodec::Encode(type, secondary, byteCount, buffer, count);
    DWORD written = 0;
    return WriteFile(file, buffer, size, &written, nullptr);
}

/* a chunk of 0x400 to 0xBFF random bytes with a type from 0x200 to 0x9FF, which the load skips */
BOOL WriteRandomChunk(HANDLE file, uint8_t *buffer) {
    int32_t byteCount = static_cast<int32_t>(RandomBelow(0x800) + 0x400);
    for (int32_t index = 0; index < byteCount; ++index)
        buffer[index] = static_cast<uint8_t>(RandomBelow(0x100));
    uint32_t secondary = RandomBelow(0x1000);
    uint32_t type = RandomBelow(0x800) + 0x200;
    return WriteChunk(file, buffer, type, secondary, static_cast<uint32_t>(byteCount), 0);
}

/* a chunk of four random bytes, of a marker type or the end */
BOOL WriteMarkerChunk(HANDLE file, uint8_t *buffer, uint32_t type) {
    uint32_t value = RandomBelow(0xFFFFFFFF);
    memcpy(buffer, &value, 4);
    return WriteChunk(file, buffer, type, 0, 4, 0);
}

/* a text of the map, with its terminating zero; guarded texts are saved only for maps with mapType bit 0 or 1 */
BOOL WriteTextChunk(HANDLE file, uint8_t *buffer, uint32_t type, uintptr_t textAddress, bool guarded) {
    char *text = reinterpret_cast<char *>(OriginalAddress(textAddress));
    uint32_t length = static_cast<uint32_t>(strlen(text));
    text[length] = '\0';
    ++length;
    if (guarded && !(GeneralInformation().mapType & 3))
        return TRUE;
    memcpy(buffer, text, length);
    return WriteChunk(file, buffer, type, 0, length, 0);
}

/* 0x1F, or 0x28 when the map uses something that version added (guess) */
uint32_t FileVersionNeeded() {
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    for (int32_t slot = 1; slot <= setup.SlotCount(); ++slot) {
        if (setup.SlotFirstValue(slot) == 4)
            return 0x28;
    }
    if (BuildingList() != nullptr && BuildingList()->HasRecordVariantFrom80To82())
        return 0x28;
    if (StackList() != nullptr && StackList()->HasKindFrom26To2A())
        return 0x28;
    if (SettlerList() != nullptr && SettlerList()->HasKindFrom3DTo41())
        return 0x28;
    return 0x1F;
}

/* the preview: 256 * 256 colour words (table 0x474C28 by landscape type), sampled from the ground grid */
void FillPreview(uint8_t *buffer) {
    const uint16_t *colourOfGroundType = reinterpret_cast<const uint16_t *>(OriginalAddress(uintptr_t(0x474C28)));
    uint16_t *preview = reinterpret_cast<uint16_t *>(buffer);
    /* 0x4455A0 holds 256.0f; the quotient is stored as a float, the products are truncated as 0x44455C does (a float
     * times an int below 2^11 is exact in double) */
    float scale = static_cast<float>(256.0 / static_cast<double>(tools::MapWidthGlobal()));
    for (int32_t row = 0; row < tools::MapWidthGlobal(); ++row) {
        int32_t cell = row * tools::MapWidthGlobal();
        for (int32_t column = 0; column < tools::MapWidthGlobal(); ++column, ++cell) {
            int32_t previewRow =
                static_cast<int32_t>(static_cast<double>(row) * static_cast<double>(scale)) << 8;
            uint8_t type = Ground()[cell].type;
            int32_t previewColumn = static_cast<int32_t>(static_cast<double>(column) * static_cast<double>(scale));
            preview[previewRow + previewColumn] = colourOfGroundType[type];
        }
    }
}

} // namespace

int32_t CC_CDECL MapFile::Save(const char *path, int32_t writeEditorMarker, int32_t writeSecondMarker) {
    MapVersionBlock version = {};
    version.editorVersion = 10;
    version.unknown12 = 1;
    memcpy(&version.mapDataVersion, MapDataBytes() + 0x51B94, 2);
    memcpy(&version.catalogVersion, ObjectCatalogBytes() + 0x490, 2);
    GeneralInformation().width = static_cast<uint32_t>(tools::MapWidthGlobal());
    int32_t changedAbove = 0;
    int32_t changedByBoth = 0;
    int32_t changedByLimit = 0;
    MapTerrain::SettleHeights(&changedAbove, &changedByBoth, &changedByLimit);
    if (BuildingList() != nullptr)
        BuildingList()->ClearCounter180C();

    uint32_t width = static_cast<uint32_t>(tools::MapWidthGlobal());
    uint8_t *buffer = static_cast<uint8_t *>(tools::AllocateEntryBytes(width * width * 4 + 0x18));
    if (buffer == nullptr)
        return 0;
    MapGrids::Fixup(tools::MapWidthGlobal(), kFixupMarkTerritory | kFixupConvertOldGroundTypes);

    auto restore = [&]() {
        MapGrids::Fixup(tools::MapWidthGlobal(), kFixupClearStateBits | kFixupShoreAndBorderGround);
    };
    auto fail = [&]() -> int32_t {
        restore();
        tools::FreeEntryBytes(buffer);
        return 0;
    };

    HANDLE file = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return fail();
    auto closeAndFail = [&]() -> int32_t {
        CloseHandle(file);
        return fail();
    };

    DWORD written = 0;
    uint32_t checksum = 0; /* written over at the end */
    WriteFile(file, &checksum, 4, &written, nullptr);
    uint32_t fileVersion = FileVersionNeeded();
    WriteFile(file, &fileVersion, 4, &written, nullptr);

    if (!WriteRandomChunk(file, buffer))
        return closeAndFail();
    memcpy(buffer, &version, sizeof(version));
    if (!WriteChunk(file, buffer, kMapChunkVersion, 0, sizeof(version), 0))
        return closeAndFail();
    memcpy(buffer, &GeneralInformation(), sizeof(MapGeneralInformation));
    if (!WriteChunk(file, buffer, kMapChunkGeneralInformation, 0, sizeof(MapGeneralInformation), 0))
        return closeAndFail();

    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    int32_t slotBytes = setup.CopySlots(buffer);
    if (!WriteChunk(file, buffer, kMapChunkPlayers, 0, static_cast<uint32_t>(slotBytes),
                    static_cast<uint32_t>(setup.SlotCount())))
        return closeAndFail();
    for (int32_t row = 0; row < setup.RowCount(); ++row) {
        int32_t rowBytes = setup.CopyRow(buffer, row);
        if (!WriteChunk(file, buffer, kMapChunkTeams, static_cast<uint32_t>(row), static_cast<uint32_t>(rowBytes),
                        static_cast<uint32_t>(setup.SlotCount())))
            return closeAndFail();
    }
    if (!WriteRandomChunk(file, buffer))
        return closeAndFail();
    if (writeEditorMarker != 0 && !WriteMarkerChunk(file, buffer, kMapChunkEditorMarker))
        return closeAndFail();
    if (writeSecondMarker != 0 && !WriteMarkerChunk(file, buffer, kMapChunkSecondMarker))
        return closeAndFail();
    if (!WriteRandomChunk(file, buffer))
        return closeAndFail();

    FillPreview(buffer);
    if (!WriteChunk(file, buffer, kMapChunkPreview, 0, 0x20000, 0x100))
        return closeAndFail();

    /* cells of water are blocked */
    for (int32_t cell = 0; cell < tools::MapWidthGlobal() * tools::MapWidthGlobal(); ++cell) {
        if (Ground()[cell].type <= 8 && !(CellInformation()[cell].flags & 1))
            CellInformation()[cell].flags |= 1;
    }
    width = static_cast<uint32_t>(tools::MapWidthGlobal());
    memcpy(buffer, CellInformation(), width * width * 4);
    if (!WriteChunk(file, buffer, kMapChunkCellInformation, 0, width * width * 4, width))
        return closeAndFail();
    if (!WriteRandomChunk(file, buffer))
        return closeAndFail();
    width = static_cast<uint32_t>(tools::MapWidthGlobal());
    memcpy(buffer, Ground(), width * width * 4);
    if (!WriteChunk(file, buffer, kMapChunkGround, 0, width * width * 4, width))
        return closeAndFail();
    if (!WriteRandomChunk(file, buffer))
        return closeAndFail();

    /* the lists close the file themselves when a write fails */
    if (SettlerList() != nullptr && SettlerList()->count > 0 && SettlerList()->SaveChunk(buffer, file) == 0)
        return fail();
    if (BuildingList() != nullptr && BuildingList()->HasRecordOfKind(-1) &&
        BuildingList()->WriteRecords(buffer, file) == 0)
        return fail();
    if (StackList() != nullptr && StackList()->count > 0 && StackList()->SaveChunk(buffer, file) == 0)
        return fail();

    if (GeneralInformation().mapType & 3) {
        memcpy(buffer, reinterpret_cast<const void *>(OriginalAddress(uintptr_t(0x485258))), 0x53);
        if (!WriteChunk(file, buffer, kMapChunkVictoryConditions, 0, 0x53, 0))
            return closeAndFail();
    }
    if (!WriteTextChunk(file, buffer, kMapChunkText0B, 0x4879E8, true))
        return closeAndFail();
    if (!WriteTextChunk(file, buffer, kMapChunkText0E, 0x4859E4, true))
        return closeAndFail();
    if (!WriteTextChunk(file, buffer, kMapChunkText0C, 0x4899F4, true))
        return closeAndFail();
    if (!WriteTextChunk(file, buffer, kMapChunkText0F, 0x48B9F4, true))
        return closeAndFail();
    if (!WriteTextChunk(file, buffer, kMapChunkText10, 0x47512C, false))
        return closeAndFail();
    if (!WriteRandomChunk(file, buffer))
        return closeAndFail();
    if (!WriteMarkerChunk(file, buffer, kMapChunkEnd))
        return closeAndFail();

    /* the file is padded to a multiple of four with the bytes of its remainder's dword */
    int32_t remainder = static_cast<int32_t>(GetFileSize(file, nullptr) & 3);
    if (remainder > 0)
        WriteFile(file, &remainder, static_cast<DWORD>(4 - remainder), &written, nullptr);
    uint32_t checksumFailed = 0;
    checksum = editing::S4R_ReadFileBodyChecksum(file, &checksumFailed);
    SetFilePointer(file, 0, nullptr, FILE_BEGIN);
    WriteFile(file, &checksum, 4, &written, nullptr);
    CloseHandle(file);
    if (checksumFailed != 0)
        return fail();
    tools::FreeEntryBytes(buffer);
    restore();
    return 1;
}

} // namespace world
} // namespace editor
