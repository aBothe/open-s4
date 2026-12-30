/*
 * MapReader.cpp - the queries about the open map (engine::mapaccess::MapReader); reading the file is MapReader_Open.cpp.
 * Each query keeps the original's order of reads and stores.
 */
#include <windows.h>
#include <oleauto.h>
#include <string.h>
#include "engine/mapaccess/MapReader.hpp"
#include "io/PackedDecoder.hpp"
#include "util/GameHeap.hpp"

namespace engine {
namespace mapaccess {

/* zero-initialised, so no dynamic initialiser; Open resets it before anything is read */
MapReader::State MapReader::s_state;

namespace {

/* the text returned for a missing name or description (0x19C0A0B8, never written by the DLL) */
const char kNoText[] = "";

/* the BSTR of an ANSI name through a buffer of 0x50 characters, as 0x19C01ED0 does it (the conversion is not checked) */
wchar_t *NewNameString(const char *name)
{
    wchar_t wide[0x50];
    MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, name, -1, wide, 0x50);
    return SysAllocString(wide);
}

} /* namespace */

void MapReader::Close()
{
    ReleaseBuffers();
    ResetState();
}

void MapReader::ReleaseBuffers()
{
    s_state.isEditorMap   = 0;
    s_state.isCampaignMap = 0;
    s_state.open          = 0;
    util::Free(s_state.previewPixels);
    s_state.previewPixels = nullptr;
    for (char *&text : s_state.descriptionTexts) {
        util::Free(text);
        text = nullptr;
    }
}

/* the catalog and the general data keep their values */
void MapReader::ResetState()
{
    s_state.previewSize   = 0x100;
    s_state.open          = 0;
    s_state.previewPixels = nullptr;
    for (char *&text : s_state.descriptionTexts)
        text = nullptr;
    s_state.isEditorMap   = 0;
    s_state.isVersion40   = 0;
    s_state.isCampaignMap = 0;
    s_state.hasChunk9     = 0;
    s_state.hasChunk8     = 0;
    s_state.hasChunk7     = 0;
    memset(&s_state.dataChecksums, 0, sizeof s_state.dataChecksums);
}

void MapReader::GetNumberOfPlayers(int *out)
{
    *out = s_state.open ? s_state.general.numberOfPlayers : 0;
}

void MapReader::GetNumberOfSetups(int *out)
{
    *out = s_state.open ? static_cast<int>(s_state.catalog.setupCount) : 0;
}

void MapReader::GetPlayerData(int player, int setup, int *race, int *x, int *y, wchar_t **playerName, wchar_t **setupName,
                              int *type, int *isFull, int *team)
{
    MapCatalog &catalog = s_state.catalog;
    if (s_state.open && player > 0 && player <= static_cast<int>(catalog.recordCount) && setup >= 0 &&
        setup < static_cast<int>(catalog.setupCount)) {
        const MapCatalog::Record &record = catalog.RecordAt(player);
        *race   = static_cast<int>(record.a);
        *x      = static_cast<int>(record.b);
        *y      = static_cast<int>(record.c);
        *type   = catalog.Flag1(player, setup);
        *isFull = catalog.Flag2(player, setup) == 0xFF ? 1 : 0;
        *team   = catalog.Flag2(player, setup);
        *playerName = NewNameString(record.name);
        *setupName  = NewNameString(catalog.SetupName(setup));
        return;
    }
    const int value = *team;
    *isFull = value;
    *type   = value;
    *y      = value;
    *x      = value;
    *race   = value;
    *playerName = NewNameString(kNoText);
    *setupName  = NewNameString(kNoText);
}

void MapReader::GetMapData(int *size, int *type, int *flags, int *startResourceLevel, int *hasNoSetupChunks)
{
    if (!s_state.open) {
        *startResourceLevel = 0;
        *flags = 0;
        *type  = 0;
        *size  = 0;
        *hasNoSetupChunks = 0;
        return;
    }
    *size  = s_state.general.mapSize;
    *type  = s_state.general.mapType;
    *flags = s_state.general.mapFlags;
    *startResourceLevel = s_state.general.startResourceLevel;
    *hasNoSetupChunks = s_state.hasChunk7 == 0 && s_state.hasChunk8 == 0 ? 1 : 0;
}

void MapReader::GetPreviewMapRawData(int *width, int *height, VARIANT *image)
{
    if (s_state.previewPixels != nullptr && s_state.previewSize != 0) {
        *height = static_cast<int>(s_state.previewSize);
        *width  = static_cast<int>(s_state.previewSize);
        image->byref = s_state.previewPixels;
        image->vt    = VT_BYREF | VT_UI2;
        return;
    }
    image->byref = nullptr;
    image->vt    = VT_EMPTY;
    *height = 0;
    *width  = 0;
}

void MapReader::IsEditorMap(int *out) { *out = s_state.isEditorMap; }

void MapReader::IsCampaignMap(int *out) { *out = s_state.isCampaignMap; }

void MapReader::GetDescriptionText(int index, wchar_t **out)
{
    wchar_t wide[0x4000];
    const char *text = nullptr;
    if (s_state.open && index >= 0 && index <= 3)
        text = s_state.descriptionTexts[index];
    if (text != nullptr)
        MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, -1, wide, 0x4000);
    else
        MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, kNoText, -1, wide, 0x50);
    *out = SysAllocString(wide);
}

void MapReader::GetDataChecksums(int *checksumA, int *checksumB)
{
    if (s_state.open) {
        *checksumA = s_state.dataChecksums.checksumA;
        *checksumB = static_cast<int>(s_state.dataChecksums.checksumB & 0xFFFF);
        return;
    }
    *checksumB = 0;
    *checksumA = 0;
}

/* the listing tests `which` and the flags, but every path then stores the same value over its earlier one */
void MapReader::GetMapProperty(int which, int *out)
{
    (void)which;
    *out = s_state.isVersion40;
}

/* the scratch copy is the decoder's input and data its output, until the packed bytes are used up or it fails */
bool MapReader::UnpackInPlace(uint8_t *data, int packedSize, int unpackedSize)
{
    if (unpackedSize == -1)
        return true;
    const int copySize = packedSize > unpackedSize ? packedSize : unpackedSize;
    uint8_t *scratch = util::NewBytes<uint8_t>(static_cast<unsigned>(copySize));
    if (scratch == nullptr)
        return false;
    memcpy(scratch, data, static_cast<unsigned>(copySize));
    io::PackedDecoder *decoder = io::PackedDecoder::New();
    if (decoder == nullptr) {
        util::Free(scratch);
        return false;
    }
    int room = unpackedSize;
    int left = packedSize;
    bool ok = false;
    do {
        ok = decoder->Decode(data + (unpackedSize - room), static_cast<unsigned>(room), scratch + (packedSize - left),
                             static_cast<unsigned>(left), &room, &left);
    } while (left != 0 && ok);
    io::PackedDecoder::Delete(decoder);
    util::Free(scratch);
    return ok;
}

} /* namespace mapaccess */
} /* namespace engine */
