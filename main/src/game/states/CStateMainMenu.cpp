/**
 * @file CStateMainMenu.cpp
 * @brief CGameStateHandler, CStateMainMenu: the main menu game state and its dialogs
 * @details
 *   GUI engine creation (0x4D6050) and the main screen builder (0x53F1D0), which decides which menu buttons are shown;
 *   the manual and tips URL getters (0x4D56C0, 0x4D5800: a copy of config::CConfigManager::ManualUrl() / config::CConfigManager::TipsUrl() through MSVCP60's copy
 *   constructor). The main menu state (factory, constructor, destructor, Run, menu command handler), loading the start
 *   screens GUI set, the main screen dialog procedure, the game setup dialog init and the lobby session list.
 */

/*
 * CStateMainMenu.cpp - CStateMainMenu, the main menu game state, and the dialogs it drives
 *
 *   0x4D4A40  factory of the main menu state (the state list stores this function)
 *   0x4D4AA0  constructor: music volume, GUI mode, open the start screens, jump to a sub-menu,
 *             or (parameter 5) start a multiplayer web game described in netgame.ini
 *   0x4D5130  scalar deleting destructor, 0x4D5150 destructor
 *   0x4D51A0  event handler: the menu commands sent by the main screen buttons
 *   0x4D5940  Run: renders the GUI at most every 30 ms
 *   0x4D59C0  load "Menu\GUISetStartscreens.dat" once, create the GUI engine or reopen dialog 0
 *   0x540420  dialog procedure of the main screen (dialog 0)
 *   0x53D8F0  initialise the game setup dialog (texts, add-on checkbox)
 *   0x532E70  fill the session list of the multiplayer lobby (dialog 2)
 *
 * The constructor and 0x4D59C0 use BaseLib's file classes, which the compiler
 * inlined. Here those objects are laid out byte for byte (CFile/CFileEx
 * in s4.h) and the out-of-line member functions of the game are called on them.
 * The C++ exception bookkeeping of the original (destroying the locals when a
 * file function throws) is not reproduced: an exception passes through these
 * frames to the caller's handler, and only the temporary strings leak.
 */
#include "engine/ExeImage.hpp"
#include "engine/ForBuild.hpp"
#include "game/info/CInstallationInfo.hpp"
#include "s4.h"
#include "util/SAppGlobals.hpp"
#include "util/SSystemInfo.hpp"
#include "util/GameHeap.hpp"
#include "util/MessageBox.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "resources/CTextManager.hpp"
#include "addons/CGoldPlusCompatibility.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "addons/CMissionCD3.hpp"
#include "addons/CMissionCD.hpp"
#include "resources/CGfxManager.hpp"
#include "engine/IEventEngine.hpp"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "game/CGameSettings.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "addons/IExtraCD.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "game/StateList.hpp"
#include "game/net/CNetGame.hpp"
#include "io/CFileSystem.hpp"
#include "game/GameState.hpp"
#include "config/CConfigManager.hpp"
#include "addons/SStartScreens.hpp"
#include "engine/SDisplayInfo.hpp"
#include "game/SErrorDialogText.hpp"
/* the commit of this build (tools\gen_build_info.ps1); the fallback is for checks without the build's include path */
#if __has_include("BuildInfo.generated.hpp")
#include "BuildInfo.generated.hpp"
#else
#define S4R_COMMIT_HASH      "unknown"
#define S4R_COMMIT_DATE      ""
#define S4R_COMMIT_TIMESTAMP ""
#endif

using ::game::states::menus::CStateMainMenu;
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"
#include "game/savegame/CStateLoadType.hpp"
#include "game/states/CStateCredits.hpp"
#include "game/states/CStateLocalType.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/states/CStateSlideshow.hpp"
#include "game/states/CStateTutorial.hpp"
#include "game/states/campaigns/CStateAOCampaignMayan.hpp"
#include "game/states/campaigns/CStateAOCampaignRoman.hpp"
#include "game/states/campaigns/CStateAOCampaignTrojan.hpp"
#include "game/states/campaigns/CStateAOCampaignViking.hpp"
#include "game/states/campaigns/CStateAOCampaigns.hpp"
#include "game/states/campaigns/CStateAOCampaignsSettle.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "game/states/campaigns/CStateCampaignDark.hpp"
#include "game/states/campaigns/CStateMD2Campaigns.hpp"
#include "game/states/campaigns/CStateMDCampaignMayan.hpp"
#include "game/states/campaigns/CStateMDCampaignRoman.hpp"
#include "game/states/campaigns/CStateMDCampaignViking.hpp"
#include "game/states/campaigns/CStateMDCampaigns.hpp"
#include "game/states/campaigns/CStateMDCampaignsEcoConflict.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/states/campaigns/CStateXMD3Campaigns.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/CStateLobbyLoadMP.hpp"
#include "game/states/lobby/CStateLobbyMultiplayerType.hpp"
#include "msvc6_crt.h"
#include "game/AddOnFlags.hpp"

using engine::CEvn_Event;
using io::CFile;
using io::CFileEx;
using ::game::CGameSettings;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::menus::CStateMainMenu;
using ::addons::IExtraCD;
using engine::IGuiEngine;
using ::game::states::MenuEntry;
using msvc6::MsvcString;

#define DLG_MAIN         0
#define DLG_LOBBY        2
#define DLG_SETUP_SINGLE 0x12
#define DLG_ERROR        0x14

/* menu commands (CEvn_Event::type) */
#define CMD_KEY            0x0D
#define CMD_SINGLE_PLAYER  0x2B
#define CMD_MULTIPLAYER    0x2C
#define CMD_EXIT           0x2D
#define CMD_LOAD_GAME      0x2E
#define CMD_TUTORIAL       0x2F
#define CMD_CREDITS        0x31
#define CMD_MANUAL         0x32
#define CMD_TIPS           0x33
#define CMD_CLOSE_ERROR    0x72
#define CMD_MISSIONCD      0x1B59
#define CMD_ADDON          0x1F41
#define CMD_MISSIONCD2     0x2329
#define CMD_MISSIONCD3     0x251D

/* ------------------------------------------------------------------------ */
/* 0x4D59C0 - start screens GUI set and GUI engine                          */
/* ------------------------------------------------------------------------ */

/* CFileEx f; (inlined constructor) */
void FileEx_Construct(CFileEx *f)
{
    f->vbptr     = VBTBL_CFileEx;
    f->vbaseVptr = VTBL_IFileEx;
    f->file.vptr = VTBL_IFile_base;
    f->file.name.Init("test");
    f->file.delimiters.allocator = 0;
    MSVCP60_Tidy(&f->file.delimiters, false);
    f->file.msvcFile = 0;
    f->file.vptr    = VTBL_CFile;
    f->file.isTextMode = 1;
    MSVCP60_Assign(&f->file.delimiters, " /\n\r\t", 5);

    int virtualBaseOffset = f->vbptr[1]; /* offset of the virtual base IFileEx from vbptr (0x20) */
    f->file.vptr = VTBL_CFileEx;
    *(const void **)((char *)&f->vbptr + virtualBaseOffset) = VTBL_CFileEx_IFileEx;
    *(int *)((char *)&f->vbptr + virtualBaseOffset - 4)     = virtualBaseOffset - 0x20; /* vtordisp */
    f->file.isTextMode = 1;
    f->mappingHandle = 0;
    f->mappedView    = 0;
    f->isFromArchive = 0;
    f->isMapped      = 0;
    f->file.msvcFile = 0;
    f->fileSize      = 0;
    f->mapPosition   = 0;
}

void *FileEx_Base(CFileEx *f) { return (char *)&f->vbptr + f->vbptr[1]; }

/* ~CFileEx() (inlined destructor) */
void FileEx_Destruct(CFileEx *f)
{
    int virtualBaseOffset = f->vbptr[1];
    f->file.vptr = VTBL_CFileEx;
    *(const void **)((char *)&f->vbptr + virtualBaseOffset) = VTBL_CFileEx_IFileEx;
    *(int *)((char *)&f->vbptr + virtualBaseOffset - 4)     = virtualBaseOffset - 0x20;
    S4R_CFileEx_Close(FileEx_Base(f), FILEEX_H, 0x92);
    f->file.vptr = VTBL_CFile;
    S4R_CFile_Close(&f->file, FILE_H, 0);
    f->file.delimiters.Free();
    f->file.name.Free();
    f->file.vptr = VTBL_IFile_base;
}

/* first part of 0x4D59C0 (and of its copies 0x4C2030, 0x4C43E0): load the GUI set once */
void S4R_LoadStartScreensGuiSet()
{
    if (!::addons::SStartScreens::GuiSet()) {
        CFileEx f;
        FileEx_Construct(&f);
        S4R_CFileEx_OpenC(FileEx_Base(&f), "Menu\\GUISetStartscreens.dat", 6, 0, FILEEX_H, 0x5C);
        ::addons::SStartScreens::GuiSet() = game_new(S4R_CFileEx_GetSize(&f));
        S4R_CFileEx_Read(FileEx_Base(&f), ::addons::SStartScreens::GuiSet(), 1, S4R_CFileEx_GetSize(&f), FILEEX_H,
                                 0x6E);
        S4R_CFileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
        FileEx_Destruct(&f);
        ::addons::CGoldPlusCompatibility::AdaptStartScreensGuiSet(::addons::SStartScreens::GuiSet());
        S4R_Log("start screens GUI set loaded");
    }
}

/* 0x4D59C0 and its copies: the GUI set, then create the GUI engine with `dialog` or open `dialog` */
void S4R_OpenStartScreensWith(int dialog, GuiDialogProc proc)
{
    S4R_LoadStartScreensGuiSet();
    if (!engine::IGuiEngine::Current()) {
        if (!S4R_CreateGuiEngineWith(::addons::SStartScreens::GuiSet(), dialog, proc)) {
            util::ShowMessage(util::SAppGlobals::MainWindow(), "Error initializing User Interface!\nFehler beim Erstellen des User Interfaces!",
                        "S4", MB_ICONWARNING);
            crt_exit(0);
        }
    } else {
        engine::IGuiEngine::Current()->OpenDialog(dialog, proc);
    }
}

void CC_CDECL S4R_OpenStartScreens() { S4R_OpenStartScreensWith(DLG_MAIN, S4R_MainScreenDialogProc); }

/* ------------------------------------------------------------------------ */
/* 0x4D4A40 / 0x4D4AA0 - creating the main menu state                        */
/* ------------------------------------------------------------------------ */

CGameState *CC_CDECL CStateMainMenu::Create(int param) { return new CStateMainMenu(param); }

/* Parameter 5: the game was started by a web game launcher that left a netgame.ini.
 * Returns false when the constructor has to return at once (network start failed). */
static bool StartNetGame(void)
{
    void *settings = game_new(0x4C4);
    ::game::CGameSettings::Current() = settings ? new (settings) CGameSettings : NULL;
    int localPlayerCreator = 0;

    /* CFile f; (inlined constructor) */
    CFile f;
    char     alloc = 0;
    f.vptr        = VTBL_IFile_base;
    f.name.Init("test");
    MSVCP60_CtorAlloc(&f.delimiters, &alloc);
    f.msvcFile = 0;
    f.vptr    = VTBL_CFile;
    f.isTextMode = 1;
    MSVCP60_Assign(&f.delimiters, " /\n\r\t", 5);

    MsvcString fileName;
    fileName.Init("netgame.ini");
    S4R_CFile_Open(&f, &fileName, 5, FILE_H, 0);
    fileName.Free();

    /* like the original: the buffer is neither terminated nor freed */
    char *text = util::NewBytes<char>(S4R_CFile_GetSize(&f));
    S4R_CFile_Read(&f, text, S4R_CFile_GetSize(&f), 1, FILE_H, 0);
    S4R_CFile_Close(&f, FILE_H, 0);
    if (crt_strstr(text, "LocalPlayerCreator=true"))
        localPlayerCreator = 1;

    void *net = game_new(0x18);
    net        = net ? S4R_CNetGame_ctor((::game::net::CNetGame *)net, true) : NULL;
    ::game::net::CNetGame::Current() = static_cast<::game::net::CNetGame *>(net);
    bool started = S4R_CNetGame_Start((::game::net::CNetGame *)net, localPlayerCreator, 0, 0, "netgame.ini");
    S4R_Log("netgame.ini: local player creator %d, network start %s", localPlayerCreator, started ? "ok" : "FAILED");

    if (!started) {
        S4R_Trace("GameHost: Unrecoverable network error while starting network for multiplayer webgame!");
        CGameStateHandler::PushState(&::game::states::menus::CStateMessageBox::Create, 0x962);
        GameState back = {&::game::states::menus::CStateMainMenu::Create, 0};
        ::game::StateList::Instance().PushBack(&back);
        ::game::CGameStateHandler::StateListChanged() = 1;
    } else {
        uint8_t isHost = *((uint8_t *)net + 4);
        if (::game::CGameSettings::Current()->m_isSavegame) {
            static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0())->CallReleaseOwned();
            CGameStateHandler::PushState(&::game::states::lobby::CStateLobbyLoadMP::Create, isHost);
        } else {
            if (isHost)
                S4R_PlayGuiSound(0x41B, 1);
            else
                engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
            CGameStateHandler::PushState(&::game::states::lobby::CStateLobbyGameSettings::Create, *((uint8_t *)::game::net::CNetGame::Current() + 4));
        }
        ::game::CGameStateHandler::StateListChanged() = 1;
    }

    /* ~CFile() */
    f.vptr = VTBL_CFile;
    S4R_CFile_Close(&f, FILE_H, 0);
    f.delimiters.Free();
    f.name.Free();
    return started;
}

/* sub-menus the state can open right away (constructor parameter) */
static const GameStateFactory kSubMenu[0x12] = {
    NULL,                   /* 0: main screen only */
    &::game::states::campaigns::CStateCampaignDark::Create,    /* 1: CStateCampaignDark */
    &::game::states::campaigns::CStateCampaign3X3::Create,     /* 2: CStateCampaign3X3 */
    &::game::states::menus::CStateTutorial::Create,         /* 3 */
    NULL,                   /* 4: unknown command */
    NULL,                   /* 5: web game, see StartNetGame */
    &::game::states::addons::CStateMDCampaignRoman::Create,     /* 6 */
    &::game::states::addons::CStateMDCampaignMayan::Create,     /* 7 */
    &::game::states::addons::CStateMDCampaignViking::Create,     /* 8 */
    &::game::states::addons::CStateMDCampaignsEcoConflict::Create,     /* 9 */
    &::game::states::addons::CStateMDRandomMapParameters::Create,     /* 10 */
    &::game::states::addons::CStateAOCampaignRoman::Create,     /* 11 */
    &::game::states::addons::CStateAOCampaignMayan::Create,     /* 12 */
    &::game::states::addons::CStateAOCampaignViking::Create,     /* 13 */
    &::game::states::addons::CStateAOCampaignTrojan::Create,     /* 14 */
    &::game::states::addons::CStateAOCampaignsSettle::Create,     /* 15 */
    &::game::states::addons::CStateMD2Campaigns::Create,  /* 16: back to the "New World" menu */
    &::game::states::addons::CStateXMD3Campaigns::Create,  /* 17: back to the Mission CD 3 menu */
};

CStateMainMenu::CStateMainMenu(int param)
{
    /* the game's vtable 0x005D9904 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005D9904);
    m_keySequence = 0;
    if (resources::CSoundManager::Current()) {
        resources::CSoundManager::Current()->SetMusicVolume(::config::CConfigManager::MusicOn() ? ::config::CConfigManager::MusicVolume() : 0);
        resources::CSoundManager::Current()->SetSoundVolume(::config::CConfigManager::Sound2On() ? ::config::CConfigManager::Sound2Volume() : 0);
    }
    m_param = param;
    if (!engine::IGfxEngine::Current() || !engine::IGfxEngine::Current()->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    S4R_OpenStartScreens();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
    S4R_Log("main menu state created, parameter %d", param);

    unsigned p = (unsigned)m_param;
    if (p == 5) {
        if (!StartNetGame())
            return; /* bug of the original kept: no menu music, and m_leave stays uninitialised */
    } else if (p > engine::ForBuild(0x11u, 0x10u) || p == 4) {
        S4R_Trace("MainMenu: Unknown Command!!");
    } else if (p != 0) {
        GameState next = {kSubMenu[p], 0};
        ::game::StateList::Instance().PushBack(&next);
        ::game::CGameStateHandler::StateListChanged() = 1;
    }

    /* menu music: a random "Snd\Romans*.mp3" */
    MsvcString music;
    music.InitEmpty();
    if (::io::CFileSystem::Current()->FindFile(&music, "Snd\\Romans*.mp3", 0x20001))
        resources::CSoundManager::Current()->PlayMusic(5, 4, music.CStr());
    else
        resources::CSoundManager::Current()->StopMusic();
    m_leave = 0;
    music.Free();
}

/* ------------------------------------------------------------------------ */
/* 0x4D5130 / 0x4D5150 - destruction                                         */
/* ------------------------------------------------------------------------ */

CStateMainMenu::~CStateMainMenu() { engine::IGuiEngine::Current()->CloseDialog(DLG_MAIN); }

/* ------------------------------------------------------------------------ */
/* 0x4D5940 - Run                                                            */
/* ------------------------------------------------------------------------ */

bool CStateMainMenu::Run()
{
    if (m_param == 0) {
        if (!(::game::states::menus::CStateMainMenu::MenuRenderInit() & 1)) {
            ::game::states::menus::CStateMainMenu::MenuRenderInit() |= 1;
            ::game::states::menus::CStateMainMenu::MenuLastRender() = timeGetTime();
        }
        if (::game::states::menus::CStateMainMenu::MenuLastRender() + 30 < timeGetTime()) {
            ::game::states::menus::CStateMainMenu::MenuLastRender() = timeGetTime();
            engine::IGuiEngine::Current()->RenderGui();
            engine::IGfxEngine::Current()->RenderFrame(false, false);
            engine::IGfxEngine::Current()->ShowFrame();
        }
    }
    return !m_leave;
}

/* ------------------------------------------------------------------------ */
/* 0x4D51A0 - menu commands                                                  */
/* ------------------------------------------------------------------------ */

static void ShowErrorDialog()
{
    engine::IGuiEngine::Current()->CloseDialog(DLG_MAIN);
    engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}

/* manual / tips: the original passes both strings by value, ShowHtml destroys them */
/* 0x4D56C0 - the manual's URL: a copy of the global string config::CConfigManager::ManualUrl() (the original inlines the std::string copy
 * constructor; here the import does it). The result is the hidden out pointer, the function is CDECL with ret 0. */
MsvcString *CC_CDECL S4R_GetManualPath(MsvcString *out)
{
    MSVCP60_CopyCtor(out, config::CConfigManager::ManualUrl());
    return out;
}

/* 0x4D5800 - the tips' URL: a copy of the global string config::CConfigManager::TipsUrl(), as S4R_GetManualPath */
MsvcString *CC_CDECL S4R_GetTipsPath(MsvcString *out)
{
    MSVCP60_CopyCtor(out, config::CConfigManager::TipsUrl());
    return out;
}

static bool ShowHtmlPage(MsvcString *(CC_CDECL *getPath)(MsvcString *))
{
    MsvcString anchor, path;
    anchor.Init("");
    getPath(&path);
    return S4R_ShowHtml(path, anchor);
}

bool CStateMainMenu::HandleEvent(const CEvn_Event *ev)
{
    GameStateFactory next;
    switch (ev->type) {
    case CMD_KEY: {
        /* a hidden key combination (two presses with both modifier bits 0xC set, then a third) runs the
           installation check */
        bool modifiers = (ev->lParam & 0xC) == 0xC;
        if (m_keySequence < 2) {
            if (ev->wParam == 2 && modifiers)
                m_keySequence++;
            else
                m_keySequence = 0;
        }
        if (ev->wParam == 3 && m_keySequence == 2 && modifiers) {
            bool ok = static_cast<game::info::CInstallationInfo *>(engine::SDisplayInfo::Object())->CallCheckInstallation(0);
            util::ShowMessage(util::SAppGlobals::MainWindow(), ok ? "Check successful." : "Check failed!", "Installation check",
                        ok ? MB_ICONINFORMATION : MB_ICONWARNING);
        }
        return true;
    }
    case CMD_SINGLE_PLAYER:
        CGameStateHandler::PushState(&::game::states::campaigns::CStateLocalType::Create, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    case CMD_MULTIPLAYER:
        if (!util::SSystemInfo::HasWinsock2()) {
            static const char kText[] = "Netzwerkfehler! Bitte \xfc" "berpr\xfc" "fen Sie die Netzwerkkonfiguration!";
            MSVCP60_Assign(game::SErrorDialogText::Text(), kText, sizeof kText - 1);
            ShowErrorDialog();
            return true;
        }
        next = &::game::states::lobby::CStateLobbyMultiplayerType::Create;
        break;
    case CMD_EXIT:
        CGameStateHandler::PushState(&::game::states::menus::CStateSlideshow::Create, 1); /* the same state function, parameter 1 = leave the game */
        ::game::CGameStateHandler::StateListChanged() = 1;
        return false;
    case CMD_LOAD_GAME:      next = &::game::states::menus::CStateLoadType::Create; break;
    case CMD_TUTORIAL:       next = &::game::states::menus::CStateTutorial::Create; break;
    case CMD_CREDITS:        next = &::game::states::menus::CStateCredits::Create; break;
    case CMD_MANUAL:
        if (!ShowHtmlPage(S4R_GetManualPath))
            ShowErrorDialog();
        return true;
    case CMD_TIPS:
        ShowHtmlPage(S4R_GetTipsPath);
        return true;
    case CMD_CLOSE_ERROR:
        engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR);
        S4R_OpenStartScreens();
        return true;
    case CMD_MISSIONCD:      next = &::game::states::addons::CStateMDCampaigns::Create; break;
    case CMD_ADDON:          next = &::game::states::addons::CStateAOCampaigns::Create; break;
    case CMD_MISSIONCD2:     next = &::game::states::addons::CStateMD2Campaigns::Create; break;
    case CMD_MISSIONCD3: {
        if (engine::RunningExeBuild() != engine::ExeBuild::Reference)
            return false; /* 2.50.1508 has no Mission CD 3 and no case for this command */
        /* the only case of this function where the compiler inlined std::list::insert(end(), state) */
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateXMD3Campaigns::Create, 1);
        ::game::CGameStateHandler::StateListChanged() = 1;
        S4R_Log("main menu command 0x%X", ev->type);
        return true;
    }
    default:
        return false;
    }
    S4R_Log("main menu command 0x%X", ev->type);
    CGameStateHandler::PushState(next, 1);
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* Entry points for the hooks on the original members (qualified calls, no virtual dispatch) */
CStateMainMenu *CC_THISCALL S4R_MainMenuState_ctor(CStateMainMenu *self, int param) { return new (self) CStateMainMenu(param); }
void CC_THISCALL S4R_MainMenuState_dtor(CStateMainMenu *self) { self->CStateMainMenu::~CStateMainMenu(); }
CStateMainMenu *CC_THISCALL S4R_MainMenuState_DeletingDtor(CStateMainMenu *self, int flags)
{
    self->CStateMainMenu::~CStateMainMenu();
    if (flags & 1)
        operator delete(self);
    return self;
}
bool CC_THISCALL S4R_MainMenuState_Run(CStateMainMenu *self) { return self->CStateMainMenu::Run(); }
bool CC_THISCALL S4R_MainMenuState_HandleEvent(CStateMainMenu *self, const CEvn_Event *ev)
{
    return self->CStateMainMenu::HandleEvent(ev);
}

/* ------------------------------------------------------------------------ */
/* 0x540420 - dialog procedure of the main screen                            */
/* ------------------------------------------------------------------------ */

/* button position (row of g_mainMenu) of the controls 0x9E3..0x9F7 */
static const signed char kControlPosition[0x15] = {2, 3, 8, 4, 0, 5, 6, 7, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                                                   1, 9, 10, 11};

bool CC_CDECL S4R_MainScreenDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;

    switch (event) {
    case GUI_EVENT_OPEN:
        S4R_BuildMainScreen();
        break;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(((unsigned)ctrl >> 16) & 1 ? 1 : 0);
        break;
    case GUI_EVENT_CLICK: {
        S4R_GuiSound(2);
        unsigned i = (unsigned)(ctrl & 0xFFFF) - 0x9E3;
        /* 2.50.1508 ends before the control of the Mission CD 3 button */
        if (i >= engine::ForBuild(sizeof kControlPosition, sizeof kControlPosition - 1) || kControlPosition[i] < 0)
            break;
        /* send the command of the button to the current state (0x4D51A0 for the main menu) */
        S4R_SendCommand(CStateMainMenu::MainMenu(kControlPosition[i], ::game::states::menus::CStateMainMenu::MainMenuCombo()).command);
        break;
    }
    case GUI_EVENT_TOOLTIP:
        engine::IGuiEngine::Current()->SetTooltip(param == -1 ? "" : resources::CTextManager::Current()->GetText(param));
        break;
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x53D8F0 - game setup dialog                                              */
/* ------------------------------------------------------------------------ */

static void SetDialogText(int ctrl, int textId)
{
    const char *text = resources::CTextManager::Current()->GetText(textId);
    engine::IGuiEngine::Current()->SetText(CStateMainMenu::CurrentDialog(), ctrl, text);
}

static void UpdateAddOnFlag(IExtraCD *cd)
{
    if (cd->IsAvailable())
        ::AddOnFlags::Bits() |= 1;
    else
        ::AddOnFlags::Bits() &= ~1;
}

void CC_CDECL S4R_InitGameSetupDialog()
{
    if (!resources::CTextManager::Current())
        return;

    /* bit 0: the races of the Add-On or of Mission CD 2/3 can be used */
    if (::addons::CAddOn::Current())
        UpdateAddOnFlag(::addons::CAddOn::Current());
    if (!(::AddOnFlags::Bits() & 1)) {
        if (::addons::CMissionCD2::Current())
            UpdateAddOnFlag(::addons::CMissionCD2::Current());
        if (!(::AddOnFlags::Bits() & 1) && ::addons::CMissionCD3::Current() && ::addons::CMissionCD3::Current()->IsAvailable())
            ::AddOnFlags::Bits() |= 1;
    }

    SetDialogText(0x970, 0x7E1);
    SetDialogText(0x98C, 0x80E);
    SetDialogText(0x990, 0x819);
    SetDialogText(0x9AA, 0x7F1);
    SetDialogText(0x9B2, 0x805);
    SetDialogText(0x9B1, 0x802);
    SetDialogText(0x9B3, 0x807);
    SetDialogText(0x9BD, 0x80C);
    engine::IGuiEngine::Current()->SetEditProperties(CStateMainMenu::CurrentDialog(), 0x9BE, 8, engine::guiengine::EditFlags::AllChars);
    engine::IGuiEngine::Current()->SetEditProperties(CStateMainMenu::CurrentDialog(), 0x994, 0x20, engine::guiengine::EditFlags::Name);
    SetDialogText(0x9CA, 0x804);
    SetDialogText(0x9CD, 0x129);

    bool newRaces = ::addons::CAddOn::CallIsAvailable() || ::addons::CMissionCD2::CallIsAvailable();
    engine::IGuiEngine::Current()->SetControlVisibility(CStateMainMenu::CurrentDialog(), 0x9CD, newRaces);
    newRaces = ::addons::CAddOn::CallIsAvailable() || ::addons::CMissionCD2::CallIsAvailable();
    engine::IGuiEngine::Current()->SetControlVisibility(CStateMainMenu::CurrentDialog(), 0x9CC, newRaces);
    engine::IGuiEngine::Current()->SelectControl(CStateMainMenu::CurrentDialog(), 0x9CC, ::AddOnFlags::Bits() & 1);

    bool anyAddOn = ::addons::CMissionCD::Current()->IsAvailable() || ::addons::CAddOn::CallIsAvailable() ||
                    ::addons::CMissionCD2::CallIsAvailable() ||
                    (::addons::CMissionCD3::Current() && ::addons::CMissionCD3::Current()->IsAvailable());
    engine::IGuiEngine::Current()->EnableControl(CStateMainMenu::CurrentDialog(), 0x9CB, anyAddOn);
    engine::IGuiEngine::Current()->EnableControl(CStateMainMenu::CurrentDialog(), 0x991, CStateMainMenu::CurrentDialog() == DLG_SETUP_SINGLE);
    S4R_Log("game setup dialog 0x%X: new races checkbox %s, %s, add-on settings %s", CStateMainMenu::CurrentDialog(),
            newRaces ? "shown" : "hidden", (::AddOnFlags::Bits() & 1) ? "checked" : "unchecked", anyAddOn ? "enabled" : "disabled");
}

/* ------------------------------------------------------------------------ */
/* 0x532E70 - session list of the multiplayer lobby                          */
/* ------------------------------------------------------------------------ */

/* session object of the lobby */
#define SESSION(i)              (::game::states::lobby::CStateLobbyConnect::Sessions()[i])
#define SESSION_NAME(s)         (*(const wchar_t **)((s) + 0x04)) /* std::wstring buffer */
#define SESSION_MAP(s)          (*(const char **)((s) + 0x14))    /* std::string buffer */
#define SESSION_PLAYERS(s)      (*(int *)((s) + 0x30))
#define SESSION_MAX_PLAYERS(s)  (*(int *)((s) + 0x34))
#define SESSION_TYPE(s)         (*(int *)((s) + 0x38))
#define SESSION_LOCKED(s)       (*(uint8_t *)((s) + 0x3C))
#define SESSION_NEEDS_ADDON(s)  (*(uint8_t *)((s) + 0x45))

void CC_CDECL S4R_UpdateLobbyList()
{
    /* The original builds an empty std::string through two temporaries and erases it at the end;
       the inlined string code has no visible effect. */
    MsvcString unused;
    unused.Init("");

    char buf[256];
    for (int i = 0; i < 8; i++) {
        const int *row = CStateMainMenu::LobbyRows()[i];
        int        idx = ::game::states::lobby::CStateLobbyConnect::Scroll() + i;
        if (i < ::game::states::lobby::CStateLobbyConnect::SessionCount() && ::game::states::lobby::CStateLobbyConnect::Sessions()) {
            const wchar_t *name = SESSION_NAME(SESSION(idx));
            crt_wcstombs(buf, name ? name : MsvcWString_Nullstr, sizeof buf);
            engine::IGuiEngine::Current()->SetText(DLG_LOBBY, row[0], buf);
            engine::IGuiEngine::Current()->SetControlVisibility(DLG_LOBBY, row[0], true);
            engine::IGuiEngine::Current()->EnableControl(DLG_LOBBY, row[0],
                                     SESSION_PLAYERS(SESSION(idx)) < SESSION_MAX_PLAYERS(SESSION(idx)));
            if (!::addons::CAddOn::CallIsAvailable() && !::addons::CMissionCD2::CallIsAvailable())
                engine::IGuiEngine::Current()->EnableControl(DLG_LOBBY, row[0], !(SESSION_NEEDS_ADDON(SESSION(idx)) & 1));

            const char *map = SESSION_MAP(SESSION(idx));
            engine::IGuiEngine::Current()->SetText(DLG_LOBBY, row[1], map ? map : MsvcString_Nullstr);
            engine::IGuiEngine::Current()->SetControlVisibility(DLG_LOBBY, row[1], true);

            wsprintfA(buf, " %d - %d", SESSION_PLAYERS(SESSION(idx)), SESSION_MAX_PLAYERS(SESSION(idx)));
            engine::IGuiEngine::Current()->SetText(DLG_LOBBY, row[2], buf);
            engine::IGuiEngine::Current()->SetControlVisibility(DLG_LOBBY, row[2], true);

            int type  = SESSION_TYPE(SESSION(idx));
            int image = type == 1 ? 0x1F : type == 2 ? 0x1E : 0x1D;
            engine::IGuiEngine::Current()->SetImages(DLG_LOBBY, row[3], image, 0);
            engine::IGuiEngine::Current()->SetControlVisibility(DLG_LOBBY, row[3], true);

            engine::IGuiEngine::Current()->SetImages(DLG_LOBBY, row[4], SESSION_LOCKED(SESSION(idx)) ? 0x59 : 0x57, 0);
            engine::IGuiEngine::Current()->SetControlVisibility(DLG_LOBBY, row[4], true);
        } else {
            for (int c = 0; c < 5; c++)
                engine::IGuiEngine::Current()->SetControlVisibility(DLG_LOBBY, row[c], false);
        }
    }

    unused.Free();
}

/* ------------------------------------------------------------------------ */
/* the main screen (dialog 0), built when its dialog procedure opens it   */
/* ------------------------------------------------------------------------ */

/*  Building the main screen of the main menu
 *
 * The main screen is dialog 0 of "Menu\GUISetStartscreens.dat". Its dialog
 * procedure (0x540420) calls S4R_BuildMainScreen when the dialog opens.
 *
 * The screen has 12 button positions. Which button sits at which position
 * depends on the installed add-ons, so the game keeps a table
 * CStateMainMenu::MainMenu()[position][combination] of {command, text id, visible}, where the
 * combination is a bit mask of the installed add-ons:
 *     1 = Mission CD, 2 = Add-On, 4 = Mission CD 2, 8 = Mission CD 3.
 * Clicking a button sends the command of the entry to the main menu state
 * (0x4D51A0); the add-on commands open the add-ons' own menus:
 *     0x1B59 Mission CD    0x1F41 Add-On    0x2329 Mission CD 2    0x251D Mission CD 3
 *
 * So whether the "New World" entry (Mission CD 2) appears is decided by
 * g_pMissionCD2->IsAvailable(), see addons.c.
 */


#define CMD_MISSIONCD3  0x251D
#define TEXT_MISSIONCD3 0xEAA
#define CMD_SINGLEPLAYER_ROW_MARK 0x2B /* the Mission CD 3 button is inserted above the entry with this command */

#define GUI_DIALOG_MAIN 0
#define CTRL_VERSION    0x9EB
#define CTRL_COPYRIGHT  0x9F3
#define CTRL_LOGO       0x9EC

typedef struct MenuInit { int command, textId; uint8_t visible; } MenuInit;

/* CStateMainMenu::MainMenu()[0..10][0..7] as the original stores them (extracted from the code at 0x53f1eb..0x53f9dd) */
static const MenuInit kInitialMenu[11][8] = {
    {{0x2f, 0x835, 0}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}},
    {{0x2f, 0x835, 1}, {0x1b59, 0xba0, 1}, {0x1f41, 0x2f, 1}, {0x1f41, 0x2f, 1}, {0x2329, 0xa15, 1}, {0x1b59, 0xba0, 1}, {0x1f41, 0x2f, 1}, {0x1f41, 0x2f, 1}},
    {{0x2b, 0x817, 1}, {0x2b, 0x817, 1}, {0x2b, 0x817, 1}, {0x1b59, 0xba0, 1}, {0x2b, 0x817, 1}, {0x2329, 0xa15, 1}, {0x2329, 0xa15, 1}, {0x1b59, 0xba0, 1}},
    {{0x2c, 0x809, 1}, {0x2c, 0x809, 1}, {0x2c, 0x809, 1}, {0x2b, 0x817, 1}, {0x2c, 0x809, 1}, {0x2b, 0x817, 1}, {0x2b, 0x817, 1}, {0x2329, 0xa15, 1}},
    {{0x32, 0x7f0, 1}, {0x32, 0x7f0, 1}, {0x32, 0x7f0, 1}, {0x2c, 0x809, 1}, {0x32, 0x7f0, 1}, {0x2c, 0x809, 1}, {0x2c, 0x809, 1}, {0x2b, 0x817, 1}},
    {{0x33, 0x81c, 1}, {0x33, 0x81c, 1}, {0x33, 0x81c, 1}, {0x32, 0x7f0, 1}, {0x33, 0x81c, 1}, {0x32, 0x7f0, 1}, {0x32, 0x7f0, 1}, {0x2c, 0x809, 1}},
    {{0x2e, 0x7ee, 1}, {0x2e, 0x7ee, 1}, {0x2e, 0x7ee, 1}, {0x33, 0x81c, 1}, {0x2e, 0x7ee, 1}, {0x33, 0x81c, 1}, {0x33, 0x81c, 1}, {0x32, 0x7f0, 1}},
    {{0x31, 0x7d0, 1}, {0x31, 0x7d0, 1}, {0x31, 0x7d0, 1}, {0x2e, 0x7ee, 1}, {0x31, 0x7d0, 1}, {0x2e, 0x7ee, 1}, {0x2e, 0x7ee, 1}, {0x33, 0x81c, 1}},
    {{0x2d, 0x7e0, 1}, {0x2d, 0x7e0, 1}, {0x2d, 0x7e0, 1}, {0x31, 0x7d0, 1}, {0x2d, 0x7e0, 1}, {0x31, 0x7d0, 1}, {0x31, 0x7d0, 1}, {0x2e, 0x7ee, 1}},
    {{0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 1}, {0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 1}, {0x2d, 0x7e0, 1}, {0x31, 0x7d0, 1}},
    {{0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 0}, {0x2329, 0x2f, 0}, {0x2d, 0x7e0, 0}, {0x2329, 0x2f, 0}, {0x2329, 0xa15, 0}, {0x2d, 0x7e0, 1}},
};

/* control of each button position */
static const int kPositionControl[12] = {0x9E7, 0x9F4, 0x9E3, 0x9E4, 0x9E6, 0x9E8, 0x9E9, 0x9EA, 0x9E5, 0x9F5, 0x9F6,
                                         ::addons::CGoldPlusCompatibility::kMissionCD3Button};

/* order in which the original sets the texts and the visibility (it matters only for identical behaviour) */
static const int kTextOrder[12]       = {2, 3, 8, 4, 0, 5, 6, 7, 1, 9, 10, 11};
static const int kVisibilityOrder[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};

static void SetEntry(MenuEntry *e, int command, int textId, uint8_t visible)
{
    e->command = command;
    e->textId  = textId;
    e->visible = visible;
}

static void CopyEntry(MenuEntry *dst, const MenuEntry *src)
{
    /* the original copies the three dwords, padding included */
    memcpy(dst, src, sizeof *dst);
}

static void FillMenuTable(void)
{
    for (int pos = 0; pos < 11; pos++)
        for (int combo = 0; combo < 8; combo++) {
            const MenuInit *m = &kInitialMenu[pos][combo];
            SetEntry(&CStateMainMenu::MainMenu(pos, combo), m->command, m->textId, m->visible);
        }
    if (CStateMainMenu::MenuCombinationCount() == 8)
        return; /* 2.50.1508: no eleventh position and no Mission CD 3 */
    for (int combo = 0; combo < 16; combo++)
        SetEntry(&CStateMainMenu::MainMenu(11, combo), 0x2D, 0x7E0, 0);

    /*
     * With Mission CD 3 (combinations 8..15): take the layout without it (combo - 8)
     * and insert the Mission CD 3 button at the position of the 0x2B entry,
     * moving that entry and everything below it down by one.
     */
    for (int combo = 8; combo < 16; combo++) {
        int pos = 11;
        do {
            pos--;
            CopyEntry(&CStateMainMenu::MainMenu(pos + 1, combo), &CStateMainMenu::MainMenu(pos, combo - 8));
        } while (CStateMainMenu::MainMenu(pos, combo - 8).command != CMD_SINGLEPLAYER_ROW_MARK);
        SetEntry(&CStateMainMenu::MainMenu(pos, combo), CMD_MISSIONCD3, TEXT_MISSIONCD3, 1);
        while (pos > 0) {
            pos--;
            CopyEntry(&CStateMainMenu::MainMenu(pos, combo), &CStateMainMenu::MainMenu(pos, combo - 8));
        }
    }
}

/* bit mask of the installed add-ons, computed with the same calls in the same order as the original */
static int InstalledAddOnCombination(void)
{
    int combo;
    if (::addons::CMissionCD::Current()->IsAvailable() && ::addons::CAddOn::CallIsAvailable() && ::addons::CMissionCD2::CallIsAvailable())
        combo = 7;
    else if (::addons::CMissionCD2::CallIsAvailable())
        combo = ::addons::CMissionCD::Current()->IsAvailable() ? 5 : (::addons::CAddOn::CallIsAvailable() ? 6 : 4);
    else if (::addons::CAddOn::CallIsAvailable())
        combo = ::addons::CMissionCD::Current()->IsAvailable() ? 3 : 2;
    else
        combo = ::addons::CMissionCD::Current()->IsAvailable() ? 1 : 0;
    if (::addons::CMissionCD3::Current() && ::addons::CMissionCD3::Current()->IsAvailable())
        combo += 8;
    return combo;
}

/* 0x53f1d0 - fill the main screen: button table, add-on combination, texts, visibility, version, logo */
void CC_CDECL S4R_BuildMainScreen()
{
    FillMenuTable();
    ::game::states::menus::CStateMainMenu::MainMenuCombo() = InstalledAddOnCombination();
    if (!resources::CTextManager::Current())
        return;

    for (int i = 0; i < 12; i++) {
        int pos = kTextOrder[i];
        if (pos >= CStateMainMenu::MenuPositionCount())
            continue;
        const char *text = resources::CTextManager::Current()->GetText(CStateMainMenu::MainMenu(pos, ::game::states::menus::CStateMainMenu::MainMenuCombo()).textId);
        engine::IGuiEngine::Current()->SetText(GUI_DIALOG_MAIN, kPositionControl[pos], text);
    }
    for (int i = 0; i < CStateMainMenu::MenuPositionCount(); i++) {
        int pos = kVisibilityOrder[i];
        engine::IGuiEngine::Current()->SetControlVisibility(GUI_DIALOG_MAIN, kPositionControl[pos],
                                        CStateMainMenu::MainMenu(pos, ::game::states::menus::CStateMainMenu::MainMenuCombo()).visible);
    }

    /* not in the original: show the decision in the log */
    S4R_Log("main screen: add-on combination %d (MissionCD %d, AddOn %d, MissionCD2 %d, MissionCD3 %d)",
            ::game::states::menus::CStateMainMenu::MainMenuCombo(), ::game::states::menus::CStateMainMenu::MainMenuCombo() & 1, (::game::states::menus::CStateMainMenu::MainMenuCombo() >> 1) & 1, (::game::states::menus::CStateMainMenu::MainMenuCombo() >> 2) & 1,
            (::game::states::menus::CStateMainMenu::MainMenuCombo() >> 3) & 1);
    for (int pos = 0; pos < CStateMainMenu::MenuPositionCount(); pos++) {
        const MenuEntry *e = &CStateMainMenu::MainMenu(pos, ::game::states::menus::CStateMainMenu::MainMenuCombo());
        const char *text = resources::CTextManager::Current()->GetText(e->textId);
        S4R_Log("  button %2d: command 0x%04X  text 0x%03X  %-7s \"%s\"", pos, e->command, e->textId,
                e->visible ? "shown" : "hidden", text ? text : "");
    }
    if (engine::RunningExeBuild() == engine::ExeBuild::Reference) {
        const char *md2 = resources::CTextManager::Current()->GetText(0xA15);
        const char *md3 = resources::CTextManager::Current()->GetText(TEXT_MISSIONCD3);
        S4R_Log("  (button texts of the other add-ons: MissionCD2 0xA15 \"%s\", MissionCD3 0xEAA \"%s\")", md2 ? md2 : "",
                md3 ? md3 : "");
    }

    /* not in the original: "S4Rebuild" and the commit of this build behind the game's version */
    char version[64];
    wsprintfA(version, " V%d.%02d.%d S4Rebuild %s %s", util::SAppGlobals::VersionMajor(), util::SAppGlobals::VersionMinor(),
              util::SAppGlobals::VersionBuild(), S4R_COMMIT_HASH, S4R_COMMIT_DATE);
    S4R_Log("  S4Rebuild commit %s of %s", S4R_COMMIT_HASH, S4R_COMMIT_TIMESTAMP);
    /* the box of the original only fits the game's version: widen it to the left, its right edge stays (not found when
     * the original GUI engine runs: the text is then cut off) */
    constexpr uint16_t kVersionWidth = 300;
    engine::guiengine::GuiControl *box = engine::guiengine::FindControl(GUI_DIALOG_MAIN, CTRL_VERSION);
    if (box && box->w < kVersionWidth && box->x + box->w >= kVersionWidth) {
        box->x = static_cast<uint16_t>(box->x + box->w - kVersionWidth);
        box->w = kVersionWidth;
    }
    engine::IGuiEngine::Current()->SetText(GUI_DIALOG_MAIN, CTRL_VERSION, version);

    /* "(c) " + copyright text; the original builds it in a std::string */
    char copyright[1024] = "\xA9 ";
    const char *owner = resources::CTextManager::Current()->GetText(0x466);
    if (owner)
        lstrcpynA(copyright + 2, owner, sizeof copyright - 2);
    engine::IGuiEngine::Current()->SetText(GUI_DIALOG_MAIN, CTRL_COPYRIGHT, copyright);

    /* German logo for language 1, international logo otherwise */
    engine::IGuiEngine::Current()->SetImages(GUI_DIALOG_MAIN, CTRL_LOGO, ::config::CConfigManager::Language() == 1 ? 0x82 : 0x83, 0);
}

/*
 * 0x4d6050 - create the GUI engine with the start screens' GUI set; dialog 0 (main screen) opens.
 * CStateBriefing (0x4c22d0) and CStateEndStatistic (0x4c4680) have copies of this function that
 * differ only in the dialog and its procedure; all three use S4R_CreateGuiEngineWith.
 */
bool S4R_CreateGuiEngineWith(void *guiSet, int dialog, GuiDialogProc proc)
{
    if (engine::IGuiEngine::Current())
        return false;
    if (GetGuiInterfaceVersion() != 0x78) {
        util::ShowMessage(util::SAppGlobals::MainWindow(), "Wrong version of GUI engine!", "Error:", MB_ICONWARNING);
        S4R_Trace("Wrong version of GUI engine!");
        return false;
    }

    void *mem = game_new(1); /* IGuiEngine has no data members */
    IGuiEngine *gui = mem ? IGuiEngine_ctor(mem) : NULL;
    engine::IGuiEngine::Current() = gui;
    gui->Init(engine::IGfxEngine::Current(), resources::CGfxManager::Current(), guiSet, dialog, proc, ::config::CConfigManager::Language());

    POINT origin = {0, 0};
    RECT  rc;
    ClientToScreen(util::SAppGlobals::MainWindow(), &origin);
    if (::config::CConfigManager::Fullscreen())
        GetWindowRect(util::SAppGlobals::MainWindow(), &rc);
    else
        GetClientRect(util::SAppGlobals::MainWindow(), &rc);
    engine::IGuiEngine::Current()->Resize(origin.x, origin.y, rc.right, rc.bottom);
    return true;
}

bool CC_CDECL S4R_CreateGuiEngine(void *guiSet)
{
    return S4R_CreateGuiEngineWith(guiSet, GUI_DIALOG_MAIN, S4R_MainScreenDialogProc);
}
