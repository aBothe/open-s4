/**
 * @file CStateMDBriefing.cpp
 * @brief CStateMDBriefing (0x4D7D30-0x4D8D70, 0x545170-0x5452D0, vtable 0x5D9BBC)
 * @details
 *   the briefing of a Mission CD campaign mission (campaigns 5..10, dialog 5 of the Mission CD screens, procedure 0x5452D0): the factory 0x4D7D30, constructor, dtor, Run, HandleEvent (Esc and command 0x1B75 push the campaign screen; OK 0x1B76 loads the mission map and starts the game, with the Mission CD's error screens), Open, CreateGui, the texts and the picture (0x4D8D70, 0x5451C0), the map file formats (static initializer 0x4D7D90) and the dialog's scroller (static initializer 0x545170). Boundary (original): the Mission CD's ShowStartScreen/ShowMainScreen, the GUI, sound and graphics engines, FindFile, CGameSettings::LoadMap (0x4EE590), GetPlayerName 0x4BDAE0, the error dialog 0x53EF70. Checked in game: "Mission CD", the Roman campaign screen and "1st Roman Mission" open the briefing with the same texts, picture and layout as the original; OK starts Roman mission 1; Esc returns to the Roman campaign screen.
 */

/*
 * CStateMDBriefing.cpp - CStateMDBriefing, the briefing of a Mission CD campaign mission (dialog 5 of the Mission CD's
 * screens, procedure 0x5452D0). OK loads the mission map and starts the game; Esc and the back button return to the
 * campaign screen that pushed the briefing (CStateMDCampaigns / the Mission CD campaign states).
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
#include "addons/CMissionCD.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/CTextScroller.hpp"
#include "game/CGameSettings.hpp"
#include "game/CScreenManager.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CGameState.hpp"
#include "game/StateList.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/campaigns/CStateMDBriefing.hpp"
#include "game/states/campaigns/CStateMDCampaigns.hpp"
#include "io/CFileSystem.hpp"
#include "game/GameState.hpp"
#include "game/states/CStateBriefing.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/states/campaigns/CStateMDCampaignMayan.hpp"
#include "game/states/campaigns/CStateMDCampaignRoman.hpp"
#include "game/states/campaigns/CStateMDCampaignViking.hpp"
#include "game/states/campaigns/CStateMDCampaignsEcoConflict.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "engine/GuiDialog.hpp"
#include "util/Log.hpp"

using engine::CEvn_Event;
using ::game::CGameSettings;
using ::game::CGameStateHandler;
using ::game::CTextScroller;
using ::game::states::CGameState;
using ::game::states::addons::CStateMDBriefing;
using msvc6::MsvcString;
using msvc6::MsvcWString;

#define MD_BRIEFING_DLG          engine::GuiDialog::Dialog05        /* the Mission CD's screen of the briefing */
#define MD_MAIN_SCREEN_PROC      S4R_MainScreenDialogProc /* 0x540420: the main menu's screens (ShowMainScreen) */
#define CMD_MD_BRIEFING_BACK     0x1B75   /* back to the campaign screen (Esc sends it too) */
#define CMD_MD_BRIEFING_OK       0x1B76   /* start the mission map */
#define MD_LABEL_TEXT_ID         0x370    /* the text of the label 0x74A */
#define MD_TEXT_CTRL_LABEL       0x74A
#define MD_TEXT_CTRL_SUBTITLE    0x750
#define MD_TEXT_CTRL_TITLE       0x74F
#define MD_TEXT_CTRL_PICTURE     0x74E    /* the picture text, shown with the check box */
#define MD_CTRL_HIDDEN           0x753
#define MD_CTRL_IMAGE            0x755    /* the mission picture (0 = hidden) */
#define MD_CTRL_IMAGE_HIDDEN     0x756
#define MD_CTRL_BACK             0x74B    /* button ids of dialog 5 */
#define MD_CTRL_OK               0x74C
#define MD_CTRL_SCROLL_UP        0x751
#define MD_CTRL_SCROLL_DOWN      0x752
#define MD_CTRL_PICTURE_CHECK    0x754
#define MD_CTRL_BODY             0x74D    /* the scrolling body text (the scroller's control) */
#define MD_MAP_FORMAT_COUNT      6
/* the scrolling text of dialog 5 is a second CTextScroller (not the single player's at 0xA0A548): the static initializer
   0x545170 sets it up with the body control 0x74D and the wrap control 0x753 */

/* the map file format of each campaign (index campaign - 5), built by the static initializer */
static const char *const kMdMapFormats[MD_MAP_FORMAT_COUNT] = {
    "Map\\Campaign\\md_roman%01i.map",
    "Map\\Campaign\\md_viking%01i.map",
    "Map\\Campaign\\md_maya%01i.map",
    "Map\\Campaign\\md_settle%01i.map",
    "Map\\Campaign\\md_conflict%01i.map",
    "Map\\Campaign\\md_bonus.map",
};

/* 0x00653084: the Mission CD Roman text ids, flat [field * 5 + mission]: 4 fields of 5 missions (the campaigns are 0x50 bytes apart) */
static const int kMdRomanTextIds[20] = {
    0xC4B, 0xC4C, 0xC4D, 0xC4E, 0xC4F,
    0xC69, 0xC6A, 0xC6B, 0xC6C, 0xC6D,
    0xC6E, 0xC6F, 0xC70, 0xC71, 0xC72,
    0xC73, 0xC74, 0xC75, 0xC76, 0xC77,
};
/* 0x006530D4: the Mission CD Viking text ids, flat [field * 5 + mission]: 4 fields of 5 missions */
static const int kMdVikingTextIds[20] = {
    0xBD1, 0xBD2, 0xBD3, 0xBD4, 0xBD5,
    0xBEF, 0xBF0, 0xBF1, 0xBF2, 0xBF3,
    0xBF4, 0xBF5, 0xBF6, 0xBF7, 0xBF8,
    0xBF9, 0xBFA, 0xBFB, 0xBFC, 0xBFD,
};
/* 0x00653124: the Mission CD Mayan text ids, flat [field * 5 + mission]: 4 fields of 5 missions */
static const int kMdMayaTextIds[20] = {
    0xC94, 0xC95, 0xC96, 0xC97, 0xC98,
    0xCB2, 0xCB3, 0xCB4, 0xCB5, 0xCB6,
    0xCB7, 0xCB8, 0xCB9, 0xCBA, 0xCBB,
    0xCBC, 0xCBD, 0xCBE, 0xCBF, 0xCC0,
};
/* 0x00653174: the Mission CD Settle text ids, flat [field * 3 + mission]: 4 fields of 3 missions */
static const int kMdSettleTextIds[12] = {
    0xC78, 0xC79, 0xC7A,
    0xC8A, 0xC8B, 0xC8C,
    0xC8D, 0xC8E, 0xC8F,
    0xC90, 0xC91, 0xC92,
};
/* 0x006531A4: the Mission CD Conflict text ids, flat [field * 3 + mission]: 4 fields of 3 missions */
static const int kMdConflictTextIds[12] = {
    0xBB6, 0xBB7, 0xBB8,
    0xBC8, 0xBC9, 0xBCA,
    0xBCB, 0xBCC, 0xBCD,
    0xBCE, 0xBCF, 0xBD0,
};
/* 0x006531D4: the Mission CD Bonus text ids, flat [field]: 4 fields of 1 mission */
static const int kMdBonusTextIds[4] = {
    0xB5D,
    0xB68,
    0xB69,
    0xB6A,
};
/* the text ids of the Mission CD campaigns (index campaign - 5). Each campaign has four fields in this order:
   subtitle, text, picture text, title; field f of mission m is base[f * missions + m] (the missions per campaign:
   5, 5, 5, 3, 3, 1). The bonus campaign has one mission. */
static const int *const kMdTextBase[MD_MAP_FORMAT_COUNT] = {
    kMdRomanTextIds, kMdVikingTextIds, kMdMayaTextIds, kMdSettleTextIds, kMdConflictTextIds, kMdBonusTextIds,
};
/* 0x005FF294: the Mission CD briefing pictures [5 * (campaign - 5) + mission]: 30 = 6 campaigns x 5; the 3-, 3- and 1-mission rows are padded with 0 */
static const int kMdBriefingImages[30] = {
    0x74, 0x75, 0x76, 0x77, 0x78,
    0x7C, 0x7D, 0x7E, 0x7F, 0x80,
    0x6F, 0x70, 0x71, 0x72, 0x73,
    0x79, 0x7A, 0x7B, 0x0, 0x0,
    0x6C, 0x6D, 0x6E, 0x0, 0x0,
    0x6B, 0x0, 0x0, 0x0, 0x0,
};
const int *CStateMDBriefing::BriefingImages() { return kMdBriefingImages; }
static const int kMdMissions[MD_MAP_FORMAT_COUNT] = {5, 5, 5, 3, 3, 1};

/* the factories of the campaign screens that the back command pushes (index campaign - 5) */
static const GameStateFactory kMdBackFactory[MD_MAP_FORMAT_COUNT] = {
    &::game::states::addons::CStateMDCampaignRoman::Create, &::game::states::addons::CStateMDCampaignViking::Create, &::game::states::addons::CStateMDCampaignMayan::Create,
    &::game::states::addons::CStateMDCampaignsEcoConflict::Create, &::game::states::addons::CStateMDCampaignsEcoConflict::Create, &::game::states::addons::CStateMDCampaigns::Create, /* 0x4D9DB0 */
};

/* 0x4D7D30: the state factory of the briefing (cdecl, one parameter) */
CGameState *CC_CDECL CStateMDBriefing::Create(int param) { return new CStateMDBriefing(param); }

/* 0x4D7FF0: the Mission CD's briefing screen (ShowStartScreen 5 with the procedure) is opened, then the texts of the
   mission are set: the Mission CD campaigns use the map texts, other values the texts of the game settings */
CStateMDBriefing::CStateMDBriefing(int param)
{
    resources::CSoundManager::Current()->StopMusic();
    SetGuiModeIfNeeded();
    ::addons::CMissionCD::Current()->ShowStartScreen(MD_BRIEFING_DLG, (int)(uintptr_t)DialogProc);
    m_previewShown = 0;
    m_campaign     = param & 0xFFFF;
    m_mission      = (param >> 16) & 0xFFFF;
    bool inRange   = (unsigned)(m_campaign - 5) <= 5;
    ::game::states::campaigns::CStateBriefing::IsCampaign()   = inRange ? 1 : 0;
    ::game::states::campaigns::CStateBriefing::PictureShown() = 0;
    if (inRange) {
        SetTexts(m_campaign, m_mission);
    } else {
        /* a briefing without a Mission CD campaign: the texts come from the game settings */
        ::game::states::campaigns::CStateBriefing::BodyText().Assign(::game::CGameSettings::Current()->m_briefingText);
        ::game::states::campaigns::CStateBriefing::PictureText().Assign(::game::CGameSettings::Current()->m_tipsText);
        ::game::states::campaigns::CStateBriefing::TitleText().Assign(::game::CGameSettings::Current()->m_title);
        ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(::game::CGameSettings::Current()->m_subtitle);
    }
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
    S4R_Log("mission cd briefing state created, campaign %d mission %d", m_campaign, m_mission + 1);
}

/* 0x4D83E0: the Mission CD's dialog 5 is closed */
CStateMDBriefing::~CStateMDBriefing() { engine::IGuiEngine::Current()->CloseDialog(MD_BRIEFING_DLG); }

/* 0x4D8C00: the dialog 5 with the briefing procedure */
void CStateMDBriefing::Open() { engine::IGuiEngine::Current()->OpenDialog(MD_BRIEFING_DLG, DialogProc); }

/* 0x4D8C20: a copy of CStateBriefing::CreateGui for the dialog 0xA; the original never calls it */
bool CStateMDBriefing::CreateGui(void *guiSet) { return S4R_CreateGuiEngineWith(guiSet, DLG_BRIEFING, DialogProc); }

/* 0x4D8B90: the menu frame (at most every 30 ms) */
bool CStateMDBriefing::Run()
{
    RenderMenu(CStateMDBriefing::RenderInit(), CStateMDBriefing::LastRender());
    return true;
}

/* 0x4D8D70: the texts of a Mission CD campaign mission. The campaign and mission are stored; the campaigns 5..10 set
   the flag that the picture and the campaign of the briefing use. Out of range values store only the numbers. */
void CC_CDECL CStateMDBriefing::SetTexts(int campaign, int mission)
{
    if ((unsigned)(campaign - 5) <= 5)
        ::game::states::campaigns::CStateBriefing::IsCampaign() = 1;
    ::game::states::campaigns::CStateBriefing::Mission()  = mission;
    ::game::states::campaigns::CStateBriefing::Campaign() = campaign;
    if ((unsigned)(campaign - 5) > 5)
        return;
    int k = campaign - 5;
    const int *base = kMdTextBase[k];
    int missions    = kMdMissions[k];
    /* the four fields: subtitle (0x7B43FC), text (0x7B43EC), picture text (0x7B440C), title (0x7B43DC) */
    ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(resources::CTextManager::Current()->GetText(base[0 * missions + mission]));
    ::game::states::campaigns::CStateBriefing::BodyText().Assign(resources::CTextManager::Current()->GetText(base[1 * missions + mission]));
    ::game::states::campaigns::CStateBriefing::PictureText().Assign(resources::CTextManager::Current()->GetText(base[2 * missions + mission]));
    ::game::states::campaigns::CStateBriefing::TitleText().Assign(resources::CTextManager::Current()->GetText(base[3 * missions + mission]));
}

/* the back command pushes the campaign screen of the campaign (the table of the original) */
static GameStateFactory BackFactory(int campaign)
{
    if ((unsigned)(campaign - 5) > 5)
        return NULL;
    return kMdBackFactory[campaign - 5];
}

/* 0x4D7DA0: the six map file formats of the Mission CD campaigns (called by the static initializer 0x4D7D90) */
void CC_CDECL CStateMDBriefing::InitMapFormats()
{
    for (int i = 0; i < MD_MAP_FORMAT_COUNT; i++) {
        /* the allocator byte of each string is the high byte of ECX on entry in the original: a CRT register, unused */
        CStateMDBriefing::MapFormat()[i].InitEmpty();
        CStateMDBriefing::MapFormat()[i].Assign(kMdMapFormats[i]);
    }
}

/* 0x4D7FC0: the destructor of the map formats runs at exit */
void CC_CDECL CStateMDBriefing::RegisterDestroyMapFormats() { game_atexit(&CStateMDBriefing::DestroyMapFormats); }

/* 0x4D7FD0 */
void CC_CDECL CStateMDBriefing::DestroyMapFormats()
{
    for (int i = 0; i < MD_MAP_FORMAT_COUNT; i++)
        CStateMDBriefing::MapFormat()[i].Free();
}

/* 0x4D7D90: the CRT static initializer: the map formats, then their destructor is registered */
void CC_CDECL CStateMDBriefing::StaticInit()
{
    InitMapFormats();
    RegisterDestroyMapFormats();
}

/* 0x545180: the scrolling text of dialog 5 (body control 0x74D, wrap control 0x753, seven lines visible) */
void CC_CDECL CStateMDBriefing::InitScroller() { CStateMDBriefing::Scroller().Init(MD_BRIEFING_DLG, MD_CTRL_HIDDEN, MD_BRIEFING_DLG, MD_CTRL_BODY, 7); }

/* 0x5451B0: the destructor of the scroller (the original is an empty function) */
void CC_CDECL CStateMDBriefing::DestroyScroller() {}

/* 0x5451A0: the destructor of the scroller runs at exit */
void CC_CDECL CStateMDBriefing::RegisterDestroyScroller() { game_atexit(&CStateMDBriefing::DestroyScroller); }

/* 0x545170: the CRT static initializer of the scroller (its registration is 0x5451A0) */
void CC_CDECL CStateMDBriefing::StaticInitScroller()
{
    InitScroller();
    RegisterDestroyScroller();
}

static void StartMissionMap(int campaign, int mission);

/* 0x4D8430: Esc sends the back command; the back command and OK are sent by the dialog's buttons. The close event
   0x78 clears m_previewShown and the close of the error (0x72) reopens the briefing. */
bool CStateMDBriefing::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_MD_BRIEFING_BACK);
        return true;
    case CMD_MD_BRIEFING_BACK: /* 0x1B75 */
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->StopSounds();
        DeleteGameSettings();
        {
            GameStateFactory factory = BackFactory(m_campaign);
            if (factory) {
                CGameStateHandler::PushState(factory, 0);
                ::game::CGameStateHandler::StateListChanged() = 1;
            }
        }
        return true;
    case CMD_MD_BRIEFING_OK: { /* 0x1B76 */
        ::game::CScreenManager::Reset();
        resources::CSoundManager::Current()->StopSounds();
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
        StartMissionMap(m_campaign, m_mission);
        return true;
    }
    case CMD_CLOSE_ERROR: /* 0x72: the error dialog closes, the briefing is shown again */
        engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR);
        ::addons::CMissionCD::Current()->ShowStartScreen(MD_BRIEFING_DLG, (int)(uintptr_t)DialogProc);
        Open();
        return true;
    case CMD_BRIEFING_GUI_CLOSED: /* 0x78 */
        m_previewShown = 0;
        return true;
    default:
        return false;
    }
}

/* the error of the Mission CD: the text goes to the error text (::game::SErrorDialogText::Text()), the dialog 5 closes, the Mission
   CD's main screen opens, then the error dialog (0x14) over it */
static void ShowMissionCdError(const char *text)
{
    (::game::SErrorDialogText::Text())->Assign(text, (unsigned)strlen(text));
    engine::IGuiEngine::Current()->CloseDialog(MD_BRIEFING_DLG);
    ::addons::CMissionCD::Current()->ShowMainScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)MD_MAIN_SCREEN_PROC);
    engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}

/* 0x1B76 (OK) after the screen manager reset and the sound stop: the mission map is loaded and the game starts. This is
   the single player's StartMapFile with the Mission CD's file flags, its error screens and the campaign number as the
   8th LoadMap argument (the single player passes -1). */
static void StartMissionMap(int campaign, int mission)
{
    resources::CGfxManager::Current()->DisableGfxFile(1);
    if (!::game::states::campaigns::CStateBriefing::CopyGfx35To1()) {
        engine::IGuiEngine::Current()->CloseDialog(MD_BRIEFING_DLG);
        ::addons::CMissionCD::Current()->ShowMainScreen(DLG_ERROR, (int)(uintptr_t)MainScreenErrorDialogProc);
        CGameStateHandler::PushState(&::game::states::menus::CStateMessageBox::Create, 0x95E);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return;
    }
    resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1);
    void *mem      = game_new(0x4C4);
    ::game::CGameSettings::Current() = mem ? new (mem) CGameSettings : NULL;

    char path[256];
    crt_snprintf(path, 0xFF, CStateMDBriefing::MapFormat()[campaign - 5].CStr(), mission + 1);
    MsvcString file;
    file.InitEmpty();
    bool loaded = false;
    if (::io::CFileSystem::Current()->FindFile(&file, path, 0x300008)) {
        MsvcString arg; /* by value: the callee destroys it */
        arg.InitCopy(file);
        loaded = ::game::CGameSettings::Current()->LoadMap(arg, 1, 0, 0, 1, 0, ::game::CGameSettings::ChosenAILevel(), campaign, 0, 0);
    }
    if (!loaded) {
        /* bug of the original kept: the trace says "not found" also when the map was found but did not load */
        ShowMissionCdError(resources::CTextManager::Current()->GetText(0xCDB));
        BBSupportTracePrintF(3, "MissionCD Map '%s' not found!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return;
    }

    ::game::CGameSettings *gs = ::game::CGameSettings::Current();
    if (!gs->m_campaignMap || gs->m_editorMap == 1) {
        /* bug of the original kept: the English text of the error, not one of the text table */
        ShowMissionCdError("Error reading Campaign Map File!");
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

/* 0x5451C0: the dialog's open handler: the title, the subtitle, the mission picture and the texts of the briefing */
void CC_CDECL CStateMDBriefing::InitDialog()
{
    engine::IGuiEngine::Current()->SetControlVisibility(MD_BRIEFING_DLG, MD_CTRL_HIDDEN, false);
    CStateMDBriefing::Scroller().SetText(::game::states::campaigns::CStateBriefing::BodyText().CStr());
    if (!resources::CTextManager::Current())
        return;
    engine::IGuiEngine::Current()->SetText(MD_BRIEFING_DLG, MD_TEXT_CTRL_LABEL, resources::CTextManager::Current()->GetText(MD_LABEL_TEXT_ID));
    engine::IGuiEngine::Current()->SetText(MD_BRIEFING_DLG, MD_TEXT_CTRL_TITLE, ::game::states::campaigns::CStateBriefing::TitleText().CStr());
    engine::IGuiEngine::Current()->SetText(MD_BRIEFING_DLG, MD_TEXT_CTRL_SUBTITLE, ::game::states::campaigns::CStateBriefing::SubtitleText().CStr());
    engine::IGuiEngine::Current()->SetControlVisibility(MD_BRIEFING_DLG, MD_CTRL_IMAGE, false);
    engine::IGuiEngine::Current()->SetControlVisibility(MD_BRIEFING_DLG, MD_CTRL_IMAGE_HIDDEN, false);
    int image = CStateMDBriefing::BriefingImages()[5 * (::game::states::campaigns::CStateBriefing::Campaign() - 5) + ::game::states::campaigns::CStateBriefing::Mission()];
    engine::IGuiEngine::Current()->SetImages(MD_BRIEFING_DLG, MD_CTRL_IMAGE, image, 0);
    engine::IGuiEngine::Current()->SetText(MD_BRIEFING_DLG, MD_TEXT_CTRL_PICTURE, engine::IGuiEngine::EmptyText());
}

/* 0x5452D0: the dialog 5 procedure of the Mission CD briefing */
bool CC_CDECL CStateMDBriefing::DialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        InitDialog();
        break;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(param & 0x10000 ? 1 : 0);
        break;
    case GUI_EVENT_TOOLTIP:
        SetTooltip(param);
        break;
    case GUI_EVENT_TOOLTIP_EXT:
        SetTooltipExt(param);
        break;
    case GUI_EVENT_WHEEL: {
        short delta = (short)((unsigned)ctrl >> 16);
        if (delta > 0)
            CStateMDBriefing::Scroller().Up();
        else if (delta < 0)
            CStateMDBriefing::Scroller().Down();
        break;
    }
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case MD_CTRL_BACK:
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_MD_BRIEFING_BACK);
            break;
        case MD_CTRL_OK:
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_MD_BRIEFING_OK);
            break;
        case MD_CTRL_SCROLL_UP: /* no click sound */
            CStateMDBriefing::Scroller().Up();
            break;
        case MD_CTRL_SCROLL_DOWN:
            CStateMDBriefing::Scroller().Down();
            break;
        case MD_CTRL_PICTURE_CHECK: { /* the picture text and the picture of the check box */
            bool on = (ctrl >> 16) & 1;
            if (on) {
                engine::IGuiEngine::Current()->SetText(MD_BRIEFING_DLG, MD_TEXT_CTRL_PICTURE, ::game::states::campaigns::CStateBriefing::PictureText().CStr());
                engine::IGuiEngine::Current()->SetControlVisibility(MD_BRIEFING_DLG, MD_CTRL_IMAGE, true);
            } else {
                engine::IGuiEngine::Current()->SetText(MD_BRIEFING_DLG, MD_TEXT_CTRL_PICTURE, engine::IGuiEngine::EmptyText());
                engine::IGuiEngine::Current()->SetControlVisibility(MD_BRIEFING_DLG, MD_CTRL_IMAGE, false);
            }
            break;
        }
        }
        break;
    }
    return true;
}

/* hook entry points: qualified calls with `this` in ECX, see CStateMDCampaigns.cpp */
CStateMDBriefing *CC_THISCALL S4R_CStateMDBriefing_ctor(CStateMDBriefing *self, int param) { return new (self) CStateMDBriefing(param); }
CStateMDBriefing *CC_THISCALL S4R_CStateMDBriefing_DeletingDtor(CStateMDBriefing *self, int flags)
{
    self->CStateMDBriefing::~CStateMDBriefing();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateMDBriefing_dtor(CStateMDBriefing *self) { self->CStateMDBriefing::~CStateMDBriefing(); }
bool CC_THISCALL S4R_CStateMDBriefing_Run(CStateMDBriefing *self) { return self->CStateMDBriefing::Run(); }
bool CC_THISCALL S4R_CStateMDBriefing_HandleEvent(CStateMDBriefing *self, const CEvn_Event *ev) { return self->CStateMDBriefing::HandleEvent(ev); }
void CC_THISCALL S4R_CStateMDBriefing_Open(CStateMDBriefing *self) { self->CStateMDBriefing::Open(); }
bool CC_THISCALL S4R_CStateMDBriefing_CreateGui(CStateMDBriefing *self, void *guiSet) { return self->CStateMDBriefing::CreateGui(guiSet); }
