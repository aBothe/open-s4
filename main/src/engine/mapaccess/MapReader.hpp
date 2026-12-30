/*
 * MapReader.hpp - engine::mapaccess::MapReader, what the game asks about a map or savegame file: the rebuild of
 * MapAccess.dll, which is not loaded (launcher/launcher.cpp). The members with an export's name do what MA_<name> did;
 * the addresses are MapAccess.dll's (image base 0x19C00000). One file is open at a time.
 *
 * The file: a checksum (CRC-16 of everything from byte 8), the format version (31 or 40), then chunks. A chunk is a
 * 24-byte header, encrypted with the archive key, and packed data; a header of type 0 ends the file.
 *
 * The DLL's other code (chunk packing and encoding, file encryption, catalog editing) had no caller: the game does not
 * write maps through it.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPREADER_HPP
#define S4R_ENGINE_MAPACCESS_MAPREADER_HPP

#include "msvc6.h"
#include "engine/mapaccess/MapCatalog.hpp"

namespace engine {
namespace mapaccess {

class MapReader {
public:
    /* the result of Open (1 to 5 of the original; its 7, "a map is open", cannot happen as Open closes first) */
    enum Error {
        kOk                = 0,
        kChecksumMismatch  = 1,
        kOutOfMemory       = 2,
        kBadChunk          = 3, /* a header, a setup, player or general chunk, or the preview */
        kBadFormat         = 4, /* unknown version, or a text or skipped chunk failed */
        kCannotOpen        = 5,
    };

    /* 0x19C01130 (stdcall; ret 0x10): closes, then reads the file. *checksum is the stored checksum; with
       verifyChecksum it is compared with the file and the preview chunk is loaded */
    static void Open(const wchar_t *path, int *checksum, int *error, int verifyChecksum);
    static void Close();                                                                 /* 0x19C01E70 */
    static void GetNumberOfPlayers(int *out);                                            /* 0x19C01E80 */
    static void GetNumberOfSetups(int *out);                                             /* 0x19C01EA0 */
    /* 0x19C01ED0 (ret 0x28). Player 1-based, setup 0-based. Out of range or closed: the empty text for both names, and
       *team (read first) is copied to race, x, y, type and isFull. The names are new BSTRs */
    static void GetPlayerData(int player, int setup, int *race, int *x, int *y, wchar_t **playerName, wchar_t **setupName,
                              int *type, int *isFull, int *team);
    static void GetMapData(int *size, int *type, int *flags, int *startResourceLevel, int *hasNoSetupChunks); /* 0x19C02090 */
    /* 0x19C02130: a by-reference VARIANT on the reader's own buffer, size x size 16-bit pixels */
    static void GetPreviewMapRawData(int *width, int *height, VARIANT *image);
    static void IsEditorMap(int *out);                                                   /* 0x19C02210 */
    static void IsCampaignMap(int *out);                                                 /* 0x19C02220 */
    static void GetDescriptionText(int index, wchar_t **out);                            /* 0x19C02230: a new BSTR */
    static void GetDataChecksums(int *checksumA, int *checksumB);                        /* 0x19C022E0 */
    static void GetMapProperty(int which, int *out);                                     /* 0x19C02330 */

    /* 0x19C023D0 (cdecl): unpacks data in place; unpackedSize -1 means it is not packed */
    static bool UnpackInPlace(uint8_t *data, int packedSize, int unpackedSize);

private:
    enum ChunkType {
        kEndChunk              = 0,
        kGeneralChunk          = 1,
        kPlayerChunk           = 2,
        kSetupChunk            = 3, /* the setup index is the high word of the type */
        kPreviewChunk          = 4,
        kLastChunk             = 5,
        kSetupMarkerChunk7     = 7, /* meaning unknown: only its presence is kept */
        kSetupMarkerChunk8     = 8,
        kMarkerChunk9          = 9, /* kept and never read */
        kDescriptionChunk0     = 11,
        kDescriptionChunk1     = 12,
        kDescriptionChunk2     = 14,
        kDescriptionChunk3     = 15,
        kEditorMapChunk        = 0x40,
        kCampaignMapChunk      = 0x41,
        kDataChecksumChunk     = 0x42,
    };

    struct ChunkHeader {
        uint32_t type; /* the low word is the ChunkType */
        uint32_t packedSize;
        uint32_t unpackedSize;
        uint32_t unused0C[2];
        uint32_t parameter; /* the player chunk: the number of players; the preview chunk: its width */
    };

    /* the general chunk, copied as it is (0x19C0A070); not cleared between opens */
    struct GeneralData {
        int mapType;
        int numberOfPlayers; /* replaced by the player chunk */
        int startResourceLevel;
        int mapSize;
        int unused10;
        int mapFlags;
    };

    /* the data checksum chunk, copied as it is (0x19C0A058) */
    struct DataChecksums {
        uint16_t unused00;
        uint16_t checksumA;
        uint32_t checksumB; /* only the low word is returned */
        uint32_t unused08[3];
    };

    /* the DLL's globals */
    struct State {
        MapCatalog catalog;
        GeneralData general;
        DataChecksums dataChecksums;
        uint8_t open;
        uint32_t previewSize;
        uint8_t *previewPixels;
        char *descriptionTexts[4];
        int isEditorMap;
        int isCampaignMap;
        int isVersion40;
        int hasChunk7;
        int hasChunk8;
        int hasChunk9;
    };

    static constexpr unsigned kChunkBufferBytes = 0x40018;
    static constexpr unsigned kDescriptionTextBytes = 0x2001;

    static State s_state;

    static void ReleaseBuffers();                                             /* 0x19C01090 */
    static void ResetState();                                                 /* 0x19C01020 */
    static uint16_t Checksum(const uint8_t *data, int length);                /* 0x19C025C0 */
    static uint16_t FileChecksum(void *file, bool &failed);                   /* 0x19C02190 */
    static Error ReadMap(void *file, uint8_t *buffer, int *checksum, int verifyChecksum);
    static Error ReadChunk(void *file, uint8_t *buffer, const ChunkHeader &header, int verifyChecksum);
};

} /* namespace mapaccess */
} /* namespace engine */

#endif
