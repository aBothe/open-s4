/**
 * @file CStateAOBriefing.cpp
 * @brief CStateAOBriefing (0x4BCAD0-0x4BE090, vtable 0x5D8250)
 * @details
 *   the Add-On briefing (dialog 7, procedure 0x52FC70; 0x10-byte object): campaigns 0xB..0x10, the texts (SetTexts 0x4BE090), the picture, OK (0x1F56) loads the Add-On map and starts the game, Esc and back (0x1F55) pop the campaign's screen. Checked in game: the Viking mission 1 briefing (same screenshot as the original). The OK path with a real Add-On map and the speech were not run.
 */

/*
 * CStateAOBriefing.cpp - CStateAOBriefing, the briefing of an Add-On campaign mission (dialog 7 of the add-on start
 * screens). Factory 0x4BCAD0, ctor 0x4BCFF0, deleting dtor 0x4BD2F0, dtor 0x4BD310, Run 0x4BDC30, HandleEvent 0x4BD360,
 * Open 0x4BDCA0, SetTexts 0x4BE090, InitTexts 0x52FB70, DialogProc 0x52FC70 (all original addresses). It follows
 * CStateBriefing.cpp (the single player briefing) with the Add-On's dialog, map and speech files and campaign numbers.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/SendCommand.hpp"
#include "game/states/CStateGame_InfoDialog.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "resources/GuiSound.hpp"
#include "game/states/StateFactories.hpp"
#include "addons/CAddOn.hpp"
#include "resources/CTextManager.hpp"
#include "resources/CSoundManager.hpp"
#include "resources/CGfxManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/CTextScroller.hpp"
#include "game/CGameSettings.hpp"
#include "game/CScreenManager.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CGameState.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/campaigns/CStateAOBriefing.hpp"
#include "io/CFileSystem.hpp"
#include "game/GameState.hpp"
#include "game/states/CStateBriefing.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/states/campaigns/CStateAOCampaignMayan.hpp"
#include "game/states/campaigns/CStateAOCampaignRoman.hpp"
#include "game/states/campaigns/CStateAOCampaignTrojan.hpp"
#include "game/states/campaigns/CStateAOCampaignViking.hpp"
#include "game/states/campaigns/CStateAOCampaigns.hpp"
#include "game/states/campaigns/CStateAOCampaignsSettle.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "engine/GuiDialog.hpp"

using engine::CEvn_Event;
using ::game::CGameSettings;
using ::game::CGameStateHandler;
using ::game::CTextScroller;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOBriefing;
using msvc6::MsvcString;
using msvc6::MsvcWString;

#define AOBRIEF_DLG                 engine::GuiDialog::Dialog07    /* the Add-On briefing's dialog (the add-on start screen 7) */
#define AOBRIEF_PROC                ((GuiDialogProc)&CStateAOBriefing::DialogProc) /* 0x52FC70 */
#define AOBRIEF_MAIN_PROC           ((GuiDialogProc)S4R_MainScreenDialogProc) /* the main menu's screens (ShowMainScreen) */
#define AOBRIEF_CAMPAIGN_FIRST      0x0B /* the Add-On campaigns of the briefing: 0xB..0x10 */
#define AOBRIEF_CAMPAIGN_LAST       0x10
#define AOBRIEF_CAMPAIGN_BONUS      0x10 /* no text case in SetTexts (bug of the original kept) */
#define AOBRIEF_CAMPAIGN_COUNT      (AOBRIEF_CAMPAIGN_LAST - AOBRIEF_CAMPAIGN_FIRST + 1)
#define AOBRIEF_TEXT_NOT_FOUND      0x184 /* the error text of a map that is not found (ctor and the OK path) */
#define AOBRIEF_TEXT_LABEL          0x370 /* the label of control 0x0D */
#define AOBRIEF_TEXT_NO_MAP         0x95E /* the message box of a map that is not usable (STATE_MESSAGE) */
#define AOBRIEF_CMD_LEAVE           0x1F55 /* Esc and the back button: back to the campaign screen */
#define AOBRIEF_CMD_OK              0x1F56 /* the OK button: load the map and start the game */
#define AOBRIEF_CTRL_LABEL          0x0D
#define AOBRIEF_CTRL_SUBTITLE       0x0F
#define AOBRIEF_CTRL_TITLE          0x16
#define AOBRIEF_CTRL_PICTURE        0x06 /* the mission picture (hidden at the opening) */
#define AOBRIEF_CTRL_HIDDEN_4       0x04 /* hidden at the opening */
#define AOBRIEF_CTRL_HIDDEN_3       0x03 /* hidden at the opening */
#define AOBRIEF_CTRL_PICTURE_TEXT   0x13 /* the picture's text, set by the picture check box */
#define AOBRIEF_CTRL_PICTURE_CHECK  0x14 /* the picture check box (click, bit 16 of ctrl = the new state) */
#define AOBRIEF_CTRL_FIRST          0x01 /* the click table: control 0x01 + i, see kAoBriefClick */
#define AOBRIEF_CTRL_COUNT          21
#define AOBRIEF_SOUND_CLICK         2
#define AOBRIEF_SOUND_HOVER_ON      1
#define AOBRIEF_SPEECH_VOLUME       100
#define AOBRIEF_SPEECH_FLAGS        0x40
#define AOBRIEF_FILE_FLAGS          0x300010 /* FindFile flags of the Add-On's files (the single player uses 0x300004) */
#define AOBRIEF_GAME_SETTINGS_SIZE  0x4C4    /* CGameSettings */
#define AOBRIEF_IMAGES_PER_CAMPAIGN 12

/* 0x00651694: the Roman Add-On text ids [field][mission]: subtitle, text, picture text, title; 4 missions (fields 0x10 bytes apart) */
static const int kAoBriefRomanTextIds[4][4] = {
    {0x19A, 0x19B, 0x19C, 0x19D},
    {0x1AE, 0x1AF, 0x1B0, 0x1B1},
    {0x1B3, 0x1B4, 0x1B5, 0x1B6},
    {0x1B8, 0x1B9, 0x1BA, 0x1BB},
};
/* 0x006516D4: the Viking Add-On text ids [field][mission]; 4 missions (fields 0x10 bytes apart) */
static const int kAoBriefVikingTextIds[4][4] = {
    {0x26A, 0x26B, 0x26C, 0x26D},
    {0x288, 0x289, 0x28A, 0x28B},
    {0x28D, 0x28E, 0x28F, 0x290},
    {0x292, 0x293, 0x294, 0x295},
};
/* 0x00651714: the Mayan Add-On text ids [field][mission]; 4 missions (fields 0x10 bytes apart) */
static const int kAoBriefMayaTextIds[4][4] = {
    {0x13D, 0x13E, 0x13F, 0x140},
    {0x15B, 0x15C, 0x15D, 0x15E},
    {0x160, 0x161, 0x162, 0x163},
    {0x165, 0x166, 0x167, 0x168},
};
/* 0x00651814: the Settle Add-On text ids [field][mission]; 4 missions (fields 0x10 bytes apart) */
static const int kAoBriefSettleTextIds[4][4] = {
    {0x1BE, 0x1BF, 0x1C0, 0x1C1},
    {0x1D1, 0x1D2, 0x1D3, 0x1D4},
    {0x1D5, 0x1D6, 0x1D7, 0x1D8},
    {0x1D9, 0x1DA, 0x1DB, 0x1DC},
};
/* 0x00651754: the Trojan Add-On text ids [field][mission]; 12 missions (fields 0x30 bytes apart) */
static const int kAoBriefTrojanTextIds[4][12] = {
    {0x1FE, 0x1FF, 0x200, 0x201, 0x202, 0x203, 0x204, 0x205, 0x206, 0x207, 0x208, 0x209},
    {0x246, 0x247, 0x248, 0x249, 0x24A, 0x24B, 0x24C, 0x24D, 0x24E, 0x24F, 0x250, 0x251},
    {0x252, 0x253, 0x254, 0x255, 0x256, 0x257, 0x258, 0x259, 0x25A, 0x25B, 0x25C, 0x25D},
    {0x25E, 0x25F, 0x260, 0x261, 0x262, 0x263, 0x264, 0x265, 0x266, 0x267, 0x268, 0x269},
};
/* the text ids of the Add-On campaigns (index campaign - 0xB): the subtitle, text, picture text and title of mission m
   are base[field][m] (the tables are the original's data). Trojan has 12 missions, the others 4. */
static const int *const kAoBriefTextBase[AOBRIEF_CAMPAIGN_COUNT - 1][4] = {
    {kAoBriefRomanTextIds[0], kAoBriefRomanTextIds[1], kAoBriefRomanTextIds[2], kAoBriefRomanTextIds[3]}, /* Roman */
    {kAoBriefVikingTextIds[0], kAoBriefVikingTextIds[1], kAoBriefVikingTextIds[2], kAoBriefVikingTextIds[3]}, /* Viking */
    {kAoBriefMayaTextIds[0], kAoBriefMayaTextIds[1], kAoBriefMayaTextIds[2], kAoBriefMayaTextIds[3]}, /* Mayan */
    {kAoBriefSettleTextIds[0], kAoBriefSettleTextIds[1], kAoBriefSettleTextIds[2], kAoBriefSettleTextIds[3]}, /* Settle */
    {kAoBriefTrojanTextIds[0], kAoBriefTrojanTextIds[1], kAoBriefTrojanTextIds[2], kAoBriefTrojanTextIds[3]}, /* Trojan */
};
/* 0x005FCD98: the Add-On mission pictures [(campaign - 0xB) * 12 + mission]: 72 = 6 campaigns (0xB..0x10) x 12; the Bonus row is 0 */
static const int kAoBriefImages[72] = {
    0x6A, 0x6B, 0x6C, 0x6D, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x72, 0x73, 0x74, 0x75, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x66, 0x67, 0x68, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x6E, 0x6F, 0x70, 0x71, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};
const int *CStateAOBriefing::Images() { return kAoBriefImages; }

/* the factory of the campaign screen that the back command pushes (index campaign - 0xB); the Bonus campaign
   pushes the Add-On campaigns menu (the original's table at 0x4BDAC4) */
static const GameStateFactory kAoBriefBackFactory[AOBRIEF_CAMPAIGN_COUNT] = {
    &::game::states::addons::CStateAOCampaignRoman::Create, /* CStateAOCampaignRoman */
    &::game::states::addons::CStateAOCampaignViking::Create, /* CStateAOCampaignViking */
    &::game::states::addons::CStateAOCampaignMayan::Create, /* CStateAOCampaignMayan */
    &::game::states::addons::CStateAOCampaignsSettle::Create, /* CStateAOCampaignsSettle */
    &::game::states::addons::CStateAOCampaignTrojan::Create, /* CStateAOCampaignTrojan */
    &::game::states::addons::CStateAOCampaigns::Create, /* the Add-On campaigns menu (CStateAOCampaigns) for the Bonus campaign */
};

/* the click table of dialog 7 (controls 1..21; the original's byte table at 0x52FFBC, the jump table at 0x52FFA4) */
enum { AOBRIEF_ACT_LEAVE, AOBRIEF_ACT_OK, AOBRIEF_ACT_DOWN, AOBRIEF_ACT_PICTURE, AOBRIEF_ACT_UP, AOBRIEF_ACT_NONE };
static const uint8_t kAoBriefClick[AOBRIEF_CTRL_COUNT] = {
    AOBRIEF_ACT_LEAVE,                                          /* 0x01 */
    AOBRIEF_ACT_OK,                                             /* 0x02 */
    AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE,                         /* 0x03, 0x04 */
    AOBRIEF_ACT_DOWN,                                           /* 0x05: scroll down */
    AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, /* 0x06..0x0A */
    AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, /* 0x0B..0x0F */
    AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE, AOBRIEF_ACT_NONE,                   /* 0x10..0x13 */
    AOBRIEF_ACT_PICTURE,                                        /* 0x14: the picture check box */
    AOBRIEF_ACT_UP,                                             /* 0x15: scroll up */
};

/* the campaign is in the Add-On range (0xB..0x10) */
static bool InAddOnRange(int campaign) { return (unsigned)(campaign - AOBRIEF_CAMPAIGN_FIRST) < (unsigned)AOBRIEF_CAMPAIGN_COUNT; }

/* the start of a map file (the OK button, as 0x4BD454..): the map file of the mission is found and loaded (LoadMap with the
   campaign as its mode), the campaign flags are checked, then the network game is set up and the game state is pushed.
   The errors show the error dialog over the main menu's screens (not the single player's ShowError). */
static void AOBriefingStartMap(int campaign, int mission)
{
    char path[256];
    crt_snprintf(path, 0xFF, CStateAOBriefing::MapFormat()[campaign - AOBRIEF_CAMPAIGN_FIRST].CStr(), mission + 1);
    resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1);
    void *mem      = game_new(AOBRIEF_GAME_SETTINGS_SIZE);
    ::game::CGameSettings::Current() = mem ? new (mem) CGameSettings : NULL;

    MsvcString file;
    file.InitEmpty();
    bool loaded = false;
    if (::io::CFileSystem::Current()->FindFile(&file, path, AOBRIEF_FILE_FLAGS)) {
        MsvcString arg; /* by value: the callee destroys it */
        arg.InitCopy(file);
        loaded = ::game::CGameSettings::Current()->LoadMap(arg, 1, 0, 0, 1, 0, ::game::CGameSettings::ChosenAILevel(), campaign, 0, 0);
    }
    if (!loaded) {
        const char *text = resources::CTextManager::Current()->GetText(AOBRIEF_TEXT_NOT_FOUND);
        (::game::SErrorDialogText::Text())->Assign(text, (unsigned)strlen(text));
        engine::IGuiEngine::Current()->CloseDialog(AOBRIEF_DLG);
        ::addons::CAddOn::Current()->ShowMainScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)AOBRIEF_MAIN_PROC);
        engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
        BBSupportTracePrintF(3, "Add On Map '%s' not found!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return;
    }

    ::game::CGameSettings *gs = ::game::CGameSettings::Current();
    if (!gs->m_campaignMap || gs->m_editorMap == 1) {
        /* bug of the original kept: an English text in the dialog, not one of the text table */
        const char *text = "Error reading Campaign Map File!";
        (::game::SErrorDialogText::Text())->Assign(text, (unsigned)strlen(text));
        engine::IGuiEngine::Current()->CloseDialog(AOBRIEF_DLG);
        ::addons::CAddOn::Current()->ShowMainScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)AOBRIEF_MAIN_PROC);
        engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
        BBSupportTracePrintF(3, "Campaign Map '%s' not Campaign and/or Release Map!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return;
    }

    engine::IGuiEngine::Current()->EnableEventInput(false);
    NewNetGame();
    gs                                = ::game::CGameSettings::Current();
    gs->m_sessionPlayerCount               = gs->m_playerCount;
    ::game::net::CNetGame *net                         = ::game::net::CNetGame::Current();
    ::game::CGameSettings::Current()->m_address[0] = net->usesNetwork ? S4R_CGameHost_LocalAddress(static_cast<::game::net::CGameHost *>(net->host)) : 0x0100007F;

    MsvcWString name;
    ::config::CConfigManager::CopyPlayerName(&name);
    ::game::CGameSettings::Current()->m_playerName[0].Assign(name);
    name.Free();

    ::game::CGameSettings::Current()->m_campaign = campaign;
    ::game::CGameSettings::Current()->m_mission = mission;
    ::game::CGameSettings::Current()->m_gameMode = 3;
    for (int i = 0; i < ::game::CGameSettings::Current()->m_playerCount; i++)
        ::game::CGameSettings::Current()->m_1a0[i] = 0;
    S4R_CNetGame_Start(::game::net::CNetGame::Current(), 1, 1, ::game::CGameSettings::Current()->m_playerCount, NULL);
    CGameStateHandler::PushStateInlined(STATE_GAME, 0);
    ::game::CGameStateHandler::StateListChanged() = 1;
    file.Free();
}

namespace game::states::addons {

/* 0x4BCAD0: the state factory (cdecl, one parameter) */
CGameState *CC_CDECL CStateAOBriefing::Create(int param) { return new CStateAOBriefing(param); }

/* 0x4BCFF0: the Add-On's dialog 7 is shown (through the add-on object), the texts of the mission are set (the campaign
   texts, or the texts of the game settings for a map chosen elsewhere), the dialog is opened, the speech of the mission
   plays (or the error dialog shows when its file is missing). The game's vtable 0x5D8250 replaces the compiled one. */
CStateAOBriefing::CStateAOBriefing(int param)
{
    resources::CSoundManager::Current()->StopMusic();
    SetGuiModeIfNeeded();
    ::addons::CAddOn::Current()->ShowStartScreen(AOBRIEF_DLG, (int)(uintptr_t)AOBRIEF_PROC);
    m_previewShown = 0;
    m_campaign     = param & 0xFFFF;
    m_mission      = (param >> 16) & 0xFFFF;
    ::game::states::campaigns::CStateBriefing::IsCampaign()   = InAddOnRange(m_campaign) ? 1 : 0;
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
    if (m_campaign == 0)
        return;
    /* the spoken briefing of the mission (speech file of campaign - 0xB, the mission number starts at 1) */
    char path[256];
    crt_snprintf(path, 0xFF, CStateAOBriefing::SpeechFormat()[m_campaign - AOBRIEF_CAMPAIGN_FIRST].CStr(), m_mission + 1);
    MsvcString file;
    file.InitEmpty();
    if (!::io::CFileSystem::Current()->FindFile(&file, path, AOBRIEF_FILE_FLAGS)) {
        /* bug of the original kept: the error closes dialog 0xA (the single player briefing's dialog), not dialog 7 */
        ShowError(DLG_BRIEFING, resources::CTextManager::Current()->GetText(AOBRIEF_TEXT_NOT_FOUND));
    } else {
        resources::CSoundManager::Current()->PlaySpeech(file.CStr(), AOBRIEF_SPEECH_VOLUME, AOBRIEF_SPEECH_FLAGS);
    }
    file.Free();
}

/* 0x4BD310 (the body of the destructor; the deleting one is 0x4BD2F0): the dialog 7 is closed */
CStateAOBriefing::~CStateAOBriefing() { engine::IGuiEngine::Current()->CloseDialog(AOBRIEF_DLG); }

/* 0x4BDCA0: the start screens' GUI set is made once, then dialog 7 is opened with the procedure. The original's copy
   of S4R_OpenStartScreensWith (0x4D59C0) has the same logic (similarity 0.89); the shared body is used. */
void CStateAOBriefing::Open() { S4R_OpenStartScreensWith(AOBRIEF_DLG, AOBRIEF_PROC); }

/* 0x4BDC30: the frame, at most every 30 ms (the flag and the time are the Add-On briefing's own) */
bool CStateAOBriefing::Run()
{
    RenderMenu(CStateAOBriefing::RenderInit(), CStateAOBriefing::LastRender());
    return true;
}

/* 0x4BE090: the four texts of an Add-On campaign mission. The campaign and mission are stored for the dialog; the
   campaigns 0xB..0x10 set the picture flag. bug of the original kept: the Bonus campaign (0x10) has no text case, so its
   texts are not set (the strings of the previous briefing stay). */
void CC_CDECL CStateAOBriefing::SetTexts(int campaign, int mission)
{
    if (InAddOnRange(campaign))
        ::game::states::campaigns::CStateBriefing::IsCampaign() = 1;
    ::game::states::campaigns::CStateBriefing::Mission()  = mission;
    ::game::states::campaigns::CStateBriefing::Campaign() = campaign;
    if (!InAddOnRange(campaign) || campaign == AOBRIEF_CAMPAIGN_BONUS)
        return;
    int k = campaign - AOBRIEF_CAMPAIGN_FIRST;
    resources::CTextManager *texts = resources::CTextManager::Current();
    ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(texts->GetText(kAoBriefTextBase[k][0][mission]));
    ::game::states::campaigns::CStateBriefing::BodyText().Assign(texts->GetText(kAoBriefTextBase[k][1][mission]));
    ::game::states::campaigns::CStateBriefing::PictureText().Assign(texts->GetText(kAoBriefTextBase[k][2][mission]));
    ::game::states::campaigns::CStateBriefing::TitleText().Assign(texts->GetText(kAoBriefTextBase[k][3][mission]));
}

/* 0x52FB70: the dialog's open handler: the scroll text, then (with a text manager) the label, the title, the subtitle,
   the picture (hidden, or the mission's picture for the campaigns 0xB..0x10) and the empty picture text */
void CC_CDECL CStateAOBriefing::InitTexts()
{
    engine::IGuiEngine *gui = engine::IGuiEngine::Current();
    gui->SetControlVisibility(AOBRIEF_DLG, AOBRIEF_CTRL_HIDDEN_3, false);
    CStateAOBriefing::Scroller().SetText(::game::states::campaigns::CStateBriefing::BodyText().CStr());
    resources::CTextManager *texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    gui->SetText(AOBRIEF_DLG, AOBRIEF_CTRL_LABEL, texts->GetText(AOBRIEF_TEXT_LABEL));
    gui->SetText(AOBRIEF_DLG, AOBRIEF_CTRL_TITLE, ::game::states::campaigns::CStateBriefing::TitleText().CStr());
    gui->SetText(AOBRIEF_DLG, AOBRIEF_CTRL_SUBTITLE, ::game::states::campaigns::CStateBriefing::SubtitleText().CStr());
    gui->SetControlVisibility(AOBRIEF_DLG, AOBRIEF_CTRL_HIDDEN_4, false);
    gui->SetControlVisibility(AOBRIEF_DLG, AOBRIEF_CTRL_PICTURE, false);
    if (::game::states::campaigns::CStateBriefing::Campaign() >= AOBRIEF_CAMPAIGN_FIRST)
        gui->SetImages(AOBRIEF_DLG, AOBRIEF_CTRL_PICTURE,
                       CStateAOBriefing::Images()[AOBRIEF_IMAGES_PER_CAMPAIGN * (::game::states::campaigns::CStateBriefing::Campaign() - AOBRIEF_CAMPAIGN_FIRST) + ::game::states::campaigns::CStateBriefing::Mission()], 0);
    gui->SetText(AOBRIEF_DLG, AOBRIEF_CTRL_PICTURE_TEXT, engine::IGuiEngine::EmptyText());
}

/* 0x52FC70: dialog 7 of the Add-On briefing (no event engine: false). Open: InitTexts. Hover: the sound by bit 16 of
   param. Click: the table kAoBriefClick (the leave and OK commands, the scroll buttons, the picture box). Wheel: the
   scroll. Tooltips (8, 9): the text of param (-1 = the empty text). Other events are handled (true). */
bool CC_CDECL CStateAOBriefing::DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        InitTexts();
        break;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(param & 0x10000 ? AOBRIEF_SOUND_HOVER_ON : 0);
        break;
    case GUI_EVENT_CLICK: {
        unsigned index = (unsigned)(ctrl & 0xFFFF) - AOBRIEF_CTRL_FIRST;
        if (index >= (unsigned)AOBRIEF_CTRL_COUNT)
            break;
        switch (kAoBriefClick[index]) {
        case AOBRIEF_ACT_LEAVE:
            S4R_GuiSound(AOBRIEF_SOUND_CLICK);
            S4R_SendCommand(AOBRIEF_CMD_LEAVE);
            break;
        case AOBRIEF_ACT_OK:
            S4R_GuiSound(AOBRIEF_SOUND_CLICK);
            S4R_SendCommand(AOBRIEF_CMD_OK);
            break;
        case AOBRIEF_ACT_DOWN:
            CStateAOBriefing::Scroller().Down();
            break;
        case AOBRIEF_ACT_UP:
            CStateAOBriefing::Scroller().Up();
            break;
        case AOBRIEF_ACT_PICTURE: {
            /* the picture check box: its text and the picture are shown with the new check state (bit 16 of ctrl) */
            engine::IGuiEngine *gui = engine::IGuiEngine::Current();
            if (ctrl & 0x10000) {
                gui->SetText(AOBRIEF_DLG, AOBRIEF_CTRL_PICTURE_TEXT, ::game::states::campaigns::CStateBriefing::PictureText().CStr());
                gui->SetControlVisibility(AOBRIEF_DLG, AOBRIEF_CTRL_PICTURE, true);
            } else {
                gui->SetText(AOBRIEF_DLG, AOBRIEF_CTRL_PICTURE_TEXT, engine::IGuiEngine::EmptyText());
                gui->SetControlVisibility(AOBRIEF_DLG, AOBRIEF_CTRL_PICTURE, false);
            }
            break;
        }
        default:
            break;
        }
        break;
    }
    case GUI_EVENT_TOOLTIP:
        SetTooltip(param);
        break;
    case GUI_EVENT_TOOLTIP_EXT:
        SetTooltipExt(param);
        break;
    case GUI_EVENT_WHEEL: {
        short delta = (short)((unsigned)ctrl >> 16);
        if (delta > 0)
            CStateAOBriefing::Scroller().Up();
        else if (delta < 0)
            CStateAOBriefing::Scroller().Down();
        break;
    }
    default:
        break;
    }
    return true;
}

/* 0x4BD360: Esc sends the leave command; 0x1F55 pops back to the campaign's screen; 0x1F56 (OK) starts the map (the
   gfx file, the map checks, the network game); 0x72 (the error dialog closed) shows dialog 7 again; 0x78 (the dialog's
   GUI closed) clears the preview flag. */
bool CStateAOBriefing::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(AOBRIEF_CMD_LEAVE);
        return true;
    case CMD_CLOSE_ERROR: /* 0x72 */
        engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR);
        ::addons::CAddOn::Current()->ShowStartScreen(AOBRIEF_DLG, (int)(uintptr_t)AOBRIEF_PROC);
        Open();
        return true;
    case CMD_BRIEFING_GUI_CLOSED: /* 0x78 */
        m_previewShown = 0;
        return true;
    case AOBRIEF_CMD_LEAVE: { /* 0x1F55 */
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->StopSounds();
        DeleteGameSettings();
        unsigned k = (unsigned)(m_campaign - AOBRIEF_CAMPAIGN_FIRST);
        if (k < (unsigned)AOBRIEF_CAMPAIGN_COUNT) {
            CGameStateHandler::PushState(kAoBriefBackFactory[k], 0);
            ::game::CGameStateHandler::StateListChanged() = 1;
        }
        return true;
    }
    case AOBRIEF_CMD_OK: { /* 0x1F56 */
        ::game::CScreenManager::Reset();
        /* the original stops the sounds here (0x4F4470: the speech of the briefing keeps playing without it), not the music */
        resources::CSoundManager::Current()->StopSounds();
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
        resources::CGfxManager::Current()->DisableGfxFile(1);
        if (!::game::states::campaigns::CStateBriefing::CopyGfx35To1()) {
            engine::IGuiEngine::Current()->CloseDialog(AOBRIEF_DLG);
            ::addons::CAddOn::Current()->ShowMainScreen(DLG_ERROR, (int)(uintptr_t)MainScreenErrorDialogProc);
            CGameStateHandler::PushState(&::game::states::menus::CStateMessageBox::Create, AOBRIEF_TEXT_NO_MAP);
            ::game::CGameStateHandler::StateListChanged() = 1;
            return true;
        }
        AOBriefingStartMap(m_campaign, m_mission);
        return true;
    }
    default:
        return false;
    }
}

}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateAOBriefing_Run(CStateAOBriefing *self) { return self->CStateAOBriefing::Run(); }
bool CC_THISCALL S4R_CStateAOBriefing_HandleEvent(CStateAOBriefing *self, const CEvn_Event *ev) { return self->CStateAOBriefing::HandleEvent(ev); }
CStateAOBriefing *CC_THISCALL S4R_CStateAOBriefing_ctor(CStateAOBriefing *self, int param) { return new (self) CStateAOBriefing(param); }
CStateAOBriefing *CC_THISCALL S4R_CStateAOBriefing_DeletingDtor(CStateAOBriefing *self, int flags)
{
    self->CStateAOBriefing::~CStateAOBriefing();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateAOBriefing_dtor(CStateAOBriefing *self) { self->CStateAOBriefing::~CStateAOBriefing(); }
void CC_THISCALL S4R_CStateAOBriefing_Open(CStateAOBriefing *self) { self->CStateAOBriefing::Open(); }
void CC_CDECL S4R_CStateAOBriefing_SetTexts(int campaign, int mission) { CStateAOBriefing::SetTexts(campaign, mission); }
void CC_CDECL S4R_CStateAOBriefing_InitTexts() { CStateAOBriefing::InitTexts(); }

/* 0x4BCB40 and 0x4BCDA0 (cdecl, no arguments; ret 0): the six map file and speech file formats of the Add-On campaigns, each a
   static std::string (index campaign - 0xB). The allocator byte of each string is a stack byte in the original, not read. */
static void InitFormats(MsvcString *formats, const char *const (&texts)[6])
{
    for (int i = 0; i < 6; i++) {
        formats[i].InitEmpty();
        formats[i].Assign(texts[i]);
    }
}

void CC_CDECL CStateAOBriefing::InitMapFormats()
{
    static const char *const kTexts[6] = {
        "Map\\Campaign\\ao_roman%01i.map",
        "Map\\Campaign\\ao_viking%01i.map",
        "Map\\Campaign\\ao_maya%01i.map",
        "Map\\Campaign\\ao_settle%01i.map",
        "Map\\Campaign\\ao_trojan%02i.map",
        "Map\\Campaign\\ao_bonus.map",
    };
    InitFormats(MapFormat(), kTexts);
}

void CC_CDECL CStateAOBriefing::InitSpeechFormats()
{
    static const char *const kTexts[6] = {
        "Snd\\Campaign\\ao_roman%01i.mp3",
        "Snd\\Campaign\\ao_viking%01i.mp3",
        "Snd\\Campaign\\ao_maya%01i.mp3",
        "Snd\\Campaign\\ao_settle%01i.mp3",
        "Snd\\Campaign\\ao_trojan%02i.mp3",
        "Snd\\Campaign\\ao_bonus.mp3",
    };
    InitFormats(SpeechFormat(), kTexts);
}
