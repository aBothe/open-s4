/**
 * @file SaveLoader.cpp
 * @brief CGameStateHandler
 * @details
 *   the loader 0x4D5C50: the header of the chosen save into new game settings, the network object and the next sta
 */

/*
 * SaveLoader.cpp - the loader 0x4D5C50: the header of the chosen save into new game settings, the network object and the next state
 */
#include "game/savegame/CUserLogoChunk.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/savegame/SaveLoader.hpp"
#include "resources/GuiSound.hpp"
#include "util/Traces.hpp"
#include "game/states/StateFactories.hpp"
#include "game/savegame/LoadStateCommon.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/net/CNetGame.hpp"
#include "io/CMapFile.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/CMapHeader.hpp"
#include "game/savegame/CGameChunkGeneral.hpp"
#include "game/CPlayerManager.hpp"
#include "game/states/CStateBriefing.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "CS4InvalidMapException.hpp"
#include "thrown/CBBFileException.hpp"
#include "util/Log.hpp"

using game::CGameSettings;
using game::CGameStateHandler;
using io::CMapFile;
using msvc6::CatchAllFrame;
using msvc6::MsvcString;
using msvc6::MsvcWString;
using resources::CGfxManager;

/* what the catch bodies read of a CBBFileException: +4 the cause, +8 the file name */
namespace game::savegame {
struct FileExceptionInfo {
    unsigned cause;
    char     file[0x110];
};
}

namespace game::savegame {
struct LoaderLocals {
    alignas(8) uint8_t file[CHUNKFILE_SIZE];
    game::savegame::CGameChunkGeneral header;
    CUserLogoChunk     logo;
};
}

using game::savegame::FileExceptionInfo;
using game::savegame::LoaderLocals;

/* ---------------------------------------------------------------------------
 * 0x4e69f0: the settings of a save or a map from the loader's header. Arguments: the path of the save, the
 * CGameSettings to fill, the CGameChunkGeneral. The header is read by its byte offsets: +0x4 flags (bits 20 and 21),
 * +0x8 campaign, +0xC mission, +0x10 game kind, +0x20 map size, +0x24 the wide name, +0x64 the map file name,
 * +0x180 the player count, +0x184 the team count, +0x188 the players (0x54 bytes each: +0x0 type, +0x4 the wide
 * name, +0x44 slot, +0x48 and +0x4C two ints, +0x50 team), +0x428, +0x82D..+0x84C.
 * The save's data chunk is read by CMapFile (player race table, 0x8C bytes at 0x7D19AC).
 * ------------------------------------------------------------------------- */
struct __attribute__((packed)) PackedInt { int v; };
struct __attribute__((packed)) PackedUnsigned { unsigned v; };
struct __attribute__((packed)) PackedU16 { uint16_t v; };
#define HDR_INT(s, off) (((const PackedInt *)((s) + (off)))->v)
#define HDR_UNS(s, off) (((const PackedUnsigned *)((s) + (off)))->v)
#define HDR_U16(s, off) (((const PackedU16 *)((s) + (off)))->v)
#define HDR_U8(s, off)  (*(const uint8_t *)((s) + (off)))


/* the size of the player arrays of CGameSettings */
static constexpr unsigned kSettingsPlayers = 9;

/* 0x4c1eb0 (cdecl, three arguments; ret 0): copy n wide characters (no terminator); returns dst, which the original leaves in eax */
static wchar_t *CopyWide(wchar_t *dst, const wchar_t *src, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
        dst[i] = src[i];
    return dst;
}

/* the try block of 0x4e69f0: open the save, read its player data chunk, close it (the trace lines of the original) */
static __attribute__((noinline)) void ReadSettingsTry(CMapFile *f, const MsvcString *path)
{
    S4R_CMapFile_Open(f, path, 1, 0);
    BBSupportTracePrintF(1, "\tOpen map file\t\tok");
    game::CPlayerManager::ResetPlayers();
    f->ReadChunk(0x8C, 0, game::CPlayerManager::SaveData(), 0);
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_PLAYER_GAMEDATA\t\tok");
    game::CPlayerManager::Query(); /* the result is not used here */
    S4R_CMapFile_Close(f);
    BBSupportTracePrintF(1, "\tDone\t\tok");
}

void CC_CDECL S4R_ReadSaveSettings(MsvcString *path, CGameSettings *gs, void *hdr)
{
    const char *s = (const char *)hdr;

    gs->m_4bc = HDR_INT(s, 0x850);
    gs->m_4c0 = HDR_INT(s, 0x854);
    gs->m_savePath.Assign(*path);

    /* the wide name of the save into m_name (kept when it cannot be grown) */
    unsigned nameLen = crt_wcslen((const wchar_t *)(s + 0x24));
    if (gs->m_name.Grow(nameLen, true)) {
        CopyWide(gs->m_name.ptr, (const wchar_t *)(s + 0x24), nameLen);
        gs->m_name.len        = nameLen;
        gs->m_name.ptr[nameLen] = 0;
    }

    /* the players: type, address, team, slot, two ints and the name of each */
    unsigned players = HDR_UNS(s, 0x184);
    /* bug of the original fixed: a header with more players than the arrays of CGameSettings wrote past them */
    if (players > kSettingsPlayers)
        players = kSettingsPlayers;
    for (unsigned i = 0; i < players; i++) {
        const char *pl   = s + 0x188 + 0x54 * i;
        int         type = HDR_INT(pl, 0);
        gs->m_playerType[i] = type;
        gs->m_address[i]    = (type == 1) ? 0x0100007F : 0;
        gs->m_1a0[i]        = (type == 0);
        gs->m_startX[i]        = HDR_INT(pl, 0x48);
        gs->m_startY[i]        = HDR_INT(pl, 0x4C);
        gs->m_slot[i]       = HDR_INT(pl, 0x44);
        gs->m_team[i]       = HDR_U8(pl, 0x50);

        /* a temporary string from the wide name at +4 (empty when it cannot be grown), assigned to the player */
        MsvcWString tmp;
        tmp.InitEmpty();
        const wchar_t *pname = (const wchar_t *)(pl + 4);
        unsigned       len   = crt_wcslen(pname);
        if (tmp.Grow(len, true)) {
            CopyWide(tmp.ptr, pname, len);
            tmp.len      = len;
            tmp.ptr[len] = 0;
        }
        gs->m_playerName[i].Assign(tmp);
        tmp.Free();
    }

    if (HDR_INT(s, 0x838) != -1) {
        gs->m_2bc = 1;
        gs->m_2c0 = HDR_INT(s, 0x838);
    }
    gs->m_30c = HDR_U8(s, 0x834);
    gs->m_2d4 = HDR_INT(s, 0x82D);
    gs->m_2d8 = HDR_U16(s, 0x831);
    gs->m_2da = HDR_U8(s, 0x833);

    gs->m_gameMode = HDR_INT(s, 0x10);
    gs->m_campaign = HDR_INT(s, 0x8);
    /* earlier rebuild builds saved random maps (kind 1 or 2) with campaign 1; the original stores 0 */
    if (gs->m_campaign == 1 && (gs->m_gameMode == 1 || gs->m_gameMode == 2))
        gs->m_campaign = 0;
    gs->m_mission  = HDR_INT(s, 0xC);

    /* the map file name: a temporary from the C string at +0x64 (empty when it cannot be grown) */
    MsvcString map;
    map.InitEmpty();
    const char *mapName = s + 0x64;
    unsigned    mapLen  = strlen(mapName);
    if (map.Grow(mapLen, true)) {
        for (unsigned i = 0; i < mapLen; i++)
            map.ptr[i] = mapName[i];
        map.len      = mapLen;
        map.ptr[mapLen] = 0;
    }
    gs->m_mapFile.Assign(map);
    map.Free();

    gs->m_isSinglePlayer        = (HDR_INT(s, 0x10) != 2);
    gs->m_298        = HDR_INT(s, 0x848);
    gs->timeDelayMs  = HDR_INT(s, 0x84C);
    gs->m_mapSize    = HDR_INT(s, 0x20);
    gs->m_dbGameId        = HDR_INT(s, 0x428);
    gs->m_hostAddress      = 0x0100007F;
    gs->m_sessionPlayerCount        = static_cast<int>(players);
    gs->m_playerCount = HDR_INT(s, 0x180);
    gs->m_4b1        = (HDR_UNS(s, 4) >> 21) & 1;
    gs->m_4b0        = (HDR_UNS(s, 4) >> 20) & 1;

    /* the team count is the highest team number + 1; the default of m_30c is 5 or 1 */
    int maxTeam = 0;
    for (int i = 0; i < gs->m_sessionPlayerCount; i++)
        if (gs->m_team[i] > maxTeam)
            maxTeam = gs->m_team[i];
    gs->m_teamCount = maxTeam + 1;
    if (gs->m_30c == 0)
        gs->m_30c = (maxTeam == 0) ? 5 : 1;

    if (HDR_U8(s, 0x83C) == 0xFF)
        *(uint8_t *)(s + 0x83C) = 0; /* bug of the original kept: the header is written here */
    gs->m_usePlayerName2 = HDR_U8(s, 0x844);
    if (gs->m_localPlayerIndex == 0xFF)
        gs->m_localPlayerIndex = HDR_U8(s, 0x83C);
    gs->isHost = HDR_U8(s, 0x83D);
    gs->m_4a8 = HDR_INT(s, 0x840);

    /* the save's data chunk: catch (...) of the original; the file is destroyed in both cases */
    alignas(8) uint8_t       file[CHUNKFILE_SIZE];
    volatile bool            ok = true;
    volatile CatchAllFrame   frame;
    S4R_CMapFile_ctor(CHUNKFILE(file), 0);
    if (CATCH_ALL_TRY(frame)) {
        ReadSettingsTry(CHUNKFILE(file), path);
        CatchAll_End(frame);
    } else {
        ok = false;
    }
    S4R_CMapFile_dtor(CHUNKFILE(file));

    if (ok) {
        /* the race of each player from the save's data (only when the read worked) */
        for (int i = 0; i < gs->m_sessionPlayerCount; i++)
            gs->m_race[i] = game::CPlayerManager::Info(i + 1).race;
    }
    game::CPlayerManager::ResetFlags();
}

/* the body of the try block: open the save and read its header and logo chunk (the logo is
   read and not used) */
static void ReadSaveFile(LoaderLocals *l, const MsvcString *path)
{
    S4R_CMapFile_Open(CHUNKFILE(l->file), path, 1, 1);
    S4R_MapAddOnsAvailable(l->file, &l->header); /* 0x4e65f0, the result is not used */
    S4R_CMapFile_ReadChunk(CHUNKFILE(l->file), 0x88, 0, &l->logo, 0);
    S4R_CMapFile_Close(CHUNKFILE(l->file));
}

/* catch (CBBFileException&): 0 = no exception, 1 = caught (the exception goes to *info) */
static int __attribute__((noinline)) TryReadFile(LoaderLocals *l, const MsvcString *path, FileExceptionInfo *info)
{
    try {
        ReadSaveFile(l, path);
        return 0;
    } catch (::CBBFileException &e) {
        info->cause = static_cast<unsigned>(e.cause);
        memcpy(info->file, e.fileName, sizeof info->file - 1);
        info->file[sizeof info->file - 1] = 0;
        return 1;
    }
}

/* catch (CS4InvalidMapException&) around it: 2 = caught */
static int __attribute__((noinline)) TryReadInvalidMap(LoaderLocals *l, const MsvcString *path, FileExceptionInfo *info)
{
    try {
        int r = TryReadFile(l, path, info);
        return r;
    } catch (::CS4InvalidMapException &) {
    }
    return 2;
}

/* 0x4d5c50 - load the save `name` (without "Save\" and ".exe", destroyed here): read its header into
   new game settings and start the game (or the network lobby for a network game). false when the
   file cannot be read or is no valid map. */
bool CC_CDECL S4R_LoadSave(MsvcString name)
{
    LoaderLocals l;
    resources::CGfxManager::Current()->DisableGfxFile(1);

    MsvcString tmp;
    msvc6::MsvcString::Concatenate(&tmp, "Save\\", &name); /* name = "Save\\" + name + ".exe" */
    name.Assign(tmp);
    tmp.Free();
    msvc6::MsvcString::Concatenate(&tmp, &name, ".exe");
    name.Assign(tmp);
    tmp.Free();

    S4R_CMapFile_ctor(CHUNKFILE(l.file), 0);

    FileExceptionInfo exc;
    int               r = TryReadInvalidMap(&l, &name, &exc);
    if (r != 0) {
        S4R_Log("loading failed: %s", r == 1 ? "file exception" : "invalid map exception");
        if (r == 1)
            S4R_Trace("Preloadgame: File %s could not be opened. Cause %u", exc.file, exc.cause);
        else {
            /* bug of the original kept: the string object itself is the argument of %s */
            S4R_Trace("Preloadgame: File %s malformed!", name);
        }
        S4R_CMapFile_dtor(CHUNKFILE(l.file));
        name.Free();
        return false;
    }

    S4R_Log("S4REBUILD_LOAD: map read, creating the game settings");
    DeleteGameSettings();
    void *gs = game_new(0x4C4);
    if (gs)
        gs = new (gs) CGameSettings;
    game::CGameSettings::Current() = reinterpret_cast<game::CGameSettings *>(gs);
    S4R_ReadSaveSettings(&name, (CGameSettings *)gs, &l.header);
    game::CGameSettings::Current()->m_isSavegame = 1;

    ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(l.header.dir);

    if (game::net::CNetGame::Current()) {
        game::net::CNetGame::Current()->DeletingDestructor(1);
        game::net::CNetGame::Current() = NULL;
    }
    void *net = game_new(0x18);
    if (net)
        net = S4R_CNetGame_ctor((game::net::CNetGame *)net, game::CGameSettings::Current()->m_gameMode == 2);
    game::net::CNetGame::Current() = static_cast<::game::net::CNetGame *>(net);

    if (game::CGameSettings::Current()->m_gameMode == 2) {
        S4R_CNetGame_Start((game::net::CNetGame *)net, 1, 0, 0, NULL);
        game::CGameSettings::Current()->isHost = 1;
        CGameStateHandler::PushStateInlined(STATE_NETGAME_LOBBY, 1);
        ::game::CGameStateHandler::StateListChanged() = 1;
        S4R_PlayGuiSound(0x41B, 0);
    } else {
        S4R_CNetGame_Start((game::net::CNetGame *)net, 1, 1, game::CGameSettings::Current()->m_sessionPlayerCount, NULL);
        CGameStateHandler::PushStateInlined(STATE_GAME, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
    }
    S4R_CMapFile_dtor(CHUNKFILE(l.file));
    name.Free();
    S4R_Log("S4REBUILD_LOAD: the state for the loaded game is pushed");
    return true;
}

/* test switch (not part of the original): S4REBUILD_LOAD=<name> loads the save Save\<name>.exe at once, at the start, without
   the menus. <name> is the name the load list gives (without "Save\" and ".exe"). Returns false when the variable is not set or
   the load fails; the startup then goes on as usual (the map shortcut, then the menus). */
bool S4R_LoadSaveFromEnv()
{
    char v[256];
    if (!GetEnvironmentVariableA("S4REBUILD_LOAD", v, sizeof v) || v[0] == 0)
        return false;
    S4R_Log("S4REBUILD_LOAD: loading the save %s", v);
    MsvcString name;
    name.Init(v);
    return S4R_LoadSave(name); /* destroys name */
}

/* the hook entry of 0x4c1eb0: CopyWide returns dst, which the original leaves in eax; the callers read nothing from it */
wchar_t *S4R_SaveLoader_CopyWide(wchar_t *dst, const wchar_t *src, unsigned n)
{
    wchar_t *r = CopyWide(dst, src, n);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
