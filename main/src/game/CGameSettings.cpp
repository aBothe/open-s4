/**
 * @file CGameSettings.cpp
 * @brief CGameSettings: the game settings (the object at `g_gameSettings`)
 * @details
 *   The settings of the game to start or being played (`CGameType.cpp` of the original): constructor, Reset and
 *   destructor (0x4ED920, 0x4EDAB0, 0x4EDF10). LoadMap (0x4EE590): a map through MapAccess.dll with its description,
 *   briefing texts, players, teams, races and preview, or a savegame header. The map checksum test (0x4EE140), small
 *   members (0x4EFDD0-0x4EFF60) and ShowHtml (0x4ED430).
 */

/*
 * CGameSettings.cpp - the settings of the game to start or being played (CGameType.cpp of the original; the
 * object at g_gameSettings, 0x4C4 bytes): the map file, its description and briefing texts, the players
 * with their types, teams and races, and a preview image
 *
 *   0x4ED920  constructor, 0x4EDAB0 Reset, 0x4EDF10 destructor
 *   0x4EE590  LoadMap: read a map (MapAccess.dll) or a savegame header into the settings
 *   0x4EE140  CheckMap: whether a map file has the expected checksum (always true for a savegame)
 *   0x4EFDD0  number of human players, 0x4EFDF0 the file name of a path, 0x4EFF30 that of the map,
 *   0x4EFF60  set the second name of a player
 *   0x4ED430  ShowHtml: open a file or URL with the shell (in the same source file)
 *   0x4EE380  ReadMapFileChecksum: LoadMap's map part without the settings (no caller)
 */
#include "util/BoundedCopy.hpp"
#include "game/CMapGeneratorHost.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "util/Traces.hpp"
#include "util/SAppGlobals.hpp"
#include "util/GameHeap.hpp"
#include "resources/CTextManager.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "addons/CMissionCD3.hpp"
#include "io/CFile.hpp"
#include "io/CMapFile.hpp"
#include "game/map/MapFlag.hpp"
using io::CFile;
#include "game/CGameSettings.hpp"
#include "game/CMapCheck.hpp"
#include "game/MapReadingLog.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "UnwindGuard.hpp"
#include "game/net/CNetGame.hpp"
#include "game/net/CGameHost.hpp"
#include "game/states/CStateBriefing.hpp"
#include "config/CConfigManager.hpp"
#include "game/SErrorDialogText.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "BBSupportImports.h"
#include "engine/mapaccess/MapReader.hpp"
#include "Win32Imports.h"
#include "msvc6_crt.h"
#include "game/RaceKind.hpp"

game::CGameSettings game::CGameSettings::s_instance;
using engine::mapaccess::MapReader;
using game::CGameSettings;


/* the map checksum (an object of the original, slot 0) */
#define MapChecksum(a, b, c, d, e) static_cast<int>(game::CMapCheck::Instance().KeyHashSlot0(static_cast<uint32_t>(a), static_cast<uint32_t>(b), static_cast<uint32_t>(c), static_cast<uint32_t>(d), static_cast<uint32_t>(e)))
static inline const wchar_t * GametypeAeneasW() { return L"Aeneas"; }
/* texts of the briefing of a loaded savegame (cleared) */

/* ------------------------------------------------------------------------ */
/* construction                                                             */
/* ------------------------------------------------------------------------ */

/* 0x4ED920 */
CGameSettings::CGameSettings()
{
    m_name.InitEmpty();
    m_mapFile.InitEmpty();
    m_280.InitEmpty();
    m_savePath.InitEmpty();
    m_playerText.InitEmpty();
    m_2dc.InitEmpty();
    m_2ec.InitEmpty();
    m_briefingText.InitEmpty();
    m_tipsText.InitEmpty();
    m_title.InitEmpty();
    m_subtitle.InitEmpty();
    for (int i = 0; i < 9; i++)
        m_playerName[i].InitEmpty();
    for (int i = 0; i < 9; i++)
        m_playerName2[i].InitEmpty();
    Reset();
}

/* 0x4EDF10 */
CGameSettings::~CGameSettings() noexcept(false)
{
    if (m_preview) {
        game_delete(m_preview);
        m_preview = NULL;
    }
    for (int i = 8; i >= 0; i--)
        m_playerName2[i].Free();
    for (int i = 8; i >= 0; i--)
        m_playerName[i].Free();
    m_subtitle.Free();
    m_title.Free();
    m_tipsText.Free();
    m_briefingText.Free();
    m_2ec.Free();
    m_2dc.Free();
    m_playerText.Free();
    m_savePath.Free();
    m_280.Free();
    m_mapFile.Free();
    m_name.Free();
}

/* 0x4EDAB0 */
void CGameSettings::Reset()
{
    m_4a4 = 0;
    m_name.Assign(EmptyName(), (unsigned)crt_wcslen(EmptyName()));
    m_mapFile.Assign("");
    m_mapSize     = 0;
    m_isSinglePlayer         = 1;
    m_hostAddress       = 0;
    m_teamCount   = 0;
    m_sessionPlayerCount         = 0;
    addOnFlags    = 0;
    m_preview     = NULL; /* bug of the original kept: a preview image is not freed (LoadMap leaks it) */
    m_previewW    = 0;
    m_previewH    = 0;
    m_playerCount = 0;
    m_30c         = 0;
    m_310 = m_311 = 0;
    m_315 = m_316 = m_317 = m_318 = 0;
    m_editorMap = m_campaignMap = 0;
    m_setupCount = 0;
    m_listAsMultiplayer = m_listAsSinglePlayer = 0;
    m_campaign    = 0;
    m_249         = 1;
    openSlotCount = 0;
    timeDelayMs   = 0;
    m_dbGameId         = -1;
    m_280.Assign("");
    m_gameMode = 1;
    m_isSavegame      = 0;
    m_savePath.Assign("");
    m_2b0 = 0;
    m_2bc = 0;
    m_2c0 = -1;
    m_312 = m_313 = m_314 = 0;
    m_mapSize = 0;
    memset(m_teamSize, 0, sizeof(m_teamSize));
    for (int i = 0; i < 9; i++) {
        m_playerType[i] = 0;
        m_playerName[i].Assign(EmptyName(), (unsigned)crt_wcslen(EmptyName()));
        m_team[i]     = 0;
        m_address[i]  = 0;
        m_dbPlayerId[i]      = 0;
        m_startX[i]      = 0;
        m_startY[i]      = 0;
        m_race[i]     = 5;
        m_158[i]      = i; /* the figure (user logo) index */
        m_slot[i]     = 0;
        m_258[i]      = 0;
        m_1a0[i]      = 1;
        m_1ac[i]      = 0;
        m_1d0[i]      = 0;
        m_aiSinceTick[i]      = -1;
        m_playerName2[i].Assign(EmptyName(), (unsigned)crt_wcslen(EmptyName()));
        m_21c[i]      = -1;
    }
    timeDelayMs = GameTypeDefault();
    m_298 = 0;
    procedureServerPort = 0;
    m_2d4 = 0;
    m_2d8 = 0;
    m_2da = 0;
    m_localPlayerIndex = 0xFF;
    isHost = m_4a7 = 0;
    m_4a8 = 0;
    m_usePlayerName2 = isLadderGame = m_4ae = m_4af = m_4b0 = m_4b1 = 0;
    m_checksum1 = m_checksum2 = m_4bc = m_4c0 = 0;
}

/* ------------------------------------------------------------------------ */
/* small members                                                            */
/* ------------------------------------------------------------------------ */

/* 0x4EFDD0 */
int CGameSettings::CountHumans() const
{
    int n = 0;
    for (int i = 0; i < m_playerCount; i++)
        if (m_playerType[i] == 1)
            n++;
    return n;
}

/* 0x4EFDF0: the file name of a path, without directory and extension */
extern "C" msvc6::MsvcString *CC_CDECL S4R_FileTitle(msvc6::MsvcString *out, const msvc6::MsvcString *path)
{
    char drive[4], fname[0x104], copy[0x104], dir[0x100], ext[0x100];
    /* bug of the original fixed: the copy had no bound; 255 characters also fit the parts of splitpath */
    util::BoundedCopy::Chars(copy, path->CStr(), sizeof ext);
    crt_splitpath(copy, drive, dir, fname, ext);
    out->Init(fname);
    return out;
}

/* 0x4EFF30 */
msvc6::MsvcString *CGameSettings::GetMapTitle(msvc6::MsvcString *out) const
{
    S4R_FileTitle(out, &m_mapFile);
    return out;
}

/* 0x4F1530 (cdecl, no arguments; ret 0; the signed byte in al). The session is the CNetGame at 0xA32A38 (null: -1), the settings
 * the global at 0x7B65C0 (null: -1). More than 8 players: -1. Each slot i below the count (+0x300, read again every pass) is the
 * local one when the session's flag at +0xC is set and the host's IsLocalAddress (0x57B360) says so for the slot's address
 * (+0xA4), or, with the flag clear, when the address is 127.0.0.1 (0x100007F). The first local slot is returned; 0 when none. */
int8_t CGameSettings::FindLocalPlayerIndex()
{
    if (::game::net::CNetGame::Current() == nullptr)
        return -1;
    if (CGameSettings::Current() == nullptr)
        return -1;
    if (CGameSettings::Current()->m_playerCount > 8)
        return -1;
    for (int i = 0; i < CGameSettings::Current()->m_playerCount; ++i) {
        ::game::net::CNetGame *session = ::game::net::CNetGame::Current();
        const int address = CGameSettings::Current()->m_address[i];
        bool local;
        if (session->usesNetwork != 0)
            local = session->host->IsLocalAddress((unsigned)address);
        else
            local = (address == 0x0100007F);
        if (local)
            return (int8_t)i;
    }
    return 0;
}

/* 0x4CF410 (cdecl, no arguments; ret 0; the byte in al). The ecx of the caller is not read. The local player index comes from
 * FindLocalPlayerIndex (-1 is used as it is: the reads below the array are the original's). Then:
 *   - 0 when the flag byte +0x4A4 is clear and the global 0x7B76C3 is clear; 1 when slot index has the state 6 (+0x1AC);
 *   - 0 when another slot (not index) has the same team slot (+0x134) and its byte +0x1A0 is clear;
 *   - 1 when the mode (+0x30C) is not 3;
 *   - otherwise a counter per team (teamCount ints, game_new) is filled from the slots (+0x80, with the byte +0x1A0 clear)
 *     over the session players (+0x58); 0 when a team's counter is not positive, else 1. The block is freed on both paths. */
uint8_t CGameSettings::StateCode()
{
    const int index = FindLocalPlayerIndex();
    CGameSettings *s = CGameSettings::Current();
    if (s->m_4a4 == 0 && StateCodeFlag() == 0)
        return 0;
    if (s->m_1ac[index] == 6)
        return 1;
    for (int i = 0; i < s->m_playerCount; ++i) {
        if (i != index && s->m_slot[i] == s->m_slot[index] && s->m_1a0[i] == 0)
            return 0;
    }
    if (s->m_30c != 3)
        return 1;

    const size_t bytes = (size_t)(s->m_teamCount) << 2;
    int *counts = static_cast<int *>(game_new(bytes));
    __builtin_memset(counts, 0, bytes);
    if (s->m_sessionPlayerCount != 0) {
        for (unsigned j = 0; j < (unsigned)s->m_sessionPlayerCount; ++j) {
            if (s->m_1a0[j] == 0) {
                const int team = s->m_team[j];
                if (team >= 0 && (unsigned)team < (unsigned)s->m_teamCount)
                    counts[team]++;
            }
        }
    }
    uint8_t result = 1;
    const unsigned teams = (unsigned)CGameSettings::Current()->m_teamCount;
    for (unsigned k = 0; k < teams; ++k) {
        if (counts[k] <= 0) {
            result = 0;
            break;
        }
    }
    game_delete(counts);
    return result;
}

/* 0x4CEDA0 (cdecl, two stack arguments: the result and the slot; ret 0; eax = the result). The library's copy of the wide
 * string g_aiNamesW[index] (16-byte entries). The listing copies the allocator byte and clears the buffer pointer, length and
 * capacity, then runs the assign of the whole string (the library's basic_string::assign(right, 0, npos), inlined in the
 * original: the shared buffer of the reference count when the lengths match, else a copy). No index check (as the original). */
msvc6::MsvcWString *CGameSettings::AIPlayerName(msvc6::MsvcWString *out, int index)
{
    const msvc6::MsvcWString *src = &config::CConfigManager::AiNames()[index];
    out->allocator = src->allocator;
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    out->Assign(*src);
    return out;
}

/* 0x4F02C0 (thiscall, one stack argument: `human`, read as a byte; ret 4; no result). The map checksum test (the object
 * at MapChecksumObject(), slot 1, with the name of the map file, m_mapChecksum and m_mapFileSize) gives a result:
 *   1: m_listAsMultiplayer and the free slots 0 and 1 (m_isFreeSlot, random races m_isRandomRace) are set; without a human player, the types of players
 *      0 and 1 become 1;
 *   2: the name of player 1 becomes "Aeneas" (the literal at 0x65D4E4);
 *   other values: nothing. The original has no EH frame (no fs:[0]); its string code is the library's assign. */
void CGameSettings::ApplyMapCheckResult(int human)
{
    const int result = static_cast<int>(game::CMapCheck::Instance().Lookup(m_mapFile.CStr(), static_cast<uint32_t>(m_mapChecksum), static_cast<uint32_t>(m_mapFileSize)));
    if (result == 1) {
        m_listAsMultiplayer = 1;
        m_isFreeSlot[0] = 1;
        m_isFreeSlot[1] = 1;
        m_isRandomRace[0] = 1;
        m_isRandomRace[1] = 1;
        if (!(uint8_t)human) {
            m_playerType[0] = 1;
            m_playerType[1] = 1;
        }
    } else if (result == 2) {
        m_playerName[1].Assign(GametypeAeneasW());
    }
}

/* 0x4EFF60: only while m_usePlayerName2 is set */
void CGameSettings::SetPlayerName2(int player, const msvc6::MsvcWString &name)
{
    if (m_usePlayerName2)
        m_playerName2[player].Assign(name);
}

/* 0x578140 (thiscall, two stack arguments: out, index; ret 8; eax = out). The listing: a temporary string gets 0 in its
 * allocator dword (+0), then the low byte of `out` is stored at +4 (the ptr field's low byte, [esp+0x10]); the temporary is
 * tidied (the library's _Tidy(false)); then out gets the allocator byte of m_playerName2[index] and the copy of that name
 * when m_usePlayerName2 is set, or the temporary's allocator byte (0) and an empty copy otherwise.
 * The temporary is released last, on every path (the guard also releases it when a throw passes). */
msvc6::MsvcWString *CGameSettings::CopyPlayerName2(msvc6::MsvcWString *out, int index) const
{
    msvc6::MsvcWString temp;
    temp.allocator = 0;
    *reinterpret_cast<uint8_t *>(&temp.ptr) = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(out));
    temp.Tidy(false);
    msvc6::UnwindGuard releaseTemp([&temp] { temp.ReleaseShared(); });

    if (m_usePlayerName2) {
        const msvc6::MsvcWString &source = m_playerName2[index];
        out->allocator                   = source.allocator;
        out->ptr                         = nullptr;
        out->len                         = 0;
        out->res                         = 0;
        out->Assign(source);
    } else {
        out->allocator = temp.allocator;
        out->ptr       = nullptr;
        out->len       = 0;
        out->res       = 0;
        out->Assign(temp);
    }
    return out;
}

/* 0x578CF0: the byte at +0x4a7 (m_4a7); the caller at 0x578A30 reads it from g_gameSettings */
uint8_t CGameSettings::Get4A7() const
{
    return m_4a7;
}

/* ------------------------------------------------------------------------ */
/* maps                                                                     */
/* ------------------------------------------------------------------------ */

/* 0x4EE140: true when `name` is a savegame or a map whose checksum is `checksum` */
bool CGameSettings::CheckMap(const msvc6::MsvcString &name, int checksum)
{
    /* CRandomMaps slot 8 (Slot8 -> ParseMapName): true for a name in angle brackets; the caller tests al only */
    if (static_cast<uint8_t>(static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0())->CallSlot8(&name, 0)))
        return true;
    m_mapFile.Assign(name);
    msvc6::MsvcString path;
    path.InitEmpty();
    const char *s = name.CStr();
    if (crt_strstr(s, "Map\\") != s)
        path.Assign("Map\\");
    /* bug of the original kept: the "Map\" just put in front is overwritten by the name */
    path.Assign(m_mapFile);
    wchar_t wpath[0x400];
    MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, path.CStr(), -1, wpath, 0x200);
    int id = 0, err = 0;
    MapReader::Open(wpath, &id, &err, 1);
    ::game::MapReadingLog::AfterOpen(wpath, 1, id, err);
    if (err) {
        S4R_Trace("CGameType.cpp: Unable to open Map via Mapreader. Reported error %d", err);
        path.Free();
        return false;
    }
    int players = 0, size = 0, a = 0, b = 0, c = 0, d = 0;
    MapReader::GetNumberOfPlayers(&players);
    MapReader::GetMapData(&size, &a, &b, &c, &d);
    int sum = MapChecksum(id, players, size, a, b);
    MapReader::Close();
    bool ok = checksum == sum;
    path.Free();
    return ok;
}

/* 0x4EE380 (thiscall, one argument: the map name, a MsvcString by reference; ret 4; the result is not used). The map part of
   LoadMap: the name is copied to m_mapFile, the path is the name (bug of the original kept, as in CheckMap: a "Map\" in front is
   overwritten), and the map is opened through MapAccess. On an open error m_mapId is 0 and nothing else is read. Otherwise the
   player count and the map data are read, and m_mapChecksum is the checksum. The path's release is the unwind action. */
void CGameSettings::ReadMapFileChecksum(const msvc6::MsvcString &name)
{
    m_mapId       = 0;
    m_mapChecksum = 0;
    m_mapFile.Assign(name);
    msvc6::MsvcString path;
    path.InitEmpty();
    msvc6::UnwindGuard releasePath([&path] { path.ReleaseShared(); });
    const char *text = name.CStr();
    if (crt_strstr(text, "Map\\") != text)
        path.Assign("Map\\");
    /* bug of the original kept: the "Map\" just put in front is overwritten by the name */
    path.Assign(m_mapFile);
    wchar_t wpath[0x200];
    MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, path.CStr(), -1, wpath, 0x200);
    int err = 0;
    MapReader::Open(wpath, &m_mapId, &err, 1);
    ::game::MapReadingLog::AfterOpen(wpath, 1, m_mapId, err);
    if (err != 0) {
        m_mapId = 0;
        return;
    }
    int players = 0, mapSize = 0, mapType = 0, mapFlags = 0, dataTwentyEight = 0, dataTwentyFour = 0;
    MapReader::GetNumberOfPlayers(&players);
    MapReader::GetMapData(&mapSize, &mapType, &mapFlags, &dataTwentyEight, &dataTwentyFour);
    m_mapChecksum = MapChecksum(m_mapId, players, mapSize, mapType, mapFlags);
    MapReader::Close();
}

/* the description of a map in the current language: $NAME$ stands for the texts NAME_DESC and NAME_TIPS of the
   game's text table (a trailing _DESC of NAME is dropped) */
static void ReadDescription(char *desc, char *tips)
{
    memset(desc, 0, 0x4000);
    memset(tips, 0, 0x4000);
    wchar_t *text  = NULL;
    bool     token = false;
    MapReader::GetDescriptionText(0, &text);
    if (text) {
        char name[0x80];
        memset(name, 0, sizeof(name));
        const wchar_t *p = text;
        int            n = (int)winapi::oleaut32::SysStringLen(text);
        while (n > 0 && *p <= 0x20) {
            p++;
            n--;
        }
        while (n > 0 && p[n - 1] <= 0x20)
            n--;
        if (n >= 2 && n < 0x80 && p[0] == L'$' && p[n - 1] == L'$') {
            token = true;
            for (int i = 1; i < n - 1; i++) {
                wchar_t c = p[i];
                if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) {
                    token = false;
                    break;
                }
                name[i - 1] = (char)c;
            }
        }
        if (token) {
            int len = (int)strlen(name);
            if (len > 5 && strcmp(name + len - 5, "_DESC") == 0 && game::CTextMsgHandler::TextIdByKey(name) >= 0)
                name[len - 5] = 0;
            char descName[0x90], tipsName[0x90];
            crt_snprintf(descName, 0x90, "%s_DESC", name);
            crt_snprintf(tipsName, 0x90, "%s_TIPS", name);
            int descId = game::CTextMsgHandler::TextIdByKey(descName);
            int tipsId = game::CTextMsgHandler::TextIdByKey(tipsName);
            if (descId >= 0) {
                const char *t = resources::CTextManager::Current()->GetText(descId);
                if (t && *t)
                    crt_strncpy(desc, t, 0x3FFF);
            }
            if (tipsId >= 0) {
                const char *t = resources::CTextManager::Current()->GetText(tipsId);
                if (t && *t)
                    crt_strncpy(tips, t, 0x3FFF);
            }
        }
        winapi::oleaut32::SysFreeString(text);
    }
    if (token)
        return;
    /* the description and the tips are texts 0 and 1 (German) or 2 and 3 */
    int base = ::config::CConfigManager::Language() != 1 ? 2 : 0;
    text     = NULL;
    MapReader::GetDescriptionText(base, &text);
    if ((int)crt_wcstombs(desc, text, 0x3FFE) <= 0)
        memset(desc, 0, 0x4000);
    winapi::oleaut32::SysFreeString(text);
    MapReader::GetDescriptionText(base + 1, &text);
    if ((int)crt_wcstombs(tips, text, 0x3FFE) <= 0)
        memset(tips, 0, 0x4000);
    winapi::oleaut32::SysFreeString(text);
}

/* 0x4EE590: fill the settings from a map or a savegame.
 *   human:      the game has a human player (m_isSinglePlayer); with it the other players of a savegame / free slots
 *               of a map are computers of `aiType`
 *   hostAddress:      stored in m_hostAddress
 *   preview:    open the map with its preview, and copy the preview image
 *   checksums:  keep the data checksums of the map
 *   setup:      the player setup of the map; 0 also frees an old preview
 *   aiType:     -1, or 0 / other for computer type 2 / 3
 *   mode:       8 (or map flag 0x80): no game type 5
 *   twoPlayers, notTwo: twoPlayers && !notTwo makes it a game of players 0 and 1 in teams 0 and 1 */
bool CGameSettings::LoadMap(msvc6::MsvcString name, int human, int hostAddress, int preview, int checksums, int setup, int aiType,
                            int mode, int twoPlayers, int notTwo)
{
    Reset();
    m_isSinglePlayer   = (uint8_t)human;
    m_hostAddress = hostAddress;
    if (aiType != -1)
        aiType = (aiType != 0) + 2;
    int mapType = 0, flags = 0; /* MA_GetMapData's second and third value */
    msvc6::MsvcString save;
    save.InitEmpty();
    m_mapId       = 0;
    m_mapChecksum = 0;
    char buf[0x190]; /* the savegame name; later a player's text */

    CRandomMaps *const randomMaps = static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0());
    if (randomMaps->CallSlot8(&name, reinterpret_cast<uintptr_t>(&save))) {
        /* a random map name: the players from its generated header */
        ::game::states::campaigns::CStateBriefing::BodyText().Assign("");
        ::game::states::campaigns::CStateBriefing::PictureText().Assign("");
        ::game::states::campaigns::CStateBriefing::TitleText().Assign("");
        ::game::states::campaigns::CStateBriefing::SubtitleText().Assign("");
        m_mapFile.Assign(name);
        uint8_t *hdr = NULL;
        if (randomMaps->CallForwardToSlot5(buf, &save)) {
            randomMaps->CallInit(buf);
            if (randomMaps->CallRunGenerator()) {
                void *data = reinterpret_cast<void *>(randomMaps->CallReturnDword10());
                if (!data) {
                    save.Free();
                    name.Free();
                    return false;
                }
                hdr = reinterpret_cast<io::CMapFile *>(data)->FindSaveChunk(0xDC, 0);
            }
        }
        if (!hdr) {
            save.Free();
            name.Free();
            return false;
        }
        m_campaignMap = 0;
        m_editorMap   = 0;
        /* chunk 0xDC: the generator's sub-block (CMapGeneratorHost::WriteBlocks saves it) */
        const ::CMapGeneratorHost::PreviewInfo *const info = reinterpret_cast<const ::CMapGeneratorHost::PreviewInfo *>(hdr);
        m_mapSize     = info->mapSize;
        m_startResourceLevel = ::game::StartResourceLevel::Few;
        m_mapData24   = 1;
        m_30c         = 1;
        m_314         = 1;
        m_313         = 1;
        m_subtitle.Assign("");
        m_briefingText.Assign("");
        m_tipsText.Assign("");
        m_title.Assign("");
        m_setupCount  = 1;
        m_playerCount = info->players;
        m_316 = m_317 = m_318 = m_315 = 1;
        for (int i = 0; i < m_playerCount; i++) {
            m_isComputerSlot[i] = 0;
            m_race[i]           = 5;
            m_startX[i]            = info->tableA[1 + i];
            m_startY[i]            = info->tableB[1 + i];
            m_team[i]           = i;
            m_isFreeSlot[i]            = 1;
            m_isRandomRace[i]            = 1;
            if (i == 0 || !(uint8_t)human)
                m_playerType[i] = 1;
            else
                m_playerType[i] = aiType == -1 ? 2 : aiType;
            if (m_playerType[i] != 1) {
                msvc6::MsvcWString ai;
                AIPlayerName(&ai, i);
                m_playerName[i].Assign(ai);
                ai.Free();
            }
        }
        m_listAsSinglePlayer       = 1;
        m_teamCount = m_playerCount;
        m_listAsMultiplayer       = 1;
        m_mapFileSize = 0;
    } else {
        /* a map */
        m_mapFile.Assign(name);
        wchar_t wpath[0x400];
        MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, m_mapFile.CStr(), -1, wpath, 0x200);
        int err = 0;
        MapReader::Open(wpath, &m_mapId, &err, preview & 0xFF);
        ::game::MapReadingLog::AfterOpen(wpath, preview & 0xFF, m_mapId, err);
        if (err) {
            S4R_Trace("CGameType.cpp: Unable to open Map via Mapreader. Reported error %d", err);
            save.Free();
            name.Free();
            return false;
        }
        int sum1 = 0, sum2 = 0, v = 0;
        MapReader::GetDataChecksums(&sum1, &sum2);
        if ((uint8_t)checksums) {
            m_checksum2 = sum1;
            m_checksum1 = sum2;
        } else {
            m_checksum2 = 0;
            m_checksum1 = 0;
        }
        MapReader::IsCampaignMap(&v);
        m_campaignMap = v != 0;
        MapReader::IsEditorMap(&v);
        m_editorMap = v != 0;
        MapReader::GetMapProperty(1, &v);
        m_4ae = v != 0;
        MapReader::GetMapProperty(2, &v);
        m_4af = v != 0;
        MapReader::GetMapData(&m_mapSize, &mapType, &flags, reinterpret_cast<int *>(&m_startResourceLevel), &m_mapData24);
        m_30c = (mapType & 2) ? 2 : 1;
        if (m_30c == 2)
            m_314 = 1;
        else
            m_313 = 1;
        m_subtitle.Assign("");
        m_briefingText.Assign("");
        m_tipsText.Assign("");
        m_title.Assign("");

        /* the description: "title@subtitle@text" */
        char desc[0x4000], tips[0x4000];
        ReadDescription(desc, tips);
        if (desc[0]) {
            char *text = desc;
            char *at   = (char *)crt_mbsstr((unsigned char *)desc, (const unsigned char *)"@");
            if (at) {
                *at = 0;
                m_title.Assign(desc);
                text = at + 1;
                char *at2 = (char *)crt_mbsstr((unsigned char *)text, (const unsigned char *)"@");
                if (at2) {
                    *at2 = 0;
                    m_subtitle.Assign(text);
                    text = at2 + 1;
                }
            }
            m_briefingText.Assign(text);
        }
        if (tips[0])
            m_tipsText.Assign(tips);

        MapReader::GetNumberOfSetups(&m_setupCount);
        MapReader::GetNumberOfPlayers(&m_playerCount);
        m_316 = (flags & map::MAP_FLAG_316) && m_mapData24 == 1;
        m_317 = (flags & map::MAP_FLAG_317) != 0;
        m_318 = !(flags & map::MAP_FLAG_318) && m_mapData24 == 1;
        m_315 = !(flags & map::MAP_FLAG_NO_PREVIEW);
        m_4af = (flags & map::MAP_FLAG_4AF) != 0; /* quirk of the original kept: overwrites map property 2 read above */
        m_4b0 = (flags & map::MAP_FLAG_4B0) != 0;
        m_4b1 = (flags & map::MAP_FLAG_4B1) != 0;

        bool openSlots = false; /* a player other than the first is neither free nor a computer */
        int  humans    = 0;
        int  maxTeam   = 0;
        for (int i = 0; i < m_playerCount; i++) {
            wchar_t *pname = NULL, *ptext = NULL;
            int      type = 0, unused = 0, team = 0;
            MapReader::GetPlayerData(i + 1, setup, &m_race[i], &m_startX[i], &m_startY[i], &pname, &ptext, &type, &unused, &team);
            if (team < 0 || team > 8)
                team = 0;
            m_team[i] = team;
            /* buf[0] stays a guard byte: wcstombs returns -1 for a text it cannot convert */
            int n = (int)crt_wcstombs(buf + 1, ptext, 0x100);
            buf[1 + n] = 0;
            /* quirk of the original kept: one string for all players, the last one's text stays */
            m_playerText.Assign(buf + 1);
            if (crt_wcscmp(pname, EmptyName()) != 0)
                m_playerName[i].Assign(pname, (unsigned)crt_wcslen(pname));
            m_isComputerSlot[i] = type == 2;
            if (type == 0) { /* free */
                humans++;
                m_isFreeSlot[i]        = 1;
                m_playerType[i] = 1;
                if ((uint8_t)human)
                    m_playerType[i] = aiType == -1 ? 2 : aiType;
            } else {
                if (type != 2) {
                    if (i != 0)
                        openSlots = true;
                    humans++;
                }
                m_isFreeSlot[i] = 0;
                if (type == 2)
                    m_playerType[i] = aiType == -1 ? 2 : aiType;
                else
                    m_playerType[i] = 1;
            }
            if ((m_playerType[i] == 2 || m_playerType[i] == 3) && m_playerName[i] == EmptyName()) {
                msvc6::MsvcWString ai;
                AIPlayerName(&ai, i);
                m_playerName[i].Assign(ai);
                ai.Free();
            }
            if (m_team[i] > maxTeam)
                maxTeam = m_team[i];
            if (m_race[i] == 0xFF) {
                m_isRandomRace[i]  = 1;
                m_race[i] = 5;
            } else {
                m_isRandomRace[i] = 0;
            }
            if (m_campaignMap)
                m_1a0[i] = 0;
            winapi::oleaut32::SysFreeString(ptext);
            winapi::oleaut32::SysFreeString(pname);
        }
        if (m_playerCount == 1 || (m_317 && m_318) || !openSlots)
            m_listAsSinglePlayer = 1;
        if (humans >= 2)
            m_listAsMultiplayer = 1;
        m_teamCount = maxTeam + 1;
        for (int i = 0; i < m_playerCount; i++)
            if (m_team[i] < 9)
                m_teamSize[m_team[i]]++;
        if (m_teamCount != 1) {
            m_310 = (flags & map::MAP_FLAG_310) != 0;
            m_311 = (flags & map::MAP_FLAG_311) != 0;
        } else {
            m_313 = 0;
        }
        if (!setup && m_preview) {
            game_delete(m_preview);
            m_preview = NULL;
        }
        if (m_315 && (uint8_t)preview) {
            if (!setup && m_preview) {
                game_delete(m_preview);
                m_preview = NULL;
            }
            VARIANT image;
            MapReader::GetPreviewMapRawData(&m_previewW, &m_previewH, &image);
            void *pixels = *(void **)((char *)&image + 8);
            if (pixels) {
                /* quirk of the original kept: the VARIANT is not cleared */
                unsigned bytes = (unsigned)(m_previewW * m_previewH * 2);
                m_preview      = util::NewBytes<uint16_t>(bytes);
                memcpy(m_preview, pixels, bytes);
            }
        }
        MapReader::Close();

        /* the size of the map file */
        CFile f;
        S4R_CFile_Open(&f, &m_mapFile, 6, FILE_H, 0);
        m_mapFileSize = (int)S4R_CFile_GetSize(&f);
        S4R_CFile_Close(&f, FILE_H, 0);
    }

    for (int i = 0; i < m_playerCount; i++)
        m_slot[i] = i;
    if (m_teamCount == 1 || (m_318 && m_317 && !m_campaignMap && m_isSinglePlayer))
        m_312 = 1;
    if (!m_313 && m_312 && !m_314) {
        if (mode == 8 || (flags & map::MAP_FLAG_80)) {
            m_30c = 1;
            m_313 = 1;
            m_312 = 0;
        } else {
            m_30c = 5;
            m_312 = 1;
        }
    }
    m_311         = 0;
    m_4a4         = 1;
    m_mapChecksum = MapChecksum(m_mapId, m_playerCount, m_mapSize, mapType, flags);
    ApplyMapCheckResult(human);
    if ((uint8_t)twoPlayers && !(uint8_t)notTwo) {
        m_318 = 0;
        m_317 = 0;
        m_playerCount = 2;
        m_teamCount   = 2;
        m_team[0]     = 0;
        m_team[1]     = 1;
    }
    save.Free();
    name.Free();
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x4ED430: open a document (file / URL) with the shell; on failure the text of the error dialog is set   */
/* ------------------------------------------------------------------------ */
extern "C" bool CC_CDECL S4R_ShowHtml(msvc6::MsvcString file, msvc6::MsvcString params)
{
    msvc6::MsvcString target;
    target.InitEmpty();
    target.Assign("");
    target.Append(file);
    HINSTANCE r;
    if (params.len) {
        r = winapi::shell32::ShellExecuteA(util::SAppGlobals::MainWindow(), "open", target.CStr(), params.CStr(), NULL, SW_SHOW);
        /* bug of the original kept: the address of std::string::c_str is printed instead of the parameters */
        BBSupportTracePrintF(1, "ShowHtml: <%s, %u>, <%s, %u> : Shellexecute returned %u!", target.CStr(), target.len,
                             reinterpret_cast<const char *>(&msvc6::MsvcString::DestroyElement), params.len, r);
    } else {
        r = winapi::shell32::ShellExecuteA(util::SAppGlobals::MainWindow(), "open", target.CStr(), NULL, NULL, SW_SHOW);
        BBSupportTracePrintF(1, "ShowHtml: <%s, %u> : Shellexecute returned %u!", target.CStr(), target.len, r);
    }
    if ((int)(intptr_t)r > 32) {
        target.Free();
        file.Free();
        params.Free();
        return true;
    }
    /* the English text in `error` is not used; the error dialog shows the text of the table */
    msvc6::MsvcString error;
    error.InitEmpty();
    int code = (int)(intptr_t)r;
    int text;
    if (code == 2 || code == 3) {
        error.Assign("File not found!");
        text = 0x958;
    } else if (code == 0x1F) {
        error.Assign("No assocation with given filetype!");
        text = 0x952;
    } else { /* misleading message of the original kept: every other error is "No Memory!" */
        error.Assign("No Memory!");
        text = 0x956;
    }
    game::SErrorDialogText::Text()->Assign(resources::CTextManager::Current()->GetText(text));
    error.Free();
    target.Free();
    file.Free();
    params.Free();
    return false;
}

/* ------------------------------------------------------------------------ */
/* hooks                                                                    */
/* ------------------------------------------------------------------------ */
extern "C" {
CGameSettings *CC_THISCALL S4R_CGameSettings_ctor(CGameSettings *self) { return new (self) CGameSettings; }
void CC_THISCALL S4R_CGameSettings_dtor(CGameSettings *self) { self->~CGameSettings(); }
void CC_THISCALL S4R_CGameSettings_Reset(CGameSettings *self) { self->Reset(); }
bool CC_THISCALL S4R_CGameSettings_CheckMap(CGameSettings *self, const msvc6::MsvcString *name, int checksum)
{
    return self->CheckMap(*name, checksum);
}
void CC_THISCALL S4R_CGameSettings_ReadMapFileChecksum(CGameSettings *self, const msvc6::MsvcString *name)
{
    self->ReadMapFileChecksum(*name);
    S4R_NO_TAIL_JUMP();
}
bool CC_THISCALL S4R_CGameSettings_LoadMap(CGameSettings *self, msvc6::MsvcString name, int human, int hostAddress, int preview,
                                           int checksums, int setup, int aiType, int mode, int twoPlayers, int notTwo)
{
    return self->LoadMap(name, human, hostAddress, preview, checksums, setup, aiType, mode, twoPlayers, notTwo);
}
int CC_THISCALL S4R_CGameSettings_CountHumans(CGameSettings *self) { return self->CountHumans(); }
msvc6::MsvcString *CC_THISCALL S4R_CGameSettings_GetMapTitle(CGameSettings *self, msvc6::MsvcString *out) { return self->GetMapTitle(out); }
void CC_THISCALL S4R_CGameSettings_SetPlayerName2(CGameSettings *self, int player, const msvc6::MsvcWString *name)
{
    self->SetPlayerName2(player, *name);
}
/* hook entry point for 0x578140: thiscall, two stack arguments; the result pointer is returned in eax */
msvc6::MsvcWString *CC_THISCALL S4R_CGameSettings_CopyPlayerName2(CGameSettings *self, msvc6::MsvcWString *out, int index)
{
    msvc6::MsvcWString *r = self->CopyPlayerName2(out, index);
    S4R_NO_TAIL_JUMP();
    return r;
}
/* 0x578CF0: thunk to CGameSettings::Get4A7 */
uint8_t CC_THISCALL S4R_CGameSettings_Get4A7(CGameSettings *self)
{
    uint8_t r = self->Get4A7();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
/* hook entry points: cdecl, no arguments, the byte or the index in eax as the originals leave them */
int8_t CC_CDECL S4R_CGameSettings_FindLocalPlayerIndex(void)
{
    int8_t r = CGameSettings::FindLocalPlayerIndex();
    S4R_NO_TAIL_JUMP();
    return r;
}
uint8_t CC_CDECL S4R_CGameSettings_StateCode(void)
{
    uint8_t r = CGameSettings::StateCode();
    S4R_NO_TAIL_JUMP();
    return r;
}
/* hook entry point for 0x4CEDA0: cdecl, the result pointer is returned in eax */
msvc6::MsvcWString *CC_CDECL S4R_CGameSettings_AIPlayerName(msvc6::MsvcWString *out, int index)
{
    msvc6::MsvcWString *r = CGameSettings::AIPlayerName(out, index);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4F02C0: thunk to CGameSettings::ApplyMapCheckResult (thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_CGameSettings_ApplyMapCheckResult(CGameSettings *self, int human)
{
    self->ApplyMapCheckResult(human);
    S4R_NO_TAIL_JUMP();
}

/* 0x4D0EB0 (stdcall, one argument; ret 4): see the declaration. Returns the bool in al. */
bool CGameSettings::ByteRepeatsBefore(int n)
{
    if (n <= 0)
        return false;
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&Current()->m_2d4);
    for (int i = 0; i < n; ++i)
        if (bytes[i] == bytes[n])
            return true;
    return false;
}

/* the add-on test of 0x4CE490 */
static bool AddOnOrMissionCdAvailable()
{
    return addons::CAddOn::CallIsAvailable() || addons::CMissionCD2::CallIsAvailable() || addons::CMissionCD3::Current()->IsAvailable();
}

/* the loop of 0x4CE490: each player with race 5 (random) gets a real race */
void CGameSettings::ResolveRandomRaces()
{
    for (int i = 0; i < Current()->m_playerCount; i++) {
        int *race = Current()->m_race + i;
        if (*race != kRaceRandom)
            continue;
        if ((Current()->addOnFlags & 1) && AddOnOrMissionCdAvailable()) {
            *race = crt_rand() & 3;
            if (game::IsRace(*race, game::RaceKind::DarkTribe))
                *race = 4;
        } else {
            *race = crt_rand() % 3;
        }
    }
}

bool CC_STDCALL S4R_CGameSettings_ByteRepeatsBefore(int n)
{
    return CGameSettings::ByteRepeatsBefore(n);
}
}

/*
 * 0x4ce490 - replace "random" races (5) of the game setup with a real race.
 * Races 0-2 always; with an add-on installed and setup flag 1 set, also race 4
 * (rand() & 3 picks 0..3, and 3 is turned into 4).
 */
void CC_THISCALL S4R_RandomizeRaces(void *self)
{
    if (!static_cast<game::states::lobby::CStateLobbyGameSettings *>(self)->m_41c4)
        return;
    CGameSettings::ResolveRandomRaces();
}

/* 0x4E54D0 (see the header): for each slot below the count (+0x300, read again every pass) the team (+0x80) above the argument
 * is decremented. The original reads the global settings without a null check, as this does. */
CGameSettings *CGameSettings::DecrementTeamsAbove(int32_t team)
{
    for (int i = 0; i < Current()->m_playerCount; ++i) {
        if (Current()->m_team[i] > team)
            Current()->m_team[i]--;
    }
    return Current();   /* eax of the original: the settings pointer, reloaded in the loop */
}

game::CGameSettings *CC_CDECL S4R_CGameSettings_DecrementTeamsAbove(int32_t team)
{
    CGameSettings *const r = CGameSettings::DecrementTeamsAbove(team);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E5510 (see the header): n + 1 zeroed dwords (rep stosd of (n * 4 + 4) / 4), then marks[team of slot i] = 1 for each slot i
 * below the count. The team is read from the global settings, as in the original. */
int32_t CGameSettings::MarkTeams(int32_t teamCount, int32_t *marks)
{
    for (int32_t i = 0; i <= teamCount; ++i)
        marks[i] = 0;
    int32_t visited = 0;   /* eax of the original: the loop counter, 0 when the count is not above zero */
    for (int i = 0; i < Current()->m_playerCount; ++i) {
        marks[Current()->m_team[i]] = 1;
        visited = i + 1;
    }
    return visited;
}

int32_t CC_CDECL S4R_CGameSettings_MarkTeams(int32_t teamCount, int32_t *marks)
{
    const int32_t r = CGameSettings::MarkTeams(teamCount, marks);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57D020 (see the header): the slot scan. A slot index of -1 scans every slot below m_playerCount (read first); any other index
 * scans only that slot, as the original's range [index, index + 1) does, without a bounds check. The result is always true. */
bool CGameSettings::ClaimSlot(int32_t address, int32_t slot)
{
    CGameSettings *const g = Current();
    int32_t first = 0;
    int32_t last  = g->m_playerCount;
    if (slot != -1) {
        first = slot;
        last  = slot + 1;
    }
    for (int32_t i = first; i < last; ++i) {
        if (g->m_address[i] == address) {
            g->m_1a0[i]         = 1;
            g->openSlotCount    = g->openSlotCount - 1;
            g->m_1ac[i]         = 6;
            g->m_playerType[i]  = 1;
            g->m_isFreeSlot[i]  = 1;
            return true;
        }
    }
    return true;
}

bool CC_CDECL S4R_CGameSettings_ClaimSlot(int32_t address, int32_t slot)
{
    const bool r = CGameSettings::ClaimSlot(address, slot);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57CD20 (see the header). A slot is open when its m_1a0 flag is set and it has a player type, or, in a loaded save, when its
 * player is a computer (2 or 3). An open slot accepts a player without an address unless it is a human slot (1), and a player with
 * an address when it is a human slot or the game is a loaded save. */
bool CGameSettings::SeatJoiningPlayer(const SJoiningPlayer *player, int32_t slot)
{
    CGameSettings *const g = Current();
    int32_t first = 0;
    int32_t last  = g->m_playerCount;
    if (slot != -1) {
        first = slot;
        last  = slot + 1;
    }
    for (int32_t i = first; i < last; ++i) {
        const int type = g->m_playerType[i];
        const bool open = (g->m_1a0[i] != 0 && type != 0) || (g->m_isSavegame != 0 && (type == 2 || type == 3));
        if (!open)
            continue;
        const bool noAddress = player->address == 0;
        const bool accepts = noAddress ? type != 1 : (type == 1 || g->m_isSavegame != 0);
        if (!accepts)
            continue;

        g->m_address[i] = player->address;
        if (player->address != 0 && player->becomeHuman == 0) {
            Current()->m_1ac[i] = 0;
        } else {
            Current()->m_1ac[i] = 6;
            if (!noAddress) {
                Current()->m_1ac[i] = 0;
                Current()->m_playerType[i] = 1;
            }
        }
        {
            /* a temporary std::wstring of the name is assigned to the slot's name */
            msvc6::MsvcWString name;
            name.InitEmpty();
            msvc6::UnwindGuard onThrow([&name] { name.Free(); });
            const wchar_t *text = player->name; /* at offset 0 of the packed record */
            name.Assign(text, static_cast<unsigned>(crt_wcslen(text)));
            Current()->m_playerName[i].Assign(name);
        }
        Current()->m_1a0[i] = 0;
        ++Current()->openSlotCount;
        if (!SlotTeamIsUnique(i)) {
            do {
                Current()->m_slot[i] = (Current()->m_slot[i] + 1) & 7;
            } while (!SlotTeamIsUnique(i));
        }
        game::states::lobby::CStateLobbyGameSettings::RedrawStep();
        return true;
    }
    S4R_Trace("LanLobby: Player %s could not be connected", player);
    return false;
}

bool CC_CDECL S4R_CGameSettings_SeatJoiningPlayer(const game::SJoiningPlayer *player, int32_t slot)
{
    const bool r = CGameSettings::SeatJoiningPlayer(player, slot);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57B330 (see the header): the scan of the eight address slots (m_address) in order; the index of the first match, else 0. */
int32_t CGameSettings::FindAddressSlot(int32_t address)
{
    const CGameSettings *const g = Current();
    for (int32_t i = 0; i < 8; ++i) {
        if (g->m_address[i] == address)
            return i;
    }
    return 0;
}

int32_t CC_STDCALL S4R_CGameSettings_FindAddressSlot(int32_t address)
{
    const int32_t r = CGameSettings::FindAddressSlot(address);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57BC20 (see the header): the team slots (m_slot, +0x134) are compared; the slot itself is skipped. A clear m_1a0 byte of the other
 * slot makes it false. The original reads the global settings without a null check, as this does. */
bool CGameSettings::SlotTeamIsUnique(int32_t slot)
{
    const CGameSettings *const g = Current();
    for (int32_t i = 0; i < g->m_playerCount; ++i) {
        if (i == slot)
            continue;
        if (g->m_slot[i] == g->m_slot[slot] && g->m_1a0[i] == 0)
            return false;
    }
    return true;
}

bool CC_STDCALL S4R_CGameSettings_SlotTeamIsUnique(int32_t slot)
{
    const bool r = CGameSettings::SlotTeamIsUnique(slot);
    S4R_NO_TAIL_JUMP();
    return r;
}
