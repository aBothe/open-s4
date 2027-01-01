/**
 * @file CStateXMD3Briefing.cpp
 * @brief CStateXMD3Briefing (factory 0x4DE3A0, ctor 0x4DE590, dtors 0x4DE9B0/0x4DE9D0, Run 0x4DEFC0, HandleEvent 0x4DEA20, Open 0x4DF0F0, SetTexts 0x4DF260, InitDialog 0x549790, dialog 0x549870; vtable 0x5DA740)
 * @details
 *   the briefing of a Mission CD 3 mission (campaigns 0x15..0x18): the constructor preloads the map as the original does; OK (0x2524) starts the preloaded map (StartPreloadedMission3), back (0x2523) returns to the campaigns menu. Not run in the game. Not verified: the OK path's no-map branch (0x4DEE28), the picture check box (0xB6C) and the scroll handlers (0xB69/0xB6A) mirror the MD2 briefing.
 */

/*
 * CStateXMD3Briefing.cpp - CStateXMD3Briefing, the briefing of a Mission CD 3 campaign mission (dialog 1 of the Mission CD 3's
 * screens, procedure 0x549870). The constructor preloads the mission map (the original's code after SetCursorShape, 0x4DE6EB);
 * OK (0x2524) starts the game with it; Esc and the back button (0x2523) return to the campaigns screen (CStateXMD3Campaigns,
 * factory 0x4DF860).
 *
 * VERIFIED against the binary: factory, ctor, dtor, Run globals, Open, InitDialog ids (0xB62..0xB6E), the dialog's event
 * table, click ids 0xB63..0xB6C, back 0x2523 and OK 0x2524, the text tables (4 missions per campaign), the back factory 0x4DF860,
 * the preload's file flags 0x300100, the not-found text 0xEC9, the map format table 0x7B8968 and the LoadMap arguments.
 * The ctor has no early return, so the preload runs for every briefing (the original's fall-through, verified in the listing).
 * NOT VERIFIED: the OK path's "no map" branch (0x4DEE28) is mirrored as the English error; the picture check box (0xB6C) and the
 * scroll handlers (0xB69/0xB6A) are mirrored from the Mission CD 2 briefing.
 * NOTE: the original's InitDialog sets no mission picture (no SetImages anywhere in this class's code): see InitDialog.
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
#include "addons/CMissionCD3.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/CTextScroller.hpp"
#include "game/CGameSettings.hpp"
#include "game/CScreenManager.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CGameState.hpp"
#include "game/StateList.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/campaigns/CStateXMD3Briefing.hpp"
#include "game/states/campaigns/CStateXMD3Campaigns.hpp"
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
using ::game::states::addons::CStateXMD3Briefing;
using msvc6::MsvcString;
using msvc6::MsvcWString;

#define XMD3B_DLG                engine::GuiDialog::Dialog01        /* the Mission CD 3's screen of the briefing */
#define XMD3B_PROC               ((GuiDialogProc)&CStateXMD3Briefing::DialogProc) /* 0x549870 */
#define XMD3B_MAIN_SCREEN_PROC   S4R_MainScreenDialogProc /* 0x540420 */
#define XMD3B_CAMPAIGNS_FACTORY  (&::game::states::addons::CStateXMD3Campaigns::Create) /* 0x4DF860 */
#define XMD3B_CMD_BACK           0x2523   /* back to the campaign screen (Esc sends it too) */
#define XMD3B_CMD_OK             0x2524   /* start the mission (the map is preloaded by the constructor) */
#define XMD3B_LABEL_TEXT_ID      0x370
#define XMD3B_ERROR_TEXT_ID      0xEC9    /* the error text when the map is not found (the Mission CD 2's is 0xAAB) */
#define XMD3B_TEXT_CTRL_LABEL    0xB62    /* the control ids of dialog 1: the MD2 ids + 0x658 */
#define XMD3B_TEXT_CTRL_PICTURE  0xB66
#define XMD3B_TEXT_CTRL_TITLE    0xB67
#define XMD3B_TEXT_CTRL_SUBTITLE 0xB68
#define XMD3B_CTRL_HIDDEN        0xB6B    /* hidden on open */
#define XMD3B_CTRL_IMAGE         0xB6D    /* the mission picture (hidden on open; no image is set, see InitDialog) */
#define XMD3B_CTRL_IMAGE_HIDDEN  0xB6E
#define XMD3B_CTRL_BACK          0xB63
#define XMD3B_CTRL_OK            0xB64
#define XMD3B_CTRL_SCROLL_UP     0xB69
#define XMD3B_CTRL_SCROLL_DOWN   0xB6A
#define XMD3B_CTRL_PICTURE_CHECK 0xB6C
#define XMD3B_FILE_FLAGS         0x300100 /* FindFile flags of the Mission CD 3 map */
#define XMD3B_CAMPAIGN_FIRST     0x15     /* campaigns 0x15..0x18 */
#define XMD3B_CAMPAIGN_LAST      0x18

/* the text ids of the Mission CD 3 campaigns: for each campaign four fields (subtitle, text, picture text, title), 4 missions.
   XMD3B_TEXT_TABLE[campaign k][field f], one id per mission (0x6535EC of the original). */
static const int XMD3B_TEXT_TABLE[4][4][4] = {
    {{3786, 3787, 3788, 3789}, {3790, 3791, 3792, 3793}, {3794, 3795, 3796, 3797}, {3798, 3799, 3800, 3801}},
    {{3819, 3820, 3821, 3822}, {3824, 3825, 3826, 3827}, {3828, 3829, 3830, 3831}, {3832, 3833, 3834, 3835}},
    {{3755, 3756, 3757, 3758}, {3773, 3774, 3775, 3776}, {3777, 3778, 3779, 3780}, {3781, 3782, 3783, 3784}},
    {{3802, 3803, 3804, 3805}, {3806, 3807, 3808, 3809}, {3810, 3811, 3812, 3813}, {3814, 3815, 3816, 3817}},
};

/* 0x4DE3A0: the state factory (cdecl, one parameter) */
CGameState *CC_CDECL CStateXMD3Briefing::Create(int param) { return new CStateXMD3Briefing(param); }

/* the error of the Mission CD 3: the text goes to the error text, dialog 1 closes, the Mission CD 3's main screen opens, then
   the error dialog (0x14) over it */
static void ShowMissionCd3Error(const char *text)
{
    (::game::SErrorDialogText::Text())->Assign(text, (unsigned)strlen(text));
    engine::IGuiEngine::Current()->CloseDialog(XMD3B_DLG);
    ::addons::CMissionCD3::Current()->ShowMainScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)XMD3B_MAIN_SCREEN_PROC);
    engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}

/* the preload of the constructor (the original's code after SetCursorShape, 0x4DE6EB..0x4DE98C): the map of the campaign is
   loaded into a new CGameSettings, and the error screens are shown when it is not found or is not a campaign map.
   BUG CANDIDATE kept: the preload runs for every briefing, also when the campaign is outside 0x15..0x18 (the constructor has no
   range test before it), so the format index is out of the table (campaign - 0x15 outside 0..3). Verify in the listing before a row. */
static void PreloadMissionMap3(int campaign, int mission)
{
    void *mem      = game_new(0x4C4);
    ::game::CGameSettings::Current() = mem ? new (mem) CGameSettings : NULL;

    char path[256];
    crt_snprintf(path, 0xFF, CStateXMD3Briefing::MapFormat()[campaign - XMD3B_CAMPAIGN_FIRST].CStr(), mission + 1);
    MsvcString file;
    file.InitEmpty();
    bool loaded = false;
    if (::io::CFileSystem::Current()->FindFile(&file, path, XMD3B_FILE_FLAGS)) {
        MsvcString arg; /* by value: the callee destroys it */
        arg.InitCopy(file);
        loaded = ::game::CGameSettings::Current()->LoadMap(arg, 1, 0, 0, 1, 0, ::game::CGameSettings::ChosenAILevel(), campaign, 0, 0);
    }
    if (!loaded) {
        /* bug of the original kept: the trace says "not found" also when the map was found but did not load */
        ShowMissionCd3Error(resources::CTextManager::Current()->GetText(XMD3B_ERROR_TEXT_ID));
        BBSupportTracePrintF(3, "MissionCD3 Map '%s' not found!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return;
    }

    ::game::CGameSettings *gs = ::game::CGameSettings::Current();
    if (!gs->m_campaignMap || gs->m_editorMap == 1) {
        /* bug of the original kept: the English text of the error, not one of the text table */
        ShowMissionCd3Error("Error reading Campaign Map File!");
        BBSupportTracePrintF(3, "Campaign Map '%s' not Campaign and/or Release Map!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        DeleteGameSettings();
        file.Free();
        return;
    }
    file.Free();
}

/* the start of the OK event (0x2524, after the screen manager reset, the sound stop and the cursor): the preloaded map is
   started, with the net game and the game state. The original's "no map" branch (0x4DEE28) is mirrored as the English error. */
static void StartPreloadedMission3(int campaign, int mission)
{
    resources::CGfxManager::Current()->DisableGfxFile(1);
    if (!::game::states::campaigns::CStateBriefing::CopyGfx35To1()) {
        engine::IGuiEngine::Current()->CloseDialog(XMD3B_DLG);
        ::addons::CMissionCD3::Current()->ShowMainScreen(DLG_ERROR, (int)(uintptr_t)MainScreenErrorDialogProc);
        CGameStateHandler::PushState(&::game::states::menus::CStateMessageBox::Create, 0x95E);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return;
    }
    resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1);
    if (::game::CGameSettings::Current() == NULL) {
        ShowMissionCd3Error("Error reading Campaign Map File!");
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        return;
    }
    engine::IGuiEngine::Current()->EnableEventInput(false);
    NewNetGame();
    ::game::CGameSettings *gs = ::game::CGameSettings::Current();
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
}

/* 0x4DE590: the Mission CD 3's dialog 1 is opened with the briefing procedure, then the texts of the mission are set: the
   campaigns 0x15..0x18 use their map texts, other values the texts of the game settings. The map is preloaded last (the
   original's fall-through after SetCursorShape). */
CStateXMD3Briefing::CStateXMD3Briefing(int param)
{
    resources::CSoundManager::Current()->StopMusic();
    SetGuiModeIfNeeded();
    ::addons::CMissionCD3::Current()->ShowStartScreen(XMD3B_DLG, (int)(uintptr_t)XMD3B_PROC);
    m_previewShown = 0;
    m_campaign     = param & 0xFFFF;
    m_mission      = (param >> 16) & 0xFFFF;
    bool inRange   = m_campaign >= XMD3B_CAMPAIGN_FIRST && m_campaign <= XMD3B_CAMPAIGN_LAST;
    ::game::states::campaigns::CStateBriefing::IsCampaign()   = inRange ? 1 : 0;
    ::game::states::campaigns::CStateBriefing::PictureShown() = 0;
    if (inRange) {
        SetTexts(m_campaign, m_mission);
    } else {
        /* a briefing without a Mission CD 3 campaign: the texts come from the game settings */
        ::game::states::campaigns::CStateBriefing::BodyText().Assign(::game::CGameSettings::Current()->m_briefingText);
        ::game::states::campaigns::CStateBriefing::PictureText().Assign(::game::CGameSettings::Current()->m_tipsText);
        ::game::states::campaigns::CStateBriefing::TitleText().Assign(::game::CGameSettings::Current()->m_title);
        ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(::game::CGameSettings::Current()->m_subtitle);
    }
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
    PreloadMissionMap3(m_campaign, m_mission);
}

/* 0x4DE9D0: the dialog 1 is closed (the vtable is set back to the base state 0x5D816C by the compiler) */
CStateXMD3Briefing::~CStateXMD3Briefing() { engine::IGuiEngine::Current()->CloseDialog(XMD3B_DLG); }

/* 0x4DF0F0: the dialog 1 with the briefing procedure */
void CStateXMD3Briefing::Open() { engine::IGuiEngine::Current()->OpenDialog(XMD3B_DLG, XMD3B_PROC); }

/* 0x4DEFC0: the menu frame (at most every 30 ms) */
bool CStateXMD3Briefing::Run()
{
    RenderMenu(CStateXMD3Briefing::RenderInit(), CStateXMD3Briefing::LastRender());
    return true;
}

/* 0x4DF260: the texts of a Mission CD 3 campaign mission (same structure as the Mission CD 2 version, 4 missions) */
void CC_CDECL CStateXMD3Briefing::SetTexts(int campaign, int mission)
{
    if (campaign >= XMD3B_CAMPAIGN_FIRST && campaign <= XMD3B_CAMPAIGN_LAST)
        ::game::states::campaigns::CStateBriefing::IsCampaign() = 1;
    ::game::states::campaigns::CStateBriefing::Campaign() = campaign;
    ::game::states::campaigns::CStateBriefing::Mission()  = mission;
    if (campaign < XMD3B_CAMPAIGN_FIRST || campaign > XMD3B_CAMPAIGN_LAST)
        return;
    const int k = campaign - XMD3B_CAMPAIGN_FIRST;
    resources::CTextManager *texts = resources::CTextManager::Current();
    ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(texts->GetText(XMD3B_TEXT_TABLE[k][0][mission]));
    ::game::states::campaigns::CStateBriefing::BodyText().Assign(texts->GetText(XMD3B_TEXT_TABLE[k][1][mission]));
    ::game::states::campaigns::CStateBriefing::PictureText().Assign(texts->GetText(XMD3B_TEXT_TABLE[k][2][mission]));
    ::game::states::campaigns::CStateBriefing::TitleText().Assign(texts->GetText(XMD3B_TEXT_TABLE[k][3][mission]));
}

/* 0x549790: the dialog's open handler: the label, the title, the subtitle and the hidden picture controls, the scroller text.
   BUG CANDIDATE of the original (not a BUGS row yet, see the report): no SetImages is called in InitDialog or anywhere in the
   XMD3 briefing code (0x4DE3A0..0x4DF2FF, 0x549790..0x549870), so the mission picture control 0xB6D is never given an image;
   the picture check box (0xB6C) only shows the picture text and the control. This port keeps that behaviour. */
void CC_CDECL CStateXMD3Briefing::InitDialog()
{
    engine::IGuiEngine::Current()->SetControlVisibility(XMD3B_DLG, XMD3B_CTRL_HIDDEN, false);
    CStateXMD3Briefing::Scroller().SetText(::game::states::campaigns::CStateBriefing::BodyText().CStr());
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(XMD3B_DLG, XMD3B_TEXT_CTRL_LABEL, resources::CTextManager::Current()->GetText(XMD3B_LABEL_TEXT_ID));
    engine::IGuiEngine::Current()->SetText(XMD3B_DLG, XMD3B_TEXT_CTRL_TITLE, ::game::states::campaigns::CStateBriefing::TitleText().CStr());
    engine::IGuiEngine::Current()->SetText(XMD3B_DLG, XMD3B_TEXT_CTRL_SUBTITLE, ::game::states::campaigns::CStateBriefing::SubtitleText().CStr());
    engine::IGuiEngine::Current()->SetControlVisibility(XMD3B_DLG, XMD3B_CTRL_IMAGE, false);
    engine::IGuiEngine::Current()->SetControlVisibility(XMD3B_DLG, XMD3B_CTRL_IMAGE_HIDDEN, false);
    engine::IGuiEngine::Current()->SetText(XMD3B_DLG, XMD3B_TEXT_CTRL_PICTURE, engine::IGuiEngine::EmptyText());
}

/* 0x549870: the dialog 1 procedure of the Mission CD 3 briefing. Open (0): InitDialog. Hover (1): the sound by bit 16. Wheel
   (10): the scroller. Click (3): the sound 2 for back (0x2523) and OK (0x2524); the scroll buttons; the picture check box.
   Tooltips (8, 9): the text of param or the empty text for -1. Handled events return true. */
bool CC_CDECL CStateXMD3Briefing::DialogProc(int event, int ctrl, int param)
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
            CStateXMD3Briefing::Scroller().Up();
        else if (delta < 0)
            CStateXMD3Briefing::Scroller().Down();
        break;
    }
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case XMD3B_CTRL_BACK:
            S4R_GuiSound(2);
            S4R_SendCommand(XMD3B_CMD_BACK);
            break;
        case XMD3B_CTRL_OK:
            S4R_GuiSound(2);
            S4R_SendCommand(XMD3B_CMD_OK);
            break;
        case XMD3B_CTRL_SCROLL_UP: /* mirrored from the Mission CD 2 briefing (not verified) */
            CStateXMD3Briefing::Scroller().Up();
            break;
        case XMD3B_CTRL_SCROLL_DOWN:
            CStateXMD3Briefing::Scroller().Down();
            break;
        case XMD3B_CTRL_PICTURE_CHECK: { /* mirrored from the Mission CD 2 briefing (not verified) */
            bool on = (ctrl >> 16) & 1;
            if (on) {
                engine::IGuiEngine::Current()->SetText(XMD3B_DLG, XMD3B_TEXT_CTRL_PICTURE, ::game::states::campaigns::CStateBriefing::PictureText().CStr());
                engine::IGuiEngine::Current()->SetControlVisibility(XMD3B_DLG, XMD3B_CTRL_IMAGE, true);
            } else {
                engine::IGuiEngine::Current()->SetText(XMD3B_DLG, XMD3B_TEXT_CTRL_PICTURE, engine::IGuiEngine::EmptyText());
                engine::IGuiEngine::Current()->SetControlVisibility(XMD3B_DLG, XMD3B_CTRL_IMAGE, false);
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

/* 0x4DEA20: Esc sends the back event; the back event (0x2523) stops the music and the sounds, deletes the game settings and
   pushes the campaign screen (factory 0x4DF860); the OK event (0x2524) starts the preloaded mission. The close error (0x72)
   reopens the briefing; the close event 0x78 clears m_previewShown. */
bool CStateXMD3Briefing::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(XMD3B_CMD_BACK);
        return true;
    case XMD3B_CMD_BACK: { /* 0x2523 */
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->StopSounds();
        DeleteGameSettings();
        if (m_campaign >= XMD3B_CAMPAIGN_FIRST && m_campaign <= XMD3B_CAMPAIGN_LAST) {
            CGameStateHandler::PushState(XMD3B_CAMPAIGNS_FACTORY, 0);
            ::game::CGameStateHandler::StateListChanged() = 1;
        }
        return true;
    }
    case XMD3B_CMD_OK: /* 0x2524 */
        ::game::CScreenManager::Reset();
        resources::CSoundManager::Current()->StopSounds();
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
        StartPreloadedMission3(m_campaign, m_mission);
        return true;
    case CMD_CLOSE_ERROR: /* 0x72: the error dialog closes, the briefing is shown again */
        engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR);
        ::addons::CMissionCD3::Current()->ShowStartScreen(XMD3B_DLG, (int)(uintptr_t)XMD3B_PROC);
        Open();
        return true;
    case CMD_BRIEFING_GUI_CLOSED: /* 0x78 */
        m_previewShown = 0;
        return true;
    default:
        return false;
    }
}

/* hook entry points: qualified calls with `this` in ECX, see CStateMDBriefing.cpp */
/* 0x549750 (cdecl, no arguments; ret 0): the scroller (0xA172A0) is set up for the briefing text: Init(wrapDlg 1,
   wrapCtrl 0xB6B, dlg 1, ctrl 0xB65, visible 7), the arguments as the listing pushes them. */
void CC_CDECL CStateXMD3Briefing::InitScroller()
{
    Scroller().Init(engine::GuiDialog::Dialog01, 0xB6B, engine::GuiDialog::Dialog01, 0xB65, 7);
}

void CC_CDECL S4R_CStateXMD3Briefing_InitScroller() { CStateXMD3Briefing::InitScroller(); }

CStateXMD3Briefing *CC_THISCALL S4R_CStateXMD3Briefing_ctor(CStateXMD3Briefing *self, int param) { return new (self) CStateXMD3Briefing(param); }
CStateXMD3Briefing *CC_THISCALL S4R_CStateXMD3Briefing_DeletingDtor(CStateXMD3Briefing *self, int flags)
{
    self->CStateXMD3Briefing::~CStateXMD3Briefing();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateXMD3Briefing_dtor(CStateXMD3Briefing *self) { self->CStateXMD3Briefing::~CStateXMD3Briefing(); }
bool CC_THISCALL S4R_CStateXMD3Briefing_Run(CStateXMD3Briefing *self) { return self->CStateXMD3Briefing::Run(); }
bool CC_THISCALL S4R_CStateXMD3Briefing_HandleEvent(CStateXMD3Briefing *self, const CEvn_Event *ev) { return self->CStateXMD3Briefing::HandleEvent(ev); }
void CC_THISCALL S4R_CStateXMD3Briefing_Open(CStateXMD3Briefing *self) { self->CStateXMD3Briefing::Open(); }
