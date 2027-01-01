/**
 * @file CStateMD2Briefing.cpp
 * @brief CStateMD2Briefing (factory 0x4D6210, ctor 0x4D6400, dtors 0x4D67B0/0x4D67D0, Run 0x4D7010, HandleEvent 0x4D6820, Open 0x4D7080, SetTexts 0x4D71F0, InitDialog 0x543CA0, dialog 0x543DB0; vtable 0x5D99F4)
 * @details
 *   the briefing of a Mission CD 2 mission (campaigns 0x11..0x14): texts, picture, OK (0x2331) loads the map and starts the game, back (0x2330) returns to the campaigns menu. Not run in the game (not reachable without the add-on's files).
 */

/*
 * CStateMD2Briefing.cpp - CStateMD2Briefing, the briefing of a Mission CD 2 campaign mission (dialog 1 of the Mission CD 2's
 * screens, procedure 0x543DB0). OK (0x2331) loads the mission map and starts the game; Esc and the back button (0x2330) return
 * to the campaigns screen (CStateMD2Campaigns). Same flow as CStateMDBriefing with the Mission CD 2 constants.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/SendCommand.hpp"
#include "game/states/CStateGame_InfoDialog.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "resources/GuiSound.hpp"
#include "game/states/StateFactories.hpp"
#include "resources/CTextManager.hpp"
#include "resources/CSoundManager.hpp"
#include "resources/CGfxManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "addons/CMissionCD2.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/CTextScroller.hpp"
#include "game/CGameSettings.hpp"
#include "game/CScreenManager.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CGameState.hpp"
#include "game/StateList.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/campaigns/CStateMD2Briefing.hpp"
#include "game/states/campaigns/CStateMD2Campaigns.hpp"
#include "io/CFileSystem.hpp"
#include "game/states/CStateBriefing.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "engine/GuiDialog.hpp"

using engine::CEvn_Event;
using ::game::CGameSettings;
using ::game::CGameStateHandler;
using ::game::CTextScroller;
using ::game::states::CGameState;
using ::game::states::addons::CStateMD2Briefing;
using msvc6::MsvcString;
using msvc6::MsvcWString;

#define MD2B_DLG                 engine::GuiDialog::Dialog01        /* the Mission CD 2's screen of the briefing */
#define MD2B_PROC                ((GuiDialogProc)&CStateMD2Briefing::DialogProc) /* 0x543DB0 */
#define MD2B_MAIN_SCREEN_PROC    S4R_MainScreenDialogProc /* 0x540420: the main menu's screens (ShowMainScreen) */
#define MD2B_CAMPAIGNS_FACTORY   (&::game::states::addons::CStateMD2Campaigns::Create) /* 0x4D77F0 */
#define MD2B_CMD_BACK            0x2330   /* back to the campaign screen (Esc sends it too) */
#define MD2B_CMD_OK              0x2331   /* start the mission map */
#define MD2B_LABEL_TEXT_ID       0x370    /* the text of the label 0x70A */
#define MD2B_ERROR_TEXT_ID       0xAAB    /* the error text when the map is not found (the Mission CD's is 0xCDB) */
#define MD2B_TEXT_CTRL_LABEL     0x70A
#define MD2B_TEXT_CTRL_PICTURE   0x70E    /* the picture text, shown with the check box */
#define MD2B_TEXT_CTRL_TITLE     0x70F
#define MD2B_TEXT_CTRL_SUBTITLE  0x710
#define MD2B_CTRL_BACK           0x70B    /* button ids of dialog 1 */
#define MD2B_CTRL_OK             0x70C
#define MD2B_CTRL_SCROLL_UP      0x711
#define MD2B_CTRL_SCROLL_DOWN    0x712
#define MD2B_CTRL_HIDDEN         0x713    /* hidden on open */
#define MD2B_CTRL_PICTURE_CHECK  0x714
#define MD2B_CTRL_IMAGE          0x715    /* the mission picture (0 = hidden) */
#define MD2B_CTRL_IMAGE_HIDDEN   0x716
#define MD2B_FILE_FLAGS          0x300040 /* FindFile flags of the Mission CD 2 map (the Mission CD uses 0x300008) */
#define MD2B_CAMPAIGN_FIRST      0x11     /* campaigns 0x11..0x14 */
#define MD2B_CAMPAIGN_LAST       0x14
#define MD2B_CAMPAIGN_MISSIONS   5        /* missions per campaign (the text and image tables) */
#define MD2B_CAMPAIGN_FORMATS    4
#define MD2B_MAP_FORMAT_LENGTH   0x10     /* each map format is a std::string of 0x10 bytes at 0x7B8770 */

/* 0x00652E54: the Mission CD 2 text ids of campaign 0x11 [field][mission]: subtitle, text, picture text, title; 5 missions (fields 0x14 bytes apart) */
static const int kMd2FirstCampaignTextIds[4][5] = {
    {0xAAC, 0xAAD, 0xAAE, 0xAAF, 0xAB0},
    {0xACE, 0xACF, 0xAD0, 0xAD1, 0xAD2},
    {0xAD3, 0xAD4, 0xAD5, 0xAD6, 0xAD7},
    {0xAD8, 0xAD9, 0xADA, 0xADB, 0xADC},
};
/* 0x00652EA4: the Mission CD 2 text ids of campaign 0x12 [field][mission]; 5 missions */
static const int kMd2SecondCampaignTextIds[4][5] = {
    {0xB29, 0xB2A, 0xB2B, 0xB2C, 0xB2D},
    {0xB4E, 0xB4F, 0xB50, 0xB51, 0xB52},
    {0xB53, 0xB54, 0xB55, 0xB56, 0xB57},
    {0xB58, 0xB59, 0xB5A, 0xB5B, 0xB5C},
};
/* 0x00652EF4: the Mission CD 2 text ids of campaign 0x13 [field][mission]; 5 missions */
static const int kMd2ThirdCampaignTextIds[4][5] = {
    {0xA72, 0xA73, 0xA74, 0xA75, 0xA76},
    {0xA93, 0xA94, 0xA95, 0xA96, 0xA97},
    {0xA98, 0xA99, 0xA9A, 0xA9B, 0xA9C},
    {0xA9D, 0xA9E, 0xA9F, 0xAA0, 0xAA1},
};
/* 0x00652F44: the Mission CD 2 text ids of campaign 0x14 [field][mission]; 5 missions */
static const int kMd2FourthCampaignTextIds[4][5] = {
    {0xAFC, 0xAFD, 0xAFE, 0xAFF, 0xB00},
    {0xB1A, 0xB1B, 0xB1C, 0xB1D, 0xB1E},
    {0xB1F, 0xB20, 0xB21, 0xB22, 0xB23},
    {0xB24, 0xB25, 0xB26, 0xB27, 0xB28},
};
/* the text ids of the Mission CD 2 campaigns: for each campaign four fields in this order: subtitle, text, picture text,
   title; field f of mission m is base[f][m] (5 missions per campaign). */
static const int *const kMd2TextBase[MD2B_CAMPAIGN_FORMATS][4] = {
    {kMd2FirstCampaignTextIds[0], kMd2FirstCampaignTextIds[1], kMd2FirstCampaignTextIds[2], kMd2FirstCampaignTextIds[3]},
    {kMd2SecondCampaignTextIds[0], kMd2SecondCampaignTextIds[1], kMd2SecondCampaignTextIds[2], kMd2SecondCampaignTextIds[3]},
    {kMd2ThirdCampaignTextIds[0], kMd2ThirdCampaignTextIds[1], kMd2ThirdCampaignTextIds[2], kMd2ThirdCampaignTextIds[3]},
    {kMd2FourthCampaignTextIds[0], kMd2FourthCampaignTextIds[1], kMd2FourthCampaignTextIds[2], kMd2FourthCampaignTextIds[3]},
};
/* 0x005FF09C: the Mission CD 2 briefing pictures [5 * (campaign - 0x11) + mission]: 20 = 4 campaigns x 5 */
static const int kMd2BriefingImages[20] = {
    0x58, 0x59, 0x5A, 0x5B, 0x5C,
    0x5D, 0x5E, 0x5F, 0x60, 0x61,
    0x53, 0x54, 0x55, 0x56, 0x57,
    0x4D, 0x4E, 0x4F, 0x50, 0x51,
};
const int *CStateMD2Briefing::BriefingImages() { return kMd2BriefingImages; }

/* 0x4D6210: the state factory (cdecl, one parameter) */
CGameState *CC_CDECL CStateMD2Briefing::Create(int param) { return new CStateMD2Briefing(param); }

/* 0x4D6400: the Mission CD 2's dialog 1 is opened with the briefing procedure, then the texts of the mission are set: the
   campaigns 0x11..0x14 use their map texts, other values the texts of the game settings */
CStateMD2Briefing::CStateMD2Briefing(int param)
{
    resources::CSoundManager::Current()->StopMusic();
    SetGuiModeIfNeeded();
    ::addons::CMissionCD2::Current()->ShowStartScreen(engine::GuiDialog::Dialog01, (int)(uintptr_t)MD2B_PROC);
    m_previewShown = 0;
    m_campaign     = param & 0xFFFF;
    m_mission      = (param >> 16) & 0xFFFF;
    bool inRange   = m_campaign >= MD2B_CAMPAIGN_FIRST && m_campaign <= MD2B_CAMPAIGN_LAST;
    ::game::states::campaigns::CStateBriefing::IsCampaign()   = inRange ? 1 : 0;
    ::game::states::campaigns::CStateBriefing::PictureShown() = 0;
    if (inRange) {
        SetTexts(m_campaign, m_mission);
    } else {
        /* a briefing without a Mission CD 2 campaign: the texts come from the game settings */
        ::game::states::campaigns::CStateBriefing::BodyText().Assign(::game::CGameSettings::Current()->m_briefingText);
        ::game::states::campaigns::CStateBriefing::PictureText().Assign(::game::CGameSettings::Current()->m_tipsText);
        ::game::states::campaigns::CStateBriefing::TitleText().Assign(::game::CGameSettings::Current()->m_title);
        ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(::game::CGameSettings::Current()->m_subtitle);
    }
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
}

/* 0x4D67D0: the dialog 1 is closed (the vtable is set back to the base state 0x5D816C by the compiler) */
CStateMD2Briefing::~CStateMD2Briefing() { engine::IGuiEngine::Current()->CloseDialog(MD2B_DLG); }

/* 0x4D7080: the dialog 1 with the briefing procedure */
void CStateMD2Briefing::Open() { engine::IGuiEngine::Current()->OpenDialog(MD2B_DLG, MD2B_PROC); }

/* 0x4D7010: the menu frame (at most every 30 ms) */
bool CStateMD2Briefing::Run()
{
    RenderMenu(CStateMD2Briefing::RenderInit(), CStateMD2Briefing::LastRender());
    return true;
}

/* 0x4D71F0: the texts of a Mission CD 2 campaign mission. The campaign and mission are stored; the campaigns 0x11..0x14 set
   the flag that the picture and the campaign of the briefing use. Out of range values store only the numbers. */
void CC_CDECL CStateMD2Briefing::SetTexts(int campaign, int mission)
{
    if (campaign >= MD2B_CAMPAIGN_FIRST && campaign <= MD2B_CAMPAIGN_LAST)
        ::game::states::campaigns::CStateBriefing::IsCampaign() = 1;
    ::game::states::campaigns::CStateBriefing::Campaign() = campaign;
    ::game::states::campaigns::CStateBriefing::Mission()  = mission;
    if (campaign < MD2B_CAMPAIGN_FIRST || campaign > MD2B_CAMPAIGN_LAST)
        return;
    const int k = campaign - MD2B_CAMPAIGN_FIRST;
    resources::CTextManager *texts = resources::CTextManager::Current();
    /* the four fields: subtitle (0x7B43FC), text (0x7B43EC), picture text (0x7B440C), title (0x7B43DC) */
    ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(texts->GetText(kMd2TextBase[k][0][mission]));
    ::game::states::campaigns::CStateBriefing::BodyText().Assign(texts->GetText(kMd2TextBase[k][1][mission]));
    ::game::states::campaigns::CStateBriefing::PictureText().Assign(texts->GetText(kMd2TextBase[k][2][mission]));
    ::game::states::campaigns::CStateBriefing::TitleText().Assign(texts->GetText(kMd2TextBase[k][3][mission]));
}

/* 0x4D71F0 is above; the procedure's open handler is 0x543CA0 (InitDialog): the label, the title, the subtitle and the mission
   picture of the briefing. The scroller (0xA161C8) gets the text. */
void CC_CDECL CStateMD2Briefing::InitDialog()
{
    engine::IGuiEngine::Current()->SetControlVisibility(MD2B_DLG, MD2B_CTRL_HIDDEN, false);
    CStateMD2Briefing::Scroller().SetText(::game::states::campaigns::CStateBriefing::BodyText().CStr());
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(MD2B_DLG, MD2B_TEXT_CTRL_LABEL, resources::CTextManager::Current()->GetText(MD2B_LABEL_TEXT_ID));
    engine::IGuiEngine::Current()->SetText(MD2B_DLG, MD2B_TEXT_CTRL_TITLE, ::game::states::campaigns::CStateBriefing::TitleText().CStr());
    engine::IGuiEngine::Current()->SetText(MD2B_DLG, MD2B_TEXT_CTRL_SUBTITLE, ::game::states::campaigns::CStateBriefing::SubtitleText().CStr());
    engine::IGuiEngine::Current()->SetControlVisibility(MD2B_DLG, MD2B_CTRL_IMAGE, false);
    engine::IGuiEngine::Current()->SetControlVisibility(MD2B_DLG, MD2B_CTRL_IMAGE_HIDDEN, false);
    int image = CStateMD2Briefing::BriefingImages()[MD2B_CAMPAIGN_MISSIONS * (::game::states::campaigns::CStateBriefing::Campaign() - MD2B_CAMPAIGN_FIRST) + ::game::states::campaigns::CStateBriefing::Mission()];
    engine::IGuiEngine::Current()->SetImages(MD2B_DLG, MD2B_CTRL_IMAGE, image, 0);
    engine::IGuiEngine::Current()->SetText(MD2B_DLG, MD2B_TEXT_CTRL_PICTURE, engine::IGuiEngine::EmptyText());
}

/* the error of the Mission CD 2: the text goes to the error text (::game::SErrorDialogText::Text()), the dialog 1 closes, the Mission CD 2's
   main screen opens, then the error dialog (0x14) over it */
static void ShowMissionCd2Error(const char *text)
{
    (::game::SErrorDialogText::Text())->Assign(text, (unsigned)strlen(text));
    engine::IGuiEngine::Current()->CloseDialog(MD2B_DLG);
    ::addons::CMissionCD2::Current()->ShowMainScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)MD2B_MAIN_SCREEN_PROC);
    engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}

/* the map file format of a campaign (the original's table at 0x7B8770, index campaign - 0x11) */
static const char *Md2MapFormat(int campaign)
{
    return CStateMD2Briefing::MapFormat()[campaign - MD2B_CAMPAIGN_FIRST].CStr();
}

/* 0x2331 (OK) after the screen manager reset and the sound stop: the mission map is loaded and the game starts. This is the
   sibling's StartMissionMap with the Mission CD 2 constants (file flags 0x300040, the error text 0xAAB, its own trace text
   and the CMissionCD2 screens) */
static void StartMissionMap2(int campaign, int mission)
{
    resources::CGfxManager::Current()->DisableGfxFile(1);
    if (!::game::states::campaigns::CStateBriefing::CopyGfx35To1()) {
        engine::IGuiEngine::Current()->CloseDialog(MD2B_DLG);
        ::addons::CMissionCD2::Current()->ShowMainScreen(DLG_ERROR, (int)(uintptr_t)MainScreenErrorDialogProc);
        CGameStateHandler::PushState(&::game::states::menus::CStateMessageBox::Create, 0x95E);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return;
    }
    resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1);
    void *mem      = game_new(0x4C4);
    ::game::CGameSettings::Current() = mem ? new (mem) CGameSettings : NULL;

    char path[256];
    crt_snprintf(path, 0xFF, Md2MapFormat(campaign), mission + 1);
    MsvcString file;
    file.InitEmpty();
    bool loaded = false;
    if (::io::CFileSystem::Current()->FindFile(&file, path, MD2B_FILE_FLAGS)) {
        MsvcString arg; /* by value: the callee destroys it */
        arg.InitCopy(file);
        loaded = ::game::CGameSettings::Current()->LoadMap(arg, 1, 0, 0, 1, 0, ::game::CGameSettings::ChosenAILevel(), campaign, 0, 0);
    }
    if (!loaded) {
        /* bug of the original kept: the trace says "not found" also when the map was found but did not load */
        ShowMissionCd2Error(resources::CTextManager::Current()->GetText(MD2B_ERROR_TEXT_ID));
        BBSupportTracePrintF(3, "MissionCD2 Map '%s' not found!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return;
    }

    ::game::CGameSettings *gs = ::game::CGameSettings::Current();
    if (!gs->m_campaignMap || gs->m_editorMap == 1) {
        /* bug of the original kept: the English text of the error, not one of the text table */
        ShowMissionCd2Error("Error reading Campaign Map File!");
        BBSupportTracePrintF(3, "Campaign Map '%s' not Campaign and/or Release Map!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return;
    }

    engine::IGuiEngine::Current()->EnableEventInput(false);
    NewNetGame();
    gs = ::game::CGameSettings::Current();
    gs->m_sessionPlayerCount = gs->m_playerCount;
    ::game::net::CNetGame *net           = ::game::net::CNetGame::Current();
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

/* 0x543DB0: the dialog 1 procedure of the Mission CD 2 briefing. Open (0): InitDialog. Hover (1): the sound by bit 16. Wheel (10):
   the scroller. Click (3): the sound 2 for back (0x2330) and OK (0x2331); the scroll buttons; the picture check box (0x714).
   Tooltips (8, 9): the text of param or the empty text for -1. Handled events return true. */
bool CC_CDECL CStateMD2Briefing::DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        InitDialog();
        break;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(param & 0x10000 ? 1 : 0);
        break;
    case GUI_EVENT_TOOLTIP: {
        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        if (param == -1)
            gui->SetTooltip(engine::IGuiEngine::EmptyText());
        else
            gui->SetTooltip(resources::CTextManager::Current()->GetText(param));
        break;
    }
    case GUI_EVENT_TOOLTIP_EXT: {
        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        if (param == -1)
            gui->SetTooltipExt(engine::IGuiEngine::EmptyText());
        else
            gui->SetTooltipExt(resources::CTextManager::Current()->GetText(param));
        break;
    }
    case GUI_EVENT_WHEEL: {
        short delta = (short)((unsigned)ctrl >> 16);
        if (delta > 0)
            CStateMD2Briefing::Scroller().Up();
        else if (delta < 0)
            CStateMD2Briefing::Scroller().Down();
        break;
    }
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case MD2B_CTRL_BACK:
            S4R_GuiSound(2);
            S4R_SendCommand(MD2B_CMD_BACK);
            break;
        case MD2B_CTRL_OK:
            S4R_GuiSound(2);
            S4R_SendCommand(MD2B_CMD_OK);
            break;
        case MD2B_CTRL_SCROLL_UP:
            CStateMD2Briefing::Scroller().Up();
            break;
        case MD2B_CTRL_SCROLL_DOWN:
            CStateMD2Briefing::Scroller().Down();
            break;
        case MD2B_CTRL_PICTURE_CHECK: { /* the picture text and the picture of the check box */
            bool on = (ctrl >> 16) & 1;
            if (on) {
                engine::IGuiEngine::Current()->SetText(MD2B_DLG, MD2B_TEXT_CTRL_PICTURE, ::game::states::campaigns::CStateBriefing::PictureText().CStr());
                engine::IGuiEngine::Current()->SetControlVisibility(MD2B_DLG, MD2B_CTRL_IMAGE, true);
            } else {
                engine::IGuiEngine::Current()->SetText(MD2B_DLG, MD2B_TEXT_CTRL_PICTURE, engine::IGuiEngine::EmptyText());
                engine::IGuiEngine::Current()->SetControlVisibility(MD2B_DLG, MD2B_CTRL_IMAGE, false);
            }
            break;
        }
        default:
            break;
        }
        break;
    default:
        break;
    }
    return true;
}

/* 0x4D6820: Esc sends the back event; the back event (0x2330) stops the music and the sounds, deletes the game settings and
   pushes the campaign screen of the campaign (0x11..0x14: the same factory for all four, 0x4D77F0); the OK event (0x2331)
   starts the mission. The close error (0x72) reopens the briefing; the close event 0x78 clears m_previewShown. */
bool CStateMD2Briefing::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(MD2B_CMD_BACK);
        return true;
    case MD2B_CMD_BACK: { /* 0x2330 */
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->StopSounds();
        DeleteGameSettings();
        if (m_campaign >= MD2B_CAMPAIGN_FIRST && m_campaign <= MD2B_CAMPAIGN_LAST) {
            CGameStateHandler::PushState(MD2B_CAMPAIGNS_FACTORY, 0); /* 0x4D77F0: CStateMD2Campaigns::Create */
            ::game::CGameStateHandler::StateListChanged() = 1;
        }
        return true;
    }
    case MD2B_CMD_OK: /* 0x2331 */
        ::game::CScreenManager::Reset();
        resources::CSoundManager::Current()->StopSounds();
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
        StartMissionMap2(m_campaign, m_mission);
        return true;
    case CMD_CLOSE_ERROR: /* 0x72: the error dialog closes, the briefing is shown again */
        engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR);
        ::addons::CMissionCD2::Current()->ShowStartScreen(MD2B_DLG, (int)(uintptr_t)MD2B_PROC);
        Open();
        return true;
    case CMD_BRIEFING_GUI_CLOSED: /* 0x78 */
        m_previewShown = 0;
        return true;
    default:
        return false;
    }
}

/* 0x543C60 (cdecl, no arguments; ret 0): the scroller (0xA161C8) is set up for the briefing text: Init(wrapDlg 1,
   wrapCtrl 0x713, dlg 1, ctrl 0x70D, visible 7). The arguments are pushed in that order by the listing (7 first). */
void CC_CDECL CStateMD2Briefing::InitScroller()
{
    Scroller().Init(engine::GuiDialog::Dialog01, 0x713, engine::GuiDialog::Dialog01, 0x70D, 7);
}

/* 0x542FB0 (cdecl, one argument; ret 0). Guess: the class is not proven, so the function sits here by its job. The
   listing is a switch on n - 1 (unsigned compare with 0x29; any other value gives 0x13A) through a 42-entry jump table
   at 0x5430C4; each case is "mov eax, id; ret". The table below holds those ids in the order of the table. */
static const int32_t kMd2TextIds[42] = {
    0x119, 0x118, 0x117, 0x131, 0x130, 0x12E, 0x13A, 0x12D, 0x12B, 0x122, 0x12A, 0x129, 0x128, 0x139, 0x127, 0x126,
    0x125, 0x138, 0x124, 0x12F, 0x116, 0x137, 0x11B, 0x123, 0x136, 0x121, 0x135, 0x134, 0x133, 0x120, 0x132, 0x12C,
    0x11F, 0x11C, 0x11E, 0x11D, 0x11A, 0x14A, 0x148, 0x149, 0x147, 0x14B,
};

int32_t CC_CDECL CStateMD2Briefing::TextIdOf(int32_t n)
{
    const uint32_t index = (uint32_t)(n - 1);
    if (index > 0x29)
        return 0x13A;
    return kMd2TextIds[index];
}

/* hook entry points: qualified calls with `this` in ECX, see CStateMDBriefing.cpp */
void CC_CDECL S4R_CStateMD2Briefing_InitScroller() { CStateMD2Briefing::InitScroller(); }
int32_t CC_CDECL S4R_CStateMD2Briefing_TextIdOf(int32_t n) { return CStateMD2Briefing::TextIdOf(n); }
CStateMD2Briefing *CC_THISCALL S4R_CStateMD2Briefing_ctor(CStateMD2Briefing *self, int param) { return new (self) CStateMD2Briefing(param); }
CStateMD2Briefing *CC_THISCALL S4R_CStateMD2Briefing_DeletingDtor(CStateMD2Briefing *self, int flags)
{
    self->CStateMD2Briefing::~CStateMD2Briefing();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateMD2Briefing_dtor(CStateMD2Briefing *self) { self->CStateMD2Briefing::~CStateMD2Briefing(); }
bool CC_THISCALL S4R_CStateMD2Briefing_Run(CStateMD2Briefing *self) { return self->CStateMD2Briefing::Run(); }
bool CC_THISCALL S4R_CStateMD2Briefing_HandleEvent(CStateMD2Briefing *self, const CEvn_Event *ev) { return self->CStateMD2Briefing::HandleEvent(ev); }
void CC_THISCALL S4R_CStateMD2Briefing_Open(CStateMD2Briefing *self) { self->CStateMD2Briefing::Open(); }
