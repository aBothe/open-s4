/*
 * MapReader_Open.cpp - MapReader::Open (MapAccess.dll 0x19C01130, MA_OpenMapFile) and the file checksum.
 */
#include <windows.h>
#include <string.h>
#include "engine/mapaccess/MapReader.hpp"
#include "io/Cipher.hpp"
#include "util/GameHeap.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* the chunk headers are encrypted with the archive key (0x19C02630, the key at 0x19C09034) */
const char kChunkHeaderKey[] = "01234567890123456789";

/* CRC-16 with the reflected polynomial 0xA001: the table the DLL's initialiser 0x19C027C0 builds at 0x19C0A100 */
struct ChecksumTable {
    uint16_t entries[256];

    constexpr ChecksumTable() : entries()
    {
        for (unsigned i = 0; i < 256; i++) {
            unsigned value = i;
            for (int bit = 0; bit < 8; bit++)
                value = (value & 1) ? (value >> 1) ^ 0xA001 : value >> 1;
            entries[i] = static_cast<uint16_t>(value);
        }
    }
};

constexpr ChecksumTable kChecksumTable;

} /* namespace */

/* the two bytes of the result are swapped; a length <= 0 gives 0 */
uint16_t MapReader::Checksum(const uint8_t *data, int length)
{
    unsigned crc = 0;
    for (int i = 0; i < length; i++)
        crc = (crc >> 8) ^ kChecksumTable.entries[(crc ^ data[i]) & 0xFF];
    return static_cast<uint16_t>((crc << 8) | (crc >> 8));
}

/* the checksum of the whole file from byte 8 on; failed when the file does not fit in memory */
uint16_t MapReader::FileChecksum(void *file, bool &failed)
{
    failed = false;
    SetFilePointer(file, 0, nullptr, FILE_BEGIN);
    const unsigned size = GetFileSize(file, nullptr);
    uint8_t *content = util::NewBytes<uint8_t>(size);
    if (content == nullptr) {
        failed = true;
        return 0;
    }
    DWORD readCount = 0;
    ReadFile(file, content, size, &readCount, nullptr);
    const uint16_t checksum = Checksum(content + 8, static_cast<int>(size - 8));
    util::Free(content);
    return checksum;
}

void MapReader::Open(const wchar_t *path, int *checksum, int *error, int verifyChecksum)
{
    ReleaseBuffers();
    ResetState();
    *checksum = 0;

    uint8_t *buffer = util::NewBytes<uint8_t>(kChunkBufferBytes);
    if (buffer == nullptr) {
        *error = kOutOfMemory;
        return;
    }

    Error result = kOk;
    /* allocated in the order 0, 2, 1, 3 */
    static const int kTextOrder[4] = {0, 2, 1, 3};
    for (int index : kTextOrder) {
        char *text = util::NewBytes<char>(kDescriptionTextBytes);
        if (text == nullptr) {
            result = kOutOfMemory;
            break;
        }
        memset(text, 0, kDescriptionTextBytes);
        s_state.descriptionTexts[index] = text;
    }

    if (result == kOk) {
        /* the DLL's _bstr_t conversion of the path (0x19C05B13) */
        const int pathBytes = 2 * lstrlenW(path) + 2;
        char *narrowPath = util::NewBytes<char>(pathBytes);
        narrowPath[0] = 0;
        WideCharToMultiByte(CP_ACP, 0, path, -1, narrowPath, pathBytes, nullptr, nullptr);
        HANDLE file = CreateFileA(narrowPath, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                                  nullptr);
        util::Free(narrowPath);
        if (file == INVALID_HANDLE_VALUE) {
            result = kCannotOpen;
        } else {
            result = ReadMap(file, buffer, checksum, verifyChecksum);
            CloseHandle(file);
        }
    }

    util::Free(buffer);
    if (result != kOk) {
        /* the preview, if already read, stays until the next open or close */
        for (char *&text : s_state.descriptionTexts) {
            util::Free(text);
            text = nullptr;
        }
    } else {
        s_state.open = 1;
    }
    *error = result;
}

MapReader::Error MapReader::ReadMap(void *file, uint8_t *buffer, int *checksum, int verifyChecksum)
{
    DWORD readCount = 0;
    int storedChecksum = 0; /* the original leaves it and the version unset when the file is shorter */
    ReadFile(file, &storedChecksum, 4, &readCount, nullptr);
    *checksum = storedChecksum;
    if (verifyChecksum) {
        bool failed;
        const int actual = FileChecksum(file, failed);
        if (failed)
            return kOutOfMemory;
        if (actual != storedChecksum)
            return kChecksumMismatch;
    }

    SetFilePointer(file, 4, nullptr, FILE_BEGIN);
    int version = 0;
    ReadFile(file, &version, 4, &readCount, nullptr);
    s_state.catalog.Reset();
    if (version == 40)
        s_state.isVersion40 = 1;
    else if (version != 31)
        return kBadFormat;

    ChunkHeader header;
    static_assert(sizeof(ChunkHeader) == 24, "MapReader::ChunkHeader");
    memset(&header, 0, sizeof header);
    for (bool first = true;; first = false) {
        const BOOL headerRead = ReadFile(file, &header, sizeof header, &readCount, nullptr);
        io::CBlockCipher::DecryptWithKey(kChunkHeaderKey, &header, sizeof header);
        if (!headerRead)
            return kBadChunk;
        /* a file that ends before the first header: the original dispatches on unset stack memory, so its result is
           undefined (0 and 4 were seen); here it is 4. A later missing header leaves the previous one, decrypted once more,
           as in the original */
        if (first && readCount == 0)
            return kBadFormat;
        const unsigned type = header.type & 0xFFFF;
        if (type == kLastChunk)
            return kOk;
        const Error error = ReadChunk(file, buffer, header, verifyChecksum);
        if (error != kOk)
            return error;
        if (type == kEndChunk)
            return kOk;
    }
}

/* one chunk after its header. The data of a type that is not listed is skipped */
MapReader::Error MapReader::ReadChunk(void *file, uint8_t *buffer, const ChunkHeader &header, int verifyChecksum)
{
    const unsigned packedSize = header.packedSize;
    const int unpackedSize = static_cast<int>(header.unpackedSize);
    DWORD readCount = 0;
    /* the read of the packed data is not checked; the unpacking is */
    const auto readAndUnpack = [&](uint8_t *to) {
        ReadFile(file, to, packedSize, &readCount, nullptr);
        return UnpackInPlace(to, static_cast<int>(packedSize), unpackedSize);
    };
    const auto skip = [&]() {
        return SetFilePointer(file, static_cast<LONG>(packedSize), nullptr, FILE_CURRENT) != INVALID_SET_FILE_POINTER
                   ? kOk : kBadFormat;
    };
    /* the text is copied without a range check (bug of the original kept) */
    const auto readText = [&](int index) {
        if (!readAndUnpack(buffer))
            return kBadFormat;
        memcpy(s_state.descriptionTexts[index], buffer, static_cast<unsigned>(unpackedSize));
        return kOk;
    };

    switch (header.type & 0xFFFF) {
    case kEndChunk:
        return kOk;
    case kGeneralChunk: {
        const bool unpacked = readAndUnpack(buffer);
        memcpy(&s_state.general, buffer, sizeof s_state.general);
        return unpacked ? kOk : kBadChunk;
    }
    case kDataChecksumChunk: {
        const bool unpacked = readAndUnpack(buffer);
        memcpy(&s_state.dataChecksums, buffer, sizeof s_state.dataChecksums);
        return unpacked ? kOk : kBadChunk;
    }
    case kPlayerChunk: {
        const int readOk =
            s_state.catalog.ReadRecords(buffer, file, packedSize, unpackedSize, header.parameter);
        s_state.general.numberOfPlayers = static_cast<int>(s_state.catalog.recordCount);
        return readOk ? kOk : kBadChunk;
    }
    case kSetupChunk:
        return s_state.catalog.ReadSetup(buffer, file, header.type >> 16, packedSize, unpackedSize) ? kOk : kBadChunk;
    case kPreviewChunk: {
        if (!verifyChecksum)
            return skip();
        const int size = static_cast<int>(header.parameter);
        s_state.previewSize = header.parameter;
        if (size < 0x80 || size > 0x400)
            return kBadChunk;
        util::Free(s_state.previewPixels);
        s_state.previewPixels = util::NewBytes<uint8_t>(static_cast<unsigned>(size * size * 2));
        if (s_state.previewPixels == nullptr)
            return kOutOfMemory;
        return readAndUnpack(s_state.previewPixels) ? kOk : kBadChunk;
    }
    case kSetupMarkerChunk7:
        s_state.hasChunk7 = 1;
        return skip();
    case kSetupMarkerChunk8:
        s_state.hasChunk8 = 1;
        return skip();
    case kMarkerChunk9:
        s_state.hasChunk9 = 1;
        return skip();
    case kDescriptionChunk0:
        return readText(0);
    case kDescriptionChunk1:
        return readText(1);
    case kDescriptionChunk2:
        return readText(2);
    case kDescriptionChunk3:
        return readText(3);
    case kEditorMapChunk:
        s_state.isEditorMap = 1;
        return skip();
    case kCampaignMapChunk:
        s_state.isCampaignMap = 1;
        return skip();
    default:
        return skip();
    }
}

} /* namespace mapaccess */
} /* namespace engine */
