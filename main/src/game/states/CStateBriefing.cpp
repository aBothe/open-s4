/**
 * @file CStateBriefing.cpp
 * @brief CGameStateHandler, CStateBriefing
 * @details
 *   CStateBriefing, the mission briefing (dialog 0xA); OK loads the map and starts the game
 */

/*
 * CStateBriefing.cpp - CStateBriefing, the mission briefing (dialog 0xA); OK loads the map and starts the game
 */
#include "s4.h"
#include "game/states/StateFactories.hpp"
#include "resources/CTextManager.hpp"
#include "resources/CSoundManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CGfxManager.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/CTextScroller.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CStateBriefing.hpp"
#include "game/net/CNetGame.hpp"
#include "io/CFileSystem.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "game/states/campaigns/CStateCampaignDark.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "BBSupportImports.h"
#include "util/MessageBox.hpp"
#include "util/SAppGlobals.hpp"
#include "msvc6_crt.h"

using engine::CEvn_Event;
using ::game::CGameSettings;
using ::game::CTextScroller;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::campaigns::CStateBriefing;
using msvc6::MsvcString;
using msvc6::MsvcWString;

/* 0x00651C58: the Roman briefing text ids [field][mission]: subtitle, text, picture text, title; 3 missions (fields 0xC bytes apart) */
static const int kBriefingRomanTextIds[4][3] = {
    {0xD23, 0xD24, 0xD25},
    {0xD2C, 0xD2D, 0xD2E},
    {0xD2F, 0xD30, 0xD31},
    {0xD32, 0xD33, 0xD34},
};
/* 0x00651C88: the Viking briefing text ids [field][mission]; 3 missions (fields 0xC bytes apart) */
static const int kBriefingVikingTextIds[4][3] = {
    {0xE98, 0xE99, 0xE9A},
    {0xEA1, 0xEA2, 0xEA3},
    {0xEA4, 0xEA5, 0xEA6},
    {0xEA7, 0xEA8, 0xEA9},
};
/* 0x00651CB8: the Mayan briefing text ids [field][mission]; 3 missions (fields 0xC bytes apart) */
static const int kBriefingMayaTextIds[4][3] = {
    {0xA03, 0xA04, 0xA05},
    {0xA0C, 0xA0D, 0xA0E},
    {0xA0F, 0xA10, 0xA11},
    {0xA12, 0xA13, 0xA14},
};
/* 0x00651CE8: the Dark Tribe briefing text ids [field][mission]; 12 missions (fields 0x30 bytes apart) */
static const int kBriefingDarkTextIds[4][12] = {
    {0x33A, 0x33B, 0x33C, 0x33D, 0x33E, 0x33F, 0x340, 0x341, 0x342, 0x343, 0x344, 0x345},
    {0x322, 0x323, 0x324, 0x325, 0x326, 0x327, 0x328, 0x329, 0x32A, 0x32B, 0x32C, 0x32D},
    {0x32E, 0x32F, 0x330, 0x331, 0x332, 0x333, 0x334, 0x335, 0x336, 0x337, 0x338, 0x339},
    {0x346, 0x347, 0x348, 0x349, 0x34A, 0x34B, 0x34C, 0x34D, 0x34E, 0x34F, 0x350, 0x351},
};
/* text ids per campaign (1..4), [mission]: subtitle, text, picture text, title */
static const int *const kBriefingTextIds[4][4] = {
    {kBriefingRomanTextIds[0], kBriefingRomanTextIds[1], kBriefingRomanTextIds[2], kBriefingRomanTextIds[3]},
    {kBriefingVikingTextIds[0], kBriefingVikingTextIds[1], kBriefingVikingTextIds[2], kBriefingVikingTextIds[3]},
    {kBriefingMayaTextIds[0], kBriefingMayaTextIds[1], kBriefingMayaTextIds[2], kBriefingMayaTextIds[3]},
    {kBriefingDarkTextIds[0], kBriefingDarkTextIds[1], kBriefingDarkTextIds[2], kBriefingDarkTextIds[3]},
};
/* 0x005FD844: the briefing pictures [campaign * 12 + mission], campaigns 0..4: 60 = 5 rows x 12. Row 0 (no campaign) holds packed bytes, kept as read */
static const int kBriefingImages[60] = {
    0x0, 0x1000000, 0x1000100, 0x1010001, 0x10101, 0x0, 0x1010101, 0x1, 0x1010000, 0x10101, 0x0, 0x0,
    0x101, 0x102, 0x103, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x107, 0x108, 0x109, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x104, 0x105, 0x106, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x10A, 0x10B, 0x10C, 0x10D, 0x10E, 0x10F, 0x110, 0x111, 0x112, 0x113, 0x114, 0x115,
};
const int *CStateBriefing::BriefingImages() { return kBriefingImages; }

CGameState *CC_CDECL CStateBriefing::Create(int param) { return new CStateBriefing(param); }

/* the formats of CampaignMapFormats() and CampaignSpeechFormats(), index campaign - 1; the sixth string of each group is
 * default-constructed and never assigned */
static const int kCampaignFormatNames = 5;
static const int kCampaignFormatSlots = 6;
static const char *const kCampaignMapFormatTexts[kCampaignFormatNames] = {
    "Map\\Campaign\\roman%02i.map", "Map\\Campaign\\viking%02i.map", "Map\\Campaign\\maya%02i.map",
    "Map\\Campaign\\dark%02i.map", "Map\\Campaign\\troja%02i.map"};
static const char *const kCampaignSpeechFormatTexts[kCampaignFormatNames] = {
    "Snd\\Campaign\\roman%02i.mp3", "Snd\\Campaign\\viking%02i.mp3", "Snd\\Campaign\\maya%02i.mp3",
    "Snd\\Campaign\\dark%02i.mp3", "Snd\\Campaign\\troja%02i.mp3"};

/* 0x4C0F20 (cdecl, no arguments; ret 0; nothing reads eax): the CRT static initializer's part for the map formats; its
 * thunk 0x4C0F10 registers the destructor (0x4C10F0) with atexit. The original stores a stack byte in each allocator
 * byte; that byte is not read, so the port stores 0. */
void CC_CDECL CStateBriefing::InitMapFormats()
{
    for (int i = 0; i < kCampaignFormatSlots; i++) {
        CampaignMapFormats()[i].InitEmpty();
        if (i < kCampaignFormatNames)
            CampaignMapFormats()[i].Assign(kCampaignMapFormatTexts[i]);
    }
}

/* 0x4C1120 (cdecl, no arguments; ret 0; nothing reads eax): the same for the speech formats (thunk 0x4C1110, destructor
 * 0x4C12F0 registered by 0x4C12E0). */
void CC_CDECL CStateBriefing::InitSpeechFormats()
{
    for (int i = 0; i < kCampaignFormatSlots; i++) {
        CampaignSpeechFormats()[i].InitEmpty();
        if (i < kCampaignFormatNames)
            CampaignSpeechFormats()[i].Assign(kCampaignSpeechFormatTexts[i]);
    }
}

/* 0x4D0670, called by the map starts of the briefings (StartMapFile and the other briefing states through
   CStateBriefing::CopyGfx35To1 (0x4D0670)): copies GFX\35.<ext> over GFX\1.<ext> for the ten extensions. A failed SetFileAttributes is
   logged and the copy goes on; a failed CopyFile is logged and the function returns false. */
bool CC_CDECL CStateBriefing::CopyGfx35To1()
{
    resources::CGfxManager::Current()->DisableGfxFile(1);

    static const char *const kExtensions[10] = {".gfx", ".gil", ".p24", ".p25", ".p26", ".p44", ".p45", ".p46", ".pi2", ".pi4"};
    char dir[0x104];
    GetCurrentDirectoryA(sizeof dir, dir);
    for (int i = 0; i < 10; i++) {
        char src[0x200], dst[0x200];
        crt_snprintf(src, sizeof src, "%s\\GFX\\35%s", dir, kExtensions[i]);
        crt_snprintf(dst, sizeof dst, "%s\\GFX\\1%s", dir, kExtensions[i]);
        if (!SetFileAttributesA(dst, FILE_ATTRIBUTE_NORMAL))
            S4R_Log("::SetFileAttributes() at file %s failed!", dst);
        if (!CopyFileA(src, dst, FALSE)) {
            S4R_Log("::CopyFile() %s -> %s failed!", src, dst);
            return false;
        }
    }
    return true;
}

/* 0x4C2420: the four briefing texts of a campaign mission */
void CC_CDECL CStateBriefing::SetTexts(int campaign, int mission)
{
    ::game::states::campaigns::CStateBriefing::Campaign() = campaign;
    ::game::states::campaigns::CStateBriefing::Mission()  = mission;
    if ((unsigned)(campaign - 1) > 3)
        return;
    const int *const *ids = kBriefingTextIds[campaign - 1];
    ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(resources::CTextManager::Current()->GetText(ids[0][mission]));
    ::game::states::campaigns::CStateBriefing::BodyText().Assign(resources::CTextManager::Current()->GetText(ids[1][mission]));
    ::game::states::campaigns::CStateBriefing::PictureText().Assign(resources::CTextManager::Current()->GetText(ids[2][mission]));
    ::game::states::campaigns::CStateBriefing::TitleText().Assign(resources::CTextManager::Current()->GetText(ids[3][mission]));
}

CStateBriefing::CStateBriefing(int param)
{
    /* the game's vtable 0x005D8A54 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005D8A54u;
    resources::CSoundManager::Current()->StopMusic();
    SetGuiModeIfNeeded();
    m_previewShown = 0;
    m_campaign     = param & 0xFFFF;
    m_mission      = (param >> 16) & 0xFFFF;
    /* dead code of the original kept: campaign 4 is tested on its own, but it is != 0 anyway */
    ::game::states::campaigns::CStateBriefing::IsCampaign()   = m_campaign == 4 ? 1 : m_campaign != 0;
    ::game::states::campaigns::CStateBriefing::PictureShown() = 0;
    if (::game::states::campaigns::CStateBriefing::IsCampaign()) {
        SetTexts(m_campaign, m_mission);
    } else {
        /* a map chosen elsewhere: the texts come from the game settings */
        ::game::states::campaigns::CStateBriefing::BodyText().Assign(::game::CGameSettings::Current()->m_briefingText);
        ::game::states::campaigns::CStateBriefing::PictureText().Assign(::game::CGameSettings::Current()->m_tipsText);
        ::game::states::campaigns::CStateBriefing::TitleText().Assign(::game::CGameSettings::Current()->m_title);
        ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(::game::CGameSettings::Current()->m_subtitle);
    }
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
    S4R_Log("briefing state created, campaign %d mission %d", m_campaign, m_mission + 1);

    if (m_campaign == 0)
        return;
    /* the spoken briefing */
    char path[256];
    crt_snprintf(path, 0xFF, CStateBriefing::CampaignSpeechFormats()[m_campaign - 1].CStr(), m_mission + 1);
    MsvcString file;
    file.InitEmpty();
    if (!::io::CFileSystem::Current()->FindFile(&file, path, 0x300004))
        ShowError(DLG_BRIEFING, resources::CTextManager::Current()->GetText(0x95A));
    else
        resources::CSoundManager::Current()->PlaySpeech(file.CStr(), 100, 0x40);
    file.Free();
}

CStateBriefing::~CStateBriefing() { engine::IGuiEngine::Current()->CloseDialog(DLG_BRIEFING); }

void CStateBriefing::Open() { S4R_OpenStartScreensWith(DLG_BRIEFING, S4R_BriefingDialogProc); }

/* 0x4C22D0, a copy of 0x4D6050 for dialog 0xA */
bool CStateBriefing::CreateGui(void *guiSet) { return S4R_CreateGuiEngineWith(guiSet, DLG_BRIEFING, S4R_BriefingDialogProc); }

bool CStateBriefing::Run()
{
    if (!(CStateBriefing::RenderInit() & 1)) {
        CStateBriefing::RenderInit() |= 1;
        CStateBriefing::LastRender() = timeGetTime();
    }
    if (!::game::states::campaigns::CStateBriefing::IsCampaign() && !m_previewShown) {
        ShowPreview(true);
        m_previewShown = 1;
    }
    if (CStateBriefing::LastRender() + 30 < timeGetTime()) {
        CStateBriefing::LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* the minimap of the chosen map in the owner-drawn image 0x81B */
void CStateBriefing::ShowPreview(bool show)
{
    if (!show) {
        engine::IGuiEngine::Current()->EraseOwnerImage(DLG_BRIEFING, 0x81B);
        return;
    }
    char *gs = reinterpret_cast<char *>(::game::CGameSettings::Current());
    if (!gs || !*(void **)(gs + 0x374))
        return;
    char      rect[16]; /* SGuiRect, not used */
    uint16_t *pixels = NULL;
    unsigned  pitch  = 0;
    engine::IGuiEngine::Current()->LockOwnerImage(DLG_BRIEFING, 0x81B, rect, &pixels, &pitch);
    if (!pixels)
        return;
    gs = reinterpret_cast<char *>(::game::CGameSettings::Current());
    /* 0x4CF690: a second copy of 0x4DBD20 */
    ::game::states::addons::CStateMDRandomMapParameters::RenderPreview(*(const uint16_t **)(gs + 0x374), pixels, pitch, *(int *)(gs + 0x378), *(int *)(gs + 0x37C));
    engine::IGuiEngine::Current()->UnlockOwnerImage(DLG_BRIEFING, 0x81B);
}

/* paths of the map argument */
static const size_t kMapPathSize = MAX_PATH; /* S4R_FileTitle copies the map's path into 260 bytes */

static char LowerCase(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

/* with a drive or starting at a root (also \\server\share) */
static bool IsAbsolutePath(const char *path) { return path[0] == '\\' || (path[0] != 0 && path[1] == ':'); }

static bool IsExistingFile(const char *path)
{
    const DWORD attributes = GetFileAttributesA(path);
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

/* The next argument of a command line, without its quotes; `cursor` moves behind it. An argument too long for `out`
   comes back empty. False at the end of the line. */
static bool NextArgument(const char *&cursor, char *out, size_t size)
{
    while (*cursor == ' ' || *cursor == '\t')
        cursor++;
    if (!*cursor)
        return false;
    bool   quoted = false, tooLong = false;
    size_t length = 0;
    for (; *cursor && (quoted || (*cursor != ' ' && *cursor != '\t')); cursor++) {
        if (*cursor == '"')
            quoted = !quoted;
        else if (length + 1 < size)
            out[length++] = *cursor;
        else
            tooLong = true;
    }
    out[tooLong ? 0 : length] = 0;
    return true;
}

/* a file name ending in ".map" that is not an option of the game ("/name", "-name" or "name=value") */
static bool IsMapArgument(const char *argument)
{
    const size_t length = strlen(argument);
    if (length < 5 || argument[0] == '/' || argument[0] == '-')
        return false;
    const char *extension = argument + length - 4;
    if (extension[0] != '.' || LowerCase(extension[1]) != 'm' || LowerCase(extension[2]) != 'a' || LowerCase(extension[3]) != 'p')
        return false;
    for (const char *c = argument; *c && *c != '\\' && *c != ':'; c++)
        if (*c == '=')
            return false;
    return true;
}

/* The first map file named on the command line, with backslashes. False when there is none. */
static bool FindMapArgument(char *out, size_t size)
{
    const char *cursor = GetCommandLineA();
    if (!NextArgument(cursor, out, size)) /* the program */
        return false;
    while (NextArgument(cursor, out, size)) {
        for (char *c = out; *c; c++)
            if (*c == '/' && c != out)
                *c = '\\';
        if (IsMapArgument(out))
            return true;
    }
    return false;
}

/* The path StartMapFile takes: an absolute path inside the game folder (the current folder) becomes relative to it, so
   that the game settings hold the same name as after a start through the menus; one outside stays absolute; a relative
   path is relative to the game's Map folder. False when the result does not fit. */
static bool ResolveMapPath(const char *argument, char (&path)[kMapPathSize])
{
    const char *prefix = "";
    if (!IsAbsolutePath(argument)) {
        prefix = "Map\\";
    } else {
        char        folder[kMapPathSize];
        const DWORD length = GetCurrentDirectoryA(sizeof folder - 1, folder);
        if (length != 0 && length < sizeof folder - 1) {
            DWORD end = length;
            if (folder[end - 1] != '\\')
                folder[end++] = '\\';
            DWORD i = 0;
            while (i < end && LowerCase(argument[i]) == LowerCase(folder[i]))
                i++;
            if (i == end)
                argument += end;
        }
    }
    if (strlen(prefix) + strlen(argument) >= sizeof path)
        return false;
    crt_snprintf(path, sizeof path, "%s%s", prefix, argument);
    return true;
}

/* "OK": load the campaign map into new game settings and start the game */
/* the start of a map file: LoadMap, the network game and the game state. The campaign and mission numbers go
   into the settings (0, 0 for a map that is not a campaign mission); `path` is the map's file name, relative to the game
   folder. An absolute path (only from the command line) is taken as it is: the file system does not find one.
   Returns false when the game was not started. */
static bool StartMapFile(const char *path, int campaign, int mission, bool fromCommandLine = false)
{
    resources::CGfxManager::Current()->DisableGfxFile(1);
    if (!CStateBriefing::CopyGfx35To1()) {
        CGameStateHandler::PushState(&::game::states::menus::CStateMessageBox::Create, 0x95E);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return false;
    }
    resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1);
    void *mem      = game_new(0x4C4);
    ::game::CGameSettings::Current() = mem ? new (mem) CGameSettings : NULL;

    MsvcString file;
    file.InitEmpty();
    bool loaded = false;
    bool found;
    if (fromCommandLine && IsAbsolutePath(path)) {
        file.Assign(path);
        found = IsExistingFile(path);
    } else {
        found = ::io::CFileSystem::Current()->FindFile(&file, path, 0x300004);
    }
    if (found) {
        MsvcString arg; /* by value: the callee destroys it */
        MSVCP60_CopyCtor(&arg, &file);
        loaded = ::game::CGameSettings::Current()->LoadMap(arg, 1, 0, 0, 1, 0, ::game::CGameSettings::ChosenAILevel(), -1, 0, 0);
    }
    if (!loaded) {
        /* a start from the command line has no briefing to show the error on: the caller reports it */
        if (!fromCommandLine)
            ShowError(DLG_BRIEFING, resources::CTextManager::Current()->GetText(0x95A));
        /* misleading message of the original kept: also when the map was found but not loaded */
        BBSupportTracePrintF(3, "Campaign map '%s' not found!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return false;
    }

    char *gs = reinterpret_cast<char *>(::game::CGameSettings::Current());
    /* not part of the original: a map named on the command line needs no campaign or release flag (editor maps) */
    if (fromCommandLine && (!gs[0x361] || gs[0x360] == 1))
        S4R_Log("map argument: the campaign and release flags of %s are not set, started anyway", path);
    else if (!gs[0x361] || gs[0x360] == 1) {
        /* bug of the original kept: an English text in the dialog, not one of the text table */
        ShowError(DLG_BRIEFING, "Error reading Campaign Map File!");
        BBSupportTracePrintF(3, "Campaign Map '%s' not Campaign and/or Release Map!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return false;
    }

    engine::IGuiEngine::Current()->EnableEventInput(false);
    char *net = (char *)NewNetGame();
    gs        = reinterpret_cast<char *>(::game::CGameSettings::Current());
    *(int *)(gs + 0x58) = *(int *)(gs + 0x300);
    net = (char *)::game::net::CNetGame::Current();
    ::game::CGameSettings::Current()->m_address[0] = net[0xC] ? S4R_CGameHost_LocalAddress(reinterpret_cast<game::net::CGameHost *>(*(void **)(net + 8))) : 0x0100007F;

    MsvcWString name;
    ::config::CConfigManager::CopyPlayerName(&name);
    ::game::CGameSettings::Current()->m_playerName[0].Assign(name);
    name.Free();

    ::game::CGameSettings::Current()->m_campaign = campaign;
    ::game::CGameSettings::Current()->m_mission = mission;
    /* the game kind of the save: 3 for a campaign mission; a map named on the command line is a free map (kind 1,
       the "Free Maps" list; the original's free map start sets 1 at 0x4EDC49), so its quick save lists there */
    ::game::CGameSettings::Current()->m_gameMode = fromCommandLine ? 1 : 3;
    for (int i = 0; i < ::game::CGameSettings::Current()->m_playerCount; i++)
        ::game::CGameSettings::Current()->m_1a0[i] = 0;
    /* not part of the original: the lobby draws the random races before a start (0x4CE490); this start skips the lobby, and
       race 5 left in place indexes past the race tables */
    if (fromCommandLine)
        ::game::CGameSettings::ResolveRandomRaces();
    S4R_CNetGame_Start(::game::net::CNetGame::Current(), 1, 1, ::game::CGameSettings::Current()->m_playerCount, NULL);
    S4R_Log("campaign map %s loaded, starting the game", path);
    CGameStateHandler::PushStateInlined(STATE_GAME, 0);
    ::game::CGameStateHandler::StateListChanged() = 1;
    file.Free();
    return true;
}

static void StartCampaignMission(int campaign, int mission)
{
    char path[256];
    crt_snprintf(path, 0xFF, CStateBriefing::CampaignMapFormats()[campaign - 1].CStr(), mission + 1);
    StartMapFile(path, campaign, mission);
}

/* Not part of the original: "S4Rebuild.exe <map file>" (the launcher passes its arguments on to the game, so this is also
   what opening a .map file associated with it does) starts that map at once, without the menus. Returns false when no
   map file is named or it cannot be started; the startup then goes on as usual. */
bool S4R_StartMapFromCommandLine()
{
    char argument[2 * kMapPathSize]; /* an absolute path inside the game folder gets shorter */
    if (!FindMapArgument(argument, sizeof argument))
        return false;
    char path[kMapPathSize];
    if (ResolveMapPath(argument, path)) {
        S4R_Log("map argument: starting the map %s", path);
        if (StartMapFile(path, 0, 0, true))
            return true;
    }
    char message[sizeof argument + 40];
    crt_snprintf(message, sizeof message, "Could not start the map\n%s", argument);
    util::ShowMessage(util::SAppGlobals::MainWindow(), message, "S4Rebuild", MB_ICONWARNING);
    return false;
}

bool CStateBriefing::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_BRIEFING_BACK);
        return true;
    case CMD_BRIEFING_BACK:
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->StopSounds();
        if (!::game::states::campaigns::CStateBriefing::IsCampaign()) {
            /* back to the network lobby */
            S4R_CNetGame_Start((::game::net::CNetGame *)NewNetGame(), 1, 0, 0, NULL);
            CGameStateHandler::PushState(&::game::states::lobby::CStateLobbyGameSettings::Create, 1);
            ::game::CGameStateHandler::StateListChanged() = 1;
            S4R_PlayGuiSound(0x41B, 0);
            return true;
        }
        DeleteGameSettings();
        CGameStateHandler::PushState(m_campaign == 4 ? &::game::states::campaigns::CStateCampaignDark::Create : &::game::states::campaigns::CStateCampaign3X3::Create, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    case CMD_BRIEFING_OK:
        resources::CSoundManager::Current()->StopSounds();
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
        if (!::game::states::campaigns::CStateBriefing::IsCampaign()) {
            CGameStateHandler::PushState(STATE_GAME, 0);
            ::game::CGameStateHandler::StateListChanged() = 1;
            return true;
        }
        StartCampaignMission(m_campaign, m_mission);
        return true;
    case CMD_CLOSE_ERROR:
        engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR);
        Open();
        return true;
    case CMD_BRIEFING_GUI_CLOSED:
        m_previewShown = 0;
        return true;
    default:
        return false;
    }
}

/* 0x534420 (cdecl, no arguments; ret; eax = the scroller): the single player's briefing scroller (0xA0A548) is set up with the
   body control 0x809 (shown), the hidden measuring control 0x818 and dialog 0xA, seven lines visible. Guess of the owner: the
   briefing state; the caller is not known yet. */
::game::CTextScroller *CC_CDECL ::game::states::campaigns::CStateBriefing::InitBodyScroller()
{
    return CTextScroller::Instance().Init(0xA, 0x818, 0xA, 0x809, 7);
}

/* 0x534420: thunk to CStateBriefing::InitBodyScroller (cdecl, no arguments; ret) */
::game::CTextScroller *CC_CDECL S4R_CStateBriefing_InitBodyScroller()
{
    ::game::CTextScroller *const result = ::game::states::campaigns::CStateBriefing::InitBodyScroller();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_CDECL S4R_InitBriefingDialog()
{
    engine::IGuiEngine::Current()->SetControlVisibility(DLG_BRIEFING, 0x818, false);
    CTextScroller::Instance().SetText(::game::states::campaigns::CStateBriefing::BodyText().CStr());
    if (!resources::CTextManager::Current())
        return;
    engine::IGuiEngine::Current()->SetText(DLG_BRIEFING, 0x806, resources::CTextManager::Current()->GetText(0x370));
    engine::IGuiEngine::Current()->SetText(DLG_BRIEFING, 0x814, ::game::states::campaigns::CStateBriefing::TitleText().CStr());
    engine::IGuiEngine::Current()->SetText(DLG_BRIEFING, 0x815, ::game::states::campaigns::CStateBriefing::SubtitleText().CStr());
    engine::IGuiEngine::Current()->SetControlVisibility(DLG_BRIEFING, 0x81A, false);
    engine::IGuiEngine::Current()->SetControlVisibility(DLG_BRIEFING, 0x81B, false);
    engine::IGuiEngine::Current()->SetImages(DLG_BRIEFING, 0x81A, ::game::states::campaigns::CStateBriefing::BriefingImages()[::game::states::campaigns::CStateBriefing::Campaign() * 12 + ::game::states::campaigns::CStateBriefing::Mission()], 0);
    engine::IGuiEngine::Current()->SetText(DLG_BRIEFING, 0x80A, engine::IGuiEngine::EmptyText());
}

bool CC_CDECL S4R_BriefingDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitBriefingDialog(); break;
    /* bug of the original kept: bit 16 of `param`, as in dialog 8 */
    case GUI_EVENT_HOVER:       S4R_GuiSound(param & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_WHEEL: {
        short delta = (short)((unsigned)ctrl >> 16);
        if (delta > 0)
            CTextScroller::Instance().Up();
        else if (delta < 0)
            CTextScroller::Instance().Down();
        break;
    }
    case GUI_EVENT_CLOSE:
        S4R_SendCommand(CMD_BRIEFING_GUI_CLOSED);
        break;
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case 0x807: S4R_GuiSound(2); S4R_SendCommand(CMD_BRIEFING_BACK); break;
        case 0x808: S4R_GuiSound(2); S4R_SendCommand(CMD_BRIEFING_OK); break;
        case 0x816: CTextScroller::Instance().Up(); break; /* scroll buttons: no click sound */
        case 0x817: CTextScroller::Instance().Down(); break;
        case 0x819: { /* check box: show the picture (campaign) or the minimap, with its text */
            bool on = (ctrl >> 16) & 1;
            engine::IGuiEngine::Current()->SetText(DLG_BRIEFING, 0x80A, on ? ::game::states::campaigns::CStateBriefing::PictureText().CStr() : engine::IGuiEngine::EmptyText());
            if (!::game::states::campaigns::CStateBriefing::IsCampaign()) {
                engine::IGuiEngine::Current()->SetControlVisibility(DLG_BRIEFING, 0x81B, on);
                ::game::states::campaigns::CStateBriefing::PictureShown() = on;
            } else {
                engine::IGuiEngine::Current()->SetControlVisibility(DLG_BRIEFING, 0x81A, on);
            }
            break;
        }
        }
        break;
    }
    return true;
}

S4R_STATE_THUNKS(CStateBriefing)
void CC_THISCALL S4R_CStateBriefing_ShowPreview(CStateBriefing *self, bool show) { self->ShowPreview(show); }
bool CC_THISCALL S4R_CStateBriefing_CreateGui(CStateBriefing *self, void *guiSet) { return self->CreateGui(guiSet); }
