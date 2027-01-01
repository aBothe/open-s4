/* game/MapReadingLog.cpp - see MapReadingLog.hpp */
#include "msvc6.h"
#include "engine/mapaccess/MapReader.hpp"
#include "Win32Imports.h"
#include "game/MapReadingLog.hpp"
#include "util/Log.hpp"

using engine::mapaccess::MapReader;

namespace game {

namespace {

/* FNV-1a */
unsigned Checksum(const void *data, unsigned bytes)
{
    unsigned hash = 2166136261u;
    const uint8_t *at = static_cast<const uint8_t *>(data);
    for (unsigned i = 0; i < bytes; i++)
        hash = (hash ^ at[i]) * 16777619u;
    return hash;
}

/* the checksum of a BSTR, which is freed */
unsigned TakeText(wchar_t *text)
{
    if (!text)
        return 0;
    const unsigned checksum = Checksum(text, 2 * winapi::oleaut32::SysStringLen(text));
    winapi::oleaut32::SysFreeString(text);
    return checksum;
}

} /* namespace */

void MapReadingLog::AfterOpen(const wchar_t *path, int withPreview, int mapId, int error)
{
    char enabled[4] = "";
    if (GetEnvironmentVariableA("S4REBUILD_MAPLOG", enabled, sizeof enabled) != 1 || enabled[0] != '1')
        return;
    char name[0x200] = "";
    WideCharToMultiByte(CP_ACP, 0, path, -1, name, sizeof name - 1, NULL, NULL);
    S4R_Log("maplog open %s preview %d id %08X error %d", name, withPreview, mapId, error);

    int sum1 = -1, sum2 = -1, campaign = -1, editor = -1, property1 = -1, property2 = -1;
    MapReader::GetDataChecksums(&sum1, &sum2);
    MapReader::IsCampaignMap(&campaign);
    MapReader::IsEditorMap(&editor);
    MapReader::GetMapProperty(1, &property1);
    MapReader::GetMapProperty(2, &property2);
    int data[5] = {-1, -1, -1, -1, -1};
    MapReader::GetMapData(&data[0], &data[1], &data[2], &data[3], &data[4]);
    int setups = -1, players = -1;
    MapReader::GetNumberOfSetups(&setups);
    MapReader::GetNumberOfPlayers(&players);
    S4R_Log("maplog sums %d %d campaign %d editor %d property %d %d data %d %d %d %d %d setups %d players %d", sum1, sum2,
            campaign, editor, property1, property2, data[0], data[1], data[2], data[3], data[4], setups, players);

    unsigned texts[4];
    for (int i = 0; i < 4; i++) {
        wchar_t *text = NULL;
        MapReader::GetDescriptionText(i, &text);
        texts[i] = TakeText(text);
    }
    S4R_Log("maplog texts %08X %08X %08X %08X", texts[0], texts[1], texts[2], texts[3]);

    for (int setup = 0; setup < setups && setup < 10; setup++) {
        /* player 0 is the fallback answer */
        for (int player = 0; player <= players && player <= 8; player++) {
            int      a = 7, b = 7, c = 7, flag1 = 7, isFull = 7, flag2 = 7;
            wchar_t *playerName = NULL, *setupName = NULL;
            MapReader::GetPlayerData(player, setup, &a, &b, &c, &playerName, &setupName, &flag1, &isFull, &flag2);
            const unsigned playerChecksum = TakeText(playerName);
            const unsigned setupChecksum  = TakeText(setupName);
            S4R_Log("maplog player %d setup %d: %d %d %d flags %d %d %d names %08X %08X", player, setup, a, b, c, flag1,
                    isFull, flag2, playerChecksum, setupChecksum);
        }
    }

    int     width = -1, height = -1;
    VARIANT image;
    image.vt    = 0;
    image.byref = NULL;
    MapReader::GetPreviewMapRawData(&width, &height, &image);
    unsigned preview = 0;
    if (image.byref && width > 0 && height > 0 && width <= 0x400 && height <= 0x400)
        preview = Checksum(image.byref, static_cast<unsigned>(width * height * 2));
    S4R_Log("maplog preview %d x %d type %04X checksum %08X", width, height, image.vt, preview);
}

}
