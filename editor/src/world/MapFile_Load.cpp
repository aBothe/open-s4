/* MapFile_Load.cpp - 0x41BC20 (see MapFile.hpp). */
#include "world/MapFile.hpp"

#include <string.h>
#include <windows.h>

#include "Original.hpp"
#include "io/Cipher.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "tools/ChunkCodec.hpp"
#include "tools/ChunkHeader.hpp"
#include "tools/MapObjectCells.hpp"
#include "tools/ToolGlobals.hpp"
#include "world/MapChunkType.hpp"
#include "world/MapFixup.hpp"
#include "world/MapGrids.hpp"
#include "world/MapLoadResult.hpp"
#include "world/MapVersionBlock.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace world {

namespace {

/* 0x424D40 and 0x424E10 (thiscall on the random map setup: buffer, file, the chunk header by value; not ported) */
using SetupLoadFunction = int32_t(CC_THISCALL *)(mapsupport::RandomMapSetup *self, void *buffer, void *file,
                                                 tools::ChunkHeader header);
using VirtualSlotZero = void(CC_THISCALL *)(void *self);

void CallSlotZero(void *object) {
    void **vtable = *static_cast<void ***>(object);
    reinterpret_cast<VirtualSlotZero>(vtable[0])(object);
}

/* reads the packed bytes of a chunk into buffer and unpacks them in place; returns ReadFile's result */
BOOL ReadChunkData(HANDLE file, uint8_t *buffer, const tools::ChunkHeader &header) {
    DWORD bytesRead = 0;
    BOOL result = ReadFile(file, buffer, header.storedSize, &bytesRead, nullptr);
    tools::ChunkCodec::Decode(buffer, static_cast<int32_t>(header.storedSize), static_cast<int32_t>(header.decodedSize));
    return result;
}

/* the chunks whose unpacked bytes are copied to a global text or record */
void *TextBufferOf(uint16_t type) {
    switch (type) {
    case kMapChunkText0B: return reinterpret_cast<void *>(uintptr_t(0x4879E8));
    case kMapChunkText0C: return reinterpret_cast<void *>(uintptr_t(0x4899F4));
    case kMapChunkText0E: return reinterpret_cast<void *>(uintptr_t(0x4859E4));
    case kMapChunkText0F: return reinterpret_cast<void *>(uintptr_t(0x48B9F4));
    default: return reinterpret_cast<void *>(uintptr_t(0x47512C)); /* kMapChunkText10 */
    }
}

bool IsValidMapWidth(uint32_t width) { return width >= 0x100 && width <= 0x400 && (width & 0x3F) == 0; }

/* the conversions of maps saved by older versions, and the refresh after every load */
void FinishLoad(MapVersionBlock &version, int32_t loadedWidth, int32_t *mapWidth) {
    MapGrids::Fixup(loadedWidth, kFixupClearStateBits);
    uint16_t editorVersion = version.editorVersion;
    if (editorVersion < 4)
        MapGrids::Fixup(tools::MapWidthGlobal(), kFixupNoEffect);
    if (editorVersion < 3) {
        MapGrids::Fixup(tools::MapWidthGlobal(), kFixupClearStateByte);
        MapGrids::Fixup(tools::MapWidthGlobal(), kFixupBlockByGroundTable);
    }
    if (editorVersion < 6) {
        MapGrids::Fixup(tools::MapWidthGlobal(), kFixupCopyShadingFlags);
        MapGrids::Fixup(tools::MapWidthGlobal(), kFixupClearShading);
    }
    if (editorVersion < 9) {
        const uint8_t *groundTypeBits = reinterpret_cast<const uint8_t *>(uintptr_t(0x485130));
        for (int32_t cell = 0; cell < tools::MapWidthGlobal() * tools::MapWidthGlobal(); ++cell)
            CellInformation()[cell].flags = static_cast<uint8_t>((groundTypeBits[Ground()[cell].type] >> 4) & 1);
        MapGrids::Fixup(tools::MapWidthGlobal(), kFixupClearShading);
        version.mapDataVersion = 0xFFFF;
        version.catalogVersion = 0xFFFF;
    }
    if (editorVersion < 8) {
        for (int32_t cell = 0; cell < tools::MapWidthGlobal() * tools::MapWidthGlobal(); ++cell) {
            uint8_t object = CellInformation()[cell].object;
            if (object >= 0x5E && (object <= 0x62 || object == 0x66)) {
                CellInformation()[cell].object = 0;
                CellWords()[cell] = 0;
            }
        }
        version.catalogVersion = 0xFFFF;
    }

    if (MapDataBytes() != nullptr) {
        uint32_t current = *reinterpret_cast<const uint32_t *>(MapDataBytes() + 0x51B94);
        if (version.mapDataVersion != current && BuildingList() != nullptr) {
            MapGrids::Fixup(loadedWidth, kFixupBlockEdgeCells);
            BuildingList()->PlaceAllRecords(); /* the original passes the path, which the callee ignores */
        }
    }
    if (MapObjectList() != nullptr && ObjectCatalogBytes() != nullptr) {
        uint32_t current = *reinterpret_cast<const uint32_t *>(ObjectCatalogBytes() + 0x490);
        if (current != version.catalogVersion)
            reinterpret_cast<tools::MapObjectCells *>(MapObjectList())->ReaddObjects();
    }

    uint32_t width = static_cast<uint32_t>(*mapWidth);
    memset(MinimapGrid(), 0, width * width * 2);
    width = static_cast<uint32_t>(*mapWidth);
    memset(CellWords(), 0, width * width * 2);
    if (MapObjectList() != nullptr)
        CallSlotZero(MapObjectList());
    if (BuildingList() != nullptr)
        BuildingList()->MarkBorderCells();
    MapGrids::Fixup(loadedWidth, kFixupResetMapObjects | kFixupBlockEdgeCells | kFixupShoreAndBorderGround | 1);
    if (SettlerList() != nullptr)
        CallSlotZero(SettlerList());
    if (StackList() != nullptr)
        CallSlotZero(StackList());
    if (BuildingList() != nullptr)
        BuildingList()->StampRecordCells();
    mapsupport::RandomMapSetup::StampSlotsIntoMinimap();
    Original<void(CC_CDECL *)(int32_t, int32_t)>(0x424640)(*mapWidth, 1); /* redraws the minimap (guess) */
    SetGfxLayerAccess()(Engine(), *mapWidth, Ground());
}

} // namespace

int32_t CC_CDECL MapFile::Load(const char *path, int32_t *mapWidth) {
    int32_t loadedWidth = 0; /* the original leaves it unset when the file has no cell information chunk */
    MapVersionBlock version = {};
    uint32_t currentWidth = static_cast<uint32_t>(tools::MapWidthGlobal());
    uint8_t *buffer = static_cast<uint8_t *>(tools::AllocateEntryBytes(currentWidth * currentWidth * 4 + 0x18));
    if (buffer == nullptr)
        return kMapOutOfMemory;
    bool editorMarkerSeen = false;
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        tools::FreeEntryBytes(buffer);
        return kMapNotOpened;
    }
    auto fail = [&](MapLoadResult result) -> int32_t {
        CloseHandle(file);
        tools::FreeEntryBytes(buffer);
        return result;
    };

    DWORD bytesRead = 0;
    uint32_t storedChecksum = 0;
    ReadFile(file, &storedChecksum, 4, &bytesRead, nullptr);
    uint32_t checksumFailed = 0;
    /* 0x428C30 (cdecl, file, error flag out): the checksum of the file behind its first eight bytes */
    uint32_t checksum = Original<uint32_t(CC_CDECL *)(HANDLE, uint32_t *)>(0x428C30)(file, &checksumFailed);
    if (checksumFailed != 0)
        return fail(kMapOutOfMemory);
    if (checksum != storedChecksum)
        return fail(kMapChecksumWrong);
    SetFilePointer(file, 4, nullptr, FILE_BEGIN);
    uint32_t fileVersion = 0;
    ReadFile(file, &fileVersion, 4, &bytesRead, nullptr);
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    setup.Reset();
    if (fileVersion != 0x1F && fileVersion != 0x28)
        return fail(kMapWrongVersion);

    tools::ChunkHeader header = {};
    BOOL headerRead = ReadFile(file, &header, sizeof(header), &bytesRead, nullptr);
    S4R_ArchiveDecrypt(&header, sizeof(header));
    if (!headerRead)
        return fail(kMapDamaged);

    for (;;) {
        switch (header.type) {
        case kMapChunkEnd:
            break;
        case kMapChunkGeneralInformation: {
            BOOL result = ReadChunkData(file, buffer, header);
            memcpy(&GeneralInformation(), buffer, sizeof(MapGeneralInformation));
            if (!result)
                return fail(kMapDamaged);
            break;
        }
        case kMapChunkVersion: {
            BOOL result = ReadChunkData(file, buffer, header);
            memcpy(&version, buffer, sizeof(version));
            if (!result)
                return fail(kMapDamaged);
            break;
        }
        case kMapChunkPlayers: {
            int32_t result = Original<SetupLoadFunction>(0x424D40)(&setup, buffer, file, header);
            GeneralInformation().playerCount = static_cast<uint32_t>(setup.SlotCount());
            if (result == 0)
                return fail(kMapDamaged);
            break;
        }
        case kMapChunkTeams:
            if (Original<SetupLoadFunction>(0x424E10)(&setup, buffer, file, header) == 0)
                return fail(kMapDamaged);
            break;
        case kMapChunkPreview:
            if (SetFilePointer(file, static_cast<LONG>(header.storedSize), nullptr, FILE_CURRENT) == INVALID_SET_FILE_POINTER)
                return fail(kMapDamaged);
            break;
        case kMapChunkCellInformation: {
            if (!editorMarkerSeen)
                return fail(kMapNotEditable);
            int32_t width = static_cast<int32_t>(header.count);
            loadedWidth = width;
            if (width < 0x100 || width > 0x400 || (width & 0x3F) != 0)
                return fail(kMapDamaged);
            *mapWidth = width;
            tools::MapWidthGlobal() = width;
            tools::FreeEntryBytes(buffer);
            buffer = static_cast<uint8_t *>(
                tools::AllocateEntryBytes(static_cast<uint32_t>(width) * static_cast<uint32_t>(width) * 4 + 0x18));
            if (buffer == nullptr) {
                CloseHandle(file);
                return kMapOutOfMemory;
            }
            MapGrids::Release();
            /* the new grids start with default general information: keep the one read from the file */
            MapGeneralInformation saved = GeneralInformation();
            if (MapGrids::Allocate(loadedWidth) == 0)
                return fail(kMapOutOfMemory);
            DWORD read = 0;
            GeneralInformation() = saved;
            BOOL result = ReadFile(file, buffer, header.storedSize, &read, nullptr);
            tools::ChunkCodec::Decode(buffer, static_cast<int32_t>(header.storedSize),
                                      static_cast<int32_t>(header.decodedSize));
            if (!result)
                return fail(kMapDamaged);
            memcpy(CellInformation(), buffer, header.decodedSize);
            break;
        }
        case kMapChunkGround: {
            if (!editorMarkerSeen)
                return fail(kMapNotEditable);
            if (!IsValidMapWidth(header.count) || header.count != static_cast<uint32_t>(*mapWidth))
                return fail(kMapDamaged);
            if (!ReadChunkData(file, buffer, header))
                return fail(kMapDamaged);
            memcpy(Ground(), buffer, header.decodedSize);
            break;
        }
        case kMapChunkSettlers:
            if (SettlerList()->LoadChunk(buffer, file, header) == 0)
                return fail(kMapDamaged);
            if (!editorMarkerSeen)
                return fail(kMapNotEditable);
            break;
        case kMapChunkBuildings:
            if (BuildingList()->LoadRecords(buffer, file, header) == 0)
                return fail(kMapDamaged);
            if (!editorMarkerSeen)
                return fail(kMapNotEditable);
            break;
        case kMapChunkStacks:
            if (StackList()->LoadChunk(buffer, file, header) == 0)
                return fail(kMapDamaged);
            if (!editorMarkerSeen)
                return fail(kMapNotEditable);
            break;
        case kMapChunkVictoryConditions:
            if (!ReadChunkData(file, buffer, header))
                return fail(kMapDamaged);
            if (!editorMarkerSeen)
                return fail(kMapNotEditable);
            memcpy(reinterpret_cast<void *>(uintptr_t(0x485258)), buffer, 0x53);
            break;
        case kMapChunkText0B:
        case kMapChunkText0C:
        case kMapChunkText0E:
        case kMapChunkText0F:
        case kMapChunkText10:
            if (!ReadChunkData(file, buffer, header))
                return fail(kMapDamaged);
            if (!editorMarkerSeen)
                return fail(kMapNotEditable);
            memcpy(TextBufferOf(header.type), buffer, header.decodedSize);
            break;
        case kMapChunkEditorMarker:
            editorMarkerSeen = true;
            if (SetFilePointer(file, static_cast<LONG>(header.storedSize), nullptr, FILE_CURRENT) == INVALID_SET_FILE_POINTER)
                return fail(kMapWrongVersion);
            break;
        default:
            if (SetFilePointer(file, static_cast<LONG>(header.storedSize), nullptr, FILE_CURRENT) == INVALID_SET_FILE_POINTER)
                return fail(kMapWrongVersion);
            break;
        }
        if (header.type == kMapChunkEnd)
            break;
        headerRead = ReadFile(file, &header, sizeof(header), &bytesRead, nullptr);
        S4R_ArchiveDecrypt(&header, sizeof(header));
        if (!headerRead)
            return fail(kMapDamaged);
    }

    CloseHandle(file);
    tools::FreeEntryBytes(buffer);
    FinishLoad(version, loadedWidth, mapWidth);
    return kMapLoaded;
}

} // namespace world
} // namespace editor
