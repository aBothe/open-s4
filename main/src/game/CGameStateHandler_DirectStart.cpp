/**
 * @file CGameStateHandler_DirectStart.cpp
 * @brief CGameStateHandler::PrepareDirectGameStart (0x4EB620): the settings of a game started from the command line
 * @details
 *   Used by CGameStateHandler::Init for any "gamemode" other than the menus: reads the map named on the command line
 *   (COMMANDLINE.map, default NewMapTest.edm) through MapAccess.dll into CGameSettings::Current().
 */
#include "s4.h"
#include "game/CGameStateHandler.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameSettings_PlayerName.hpp"
#include "game/MapReadingLog.hpp"
#include "config/CConfigManager.hpp"
#include "util/SAppGlobals.hpp"
#include "Win32Imports.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "engine/mapaccess/MapReader.hpp"
#include "UnwindGuard.hpp"
using game::CGameSettings;
using engine::mapaccess::MapReader;
using game::CGameStateHandler;

namespace {
constexpr int kLocalHostAddress = 0x0100007F; /* 127.0.0.1 */
}

bool CC_CDECL CGameStateHandler::PrepareDirectGameStart()
{
    msvc6::MsvcString mapDefault;
    mapDefault.Init("NewMapTest.edm");
    {
        msvc6::MsvcString mapName;
        config::CConfigManager::Current()->GetString(&mapName, "COMMANDLINE", "map", &mapDefault);
        MSVCP60_AssignStr(&CGameSettings::Current()->m_mapFile, &mapName, 0, MSVCP60_npos);
        mapName.Free();
    }
    mapDefault.Free();

    msvc6::MsvcString path;
    path.Init(CGameSettings::Current()->m_mapFile.CStr());
    msvc6::UnwindGuard freePath([&] { path.Free(); });
    wchar_t wpath[0x400];
    MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, path.CStr(), -1, wpath, 0x400);
    int mapId = 0, err = 0;
    MapReader::Open(wpath, &mapId, &err, 0);
    MapReadingLog::AfterOpen(wpath, 0, mapId, err);
    if (err) {
        S4R_Trace("GameStateHandler.cpp: Unable to open Map via Mapreader. Reported error %d", err);
        MessageBoxA(util::SAppGlobals::MainWindow(), "Unable to open map file!", "S4", MB_ICONWARNING);
        return false;
    }

    CGameSettings *settings = CGameSettings::Current();
    int            mapType = 0, flags = 0; /* MA_GetMapData's second and third value, not used here */
    MapReader::GetMapData(&settings->m_mapSize, &mapType, &flags, reinterpret_cast<int *>(&settings->m_startResourceLevel), &settings->m_mapData24);
    int players = 0;
    MapReader::GetNumberOfPlayers(&players);
    CGameSettings::Current()->m_playerCount = players;

    int maxTeam = 0;
    for (int i = 0; i < players; i++) {
        settings = CGameSettings::Current();
        wchar_t *name = NULL, *text = NULL;
        int      type = 0, unused = 0;
        MapReader::GetPlayerData(i + 1, 0, &settings->m_race[i], &settings->m_startX[i], &settings->m_startY[i], &name, &text, &type,
                         &unused, &settings->m_team[i]);
        settings = CGameSettings::Current();
        if (settings->m_race[i] == 0xFF)
            settings->m_race[i] = 5;
        if (settings->m_team[i] > maxTeam)
            maxTeam = settings->m_team[i];
        if (type == 2)
            settings->m_playerName[i].Assign(name, (unsigned)crt_wcslen(name));
        settings->m_playerType[i] = 1;
        settings->m_1a0[i] = 0;
        winapi::oleaut32::SysFreeString(text);
        winapi::oleaut32::SysFreeString(name);
    }

    settings = CGameSettings::Current();
    settings->m_isSinglePlayer = 1;
    settings->m_hostAddress = kLocalHostAddress;
    settings->m_2b0 = 0;
    settings->m_teamCount = maxTeam + 1;
    settings->m_30c = 1;
    settings->m_gameMode = 1;
    settings->m_4b1 = 1;
    /* quirk of the original kept: the teams are counted for the player count from before this map */
    for (uint32_t i = 0; i < (uint32_t)settings->m_sessionPlayerCount; i++)
        settings->m_teamSize[settings->m_team[i]]++;
    settings->m_sessionPlayerCount = players;
    if ((uint32_t)settings->m_sessionPlayerCount > (uint32_t)players) { /* never true; as in the original */
        MessageBoxA(util::SAppGlobals::MainWindow(), "Too many players given for map.\nPlayercount reduced!!", "S4",
                    MB_ICONWARNING);
        CGameSettings::Current()->m_sessionPlayerCount = players;
    }

    /* every player name is overwritten with the label of its kind ("HUMAN" or "AI") up to the first empty name,
       which ends the loop */
    for (uint32_t i = 0; i < (uint32_t)CGameSettings::Current()->m_sessionPlayerCount; i++) {
        {
            msvc6::MsvcWString current;
            S4R_CGameSettings_PlayerName(CGameSettings::Current(), &current, (int)i);
            const bool unnamed = msvcp_wstring_equals_cstr(&current, L"");
            current.ReleaseShared();
            if (unnamed)
                break;
        }
        const char *kind = CGameSettings::Current()->m_playerType[i] == 1 ? "HUMAN" : "AI";
        /* bug of the original kept: a narrow format is given to swprintf, so the name is the format's bytes read as
           wide characters (the two extra zeros end the wide string) */
        static const char kNameFormat[] = "[%s] Player ID %d\0\0";
        wchar_t           label[0x100];
        crt_swprintf(label, reinterpret_cast<const wchar_t *>(kNameFormat), kind, (int)i + 1);
        CGameSettings::Current()->m_playerName[i].Assign(label, (unsigned)crt_wcslen(label));
    }

    settings = CGameSettings::Current();
    for (uint32_t i = 0; i < (uint32_t)settings->m_sessionPlayerCount; i++)
        settings->m_address[i] = i == 0 ? kLocalHostAddress : 0;
    for (uint32_t i = 0; i < (uint32_t)settings->m_sessionPlayerCount; i++)
        settings->m_slot[i] = (int)i;
    for (uint32_t i = 0; i < (uint32_t)settings->m_sessionPlayerCount; i++)
        settings->m_158[i] = (int)i; /* as CGameSettings::Reset */
    MapReader::Close();

    HANDLE file = CreateFileA(path.CStr(), GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    CGameSettings::Current()->m_mapFileSize = (int)GetFileSize(file, NULL);
    CloseHandle(file);
    return true;
}
